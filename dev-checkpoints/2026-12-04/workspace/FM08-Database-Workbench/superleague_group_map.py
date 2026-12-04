"""Bounded master RULE_GROUP snapshot decoder. No process opening, calls or hooks."""
import hashlib
from pathlib import Path
import struct
import sys
import pefile
import workbench as wb
import superleague_registration as registration

sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
from read_annual_inputs import GET_BYTE_ITEM

MANAGER=0x01b1fab0
GROUP_VTABLE=0x015f4ad4
LAYOUT={0xd68b90:'c706d44a5f01',0xd68c1a:'88462d894e0c895610',
        0xd694f6:'89b0cc010000',0xd69505:'89707c',
        0xda131b:'8b450c8d750c',0xda1657:'88583e0fbe4d14',
        0xda1700:'8b8fc8000000',0xda1752:'8a4014',0xda1759:'88413e'}


def need(condition,message):
    if not condition:raise ValueError(message)


def snapshot(reader,world_identity,generation,current_generation):
    """Caller owns the reader and world lifecycle; this function never opens FM.

    The result is diagnostic evidence, not an installed registration policy.
    The caller must prevent use across a world change, including address reuse.
    """
    need(isinstance(world_identity,str) and len(world_identity)==64 and
         all(c in '0123456789abcdef' for c in world_identity),'Explicit SHA256 world identity required')
    need(type(generation) is int and 0<generation<=0xffffffff and
         current_generation()==generation,'Current explicit world generation required')
    image_bytes=Path(reader.path).read_bytes()
    need(hashlib.sha256(image_bytes).hexdigest()==registration.GAME,
         'Exact original FM08 executable required')
    image=pefile.PE(data=image_bytes,fast_load=True)
    for address,raw in LAYOUT.items():
        need(image.get_data(address-0x400000,len(bytes.fromhex(raw)))==bytes.fromhex(raw),
             'Original rule-group layout instructions differ')
    evidence={};total=0

    def read(address,size):
        nonlocal total
        need(type(address) is int and 0x10000<=address<address+size<=0x100000000 and
             type(size) is int and 0<size<=65536,'Bounded x86 snapshot read required')
        key=(address,size)
        if key not in evidence:
            need(total+size<=1048576,'Group snapshot read budget exceeded')
            value=reader.read(address,size)
            need(isinstance(value,bytes) and len(value)==size,'Incomplete group snapshot read')
            evidence[key]=value;total+=size
        return evidence[key]

    def u32(address):return struct.unpack('<I',read(address,4))[0]

    def image_read(address,size):
        need(0x00400000<=address<address+size<=0x01c04000,'Native image read outside pinned executable')
        value=read(address,size)
        need(value==image.get_data(address-0x400000,size),f'Native image read differs from pinned executable at {address:08x},size {size}')
        return value

    classes={}
    def checked_classes(vtable):
        if vtable not in classes:
            image_u32=lambda address:struct.unpack('<I',image_read(address,4))[0]
            locator=image_u32(vtable-4)
            need(image_u32(locator)==0,'Unsupported native RTTI locator')
            hierarchy=image_u32(locator+0x10)
            need(image_u32(hierarchy)==0,'Unsupported native RTTI hierarchy')
            count,array=image_u32(hierarchy+8),image_u32(hierarchy+12)
            need(1<=count<=64,'Invalid native RTTI base count')
            names=[]
            for i in range(count):
                type_descriptor=image_u32(image_u32(array+i*4))
                # The old 160-byte window also included adjacent mutable image data.
                # Authenticate only this bounded NUL-terminated name,not neighboring data.
                expected=image.get_data(type_descriptor+8-0x400000,160)
                need(b'\0' in expected,'Unterminated native RTTI type name')
                size=expected.index(0)+1
                names.append(image_read(type_descriptor+8,size)[:-1].decode('ascii'))
            classes[vtable]=tuple(names)
        return classes[vtable]

    def owner(pointer,kind,backlink,group):
        need(pointer>=0x10000,'Invalid rule-group owner pointer')
        raw=read(pointer,0x18)
        need(kind in checked_classes(struct.unpack_from('<I',raw)[0]),
             'Unexpected rule-group owner RTTI')
        need(u32(pointer+backlink)==group,'Rule-group owner backlink differs')
        uid=struct.unpack_from('<i',raw,0x14)[0]
        need(uid>0,'Invalid rule-group owner UID')
        return dict(pointer=pointer,uid=uid)

    header=read(MANAGER+0xc,16)
    vtable,data=struct.unpack_from('<II',header);count=struct.unpack_from('<b',header,8)[0]
    need(0<count<=127,'Incomplete or invalid master group count')
    getter=struct.unpack('<I',image_read(vtable+0x2c,4))[0]
    need(image_read(getter,len(GET_BYTE_ITEM))==GET_BYTE_ITEM,'Unverified master BYTE-list getter')
    pointers=struct.unpack('<'+str(count)+'I',read(data,count*4))
    need(len(set(pointers))==count and all(x>=0x10000 for x in pointers),
         'Null or duplicate master rule-group pointer')
    rows=[];nation_uids=set();continent_uids=set();shared_kinds=set()
    for ordinal,pointer in enumerate(pointers):
        raw=read(pointer,0x40)
        need(struct.unpack_from('<I',raw)[0]==GROUP_VTABLE,'Unverified rule-group vtable')
        nation,continent=struct.unpack_from('<II',raw,0xc);kind=raw[0x2d]
        need(raw[0x3e]==ordinal,'Master rule-group ordinal differs')
        row=dict(ordinal=ordinal,pointer=pointer,kind=kind,nation=None,continent=None)
        if kind==9:
            row['nation']=owner(nation,'.?AVNATION@@',0x1cc,pointer)
            uid=row['nation']['uid'];need(uid not in nation_uids,'Duplicate country rule-group owner')
            nation_uids.add(uid)
            # Country groups retain their continent pointer but do not own its backlink.
            need(continent==u32(nation+0xc8) and continent>=0x10000,'Country group continent differs')
            need('.?AVCONTINENT@@' in checked_classes(u32(continent)),
                 'Unexpected country continent RTTI')
            row['continent']=dict(pointer=continent,uid=struct.unpack('<i',read(continent+0x14,4))[0])
            need(row['continent']['uid']>0,'Invalid country continent UID')
        elif kind in range(3,9):
            need(not nation,'Continent rule group has a nation owner')
            need(kind not in shared_kinds,'Duplicate shared rule-group kind');shared_kinds.add(kind)
            row['continent']=owner(continent,'.?AVCONTINENT@@',0x7c,pointer)
            uid=row['continent']['uid'];need(uid not in continent_uids,'Duplicate continent rule-group owner')
            continent_uids.add(uid)
        elif kind in (0,1,2,10):
            need(not nation and not continent,'Global rule group has an owner')
            need(kind not in shared_kinds,'Duplicate shared rule-group kind');shared_kinds.add(kind)
        else:raise ValueError('Unreviewed native rule-group kind')
        rows.append(row)
    need(set(range(9)).issubset(shared_kinds),'Incomplete initial shared rule-group set')
    need(current_generation()==generation,'World changed during group snapshot')
    for (address,size),raw in evidence.items():
        need(reader.read(address,size)==raw,'Group snapshot bytes changed during read')
    need(current_generation()==generation,'World changed during group verification')
    return dict(schema=1,status='PASS_STABLE_BOUNDED_MASTER_GROUP_SNAPSHOT_NOT_RUNTIME_ADMISSION',
                world_identity=world_identity,generation=generation,manager=MANAGER,
                groups=rows,bytes_captured=total,read_regions=len(evidence),
                source='DA12F0 master BYTE list;D68B70 owner/kind;D69200 backlinks',
                policy_installed=False,global_suppression_ready=False)
