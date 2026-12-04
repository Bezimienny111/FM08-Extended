"""Read-only EXT converter intake. Format recognition is not conversion approval."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import zlib
from verify_release_fixture import NativeStream
import workbench as wb

HEADER_802=bytes.fromhex('02017461642e770400')
HEADER_702=bytes.fromhex('02017461642e300400')
HEADER_HISTORY_DATA=bytes.fromhex('02017461642e010000')
MAIN=('people_db.dat','server_db.dat','client_db.dat','lang_db.dat')
HISTORY=tuple(group+'_hist_'+part+'.dat' for group in ('pl','non_pl') for part in ('dt','id','index'))


def expected_header(name):
    # History dt/id use their own v1 container, shared by observed FM07/FM08 files.
    return HEADER_HISTORY_DATA if name in HISTORY and not name.endswith('_index.dat') else HEADER_802


def metadata(path):
    raw=path.read_bytes()
    if len(raw)>1048576 or b'<!DOCTYPE' in raw.replace(b'\0',b'').upper() or b'<!ENTITY' in raw.replace(b'\0',b'').upper():raise ValueError('Unsupported/oversized database metadata')
    root=ET.fromstring(raw)
    if root.tag!='properties':raise ValueError('Not SI database properties')
    result={}
    for item in root.findall('string'):
        key=item.get('id')
        if not key or key in result:raise ValueError('Missing/duplicate metadata property')
        result[key]=item.get('value',item.text or '')
    return result


def body(path):
    with path.open('rb') as f:
        header=f.read(9);head=f.read(32)
    if len(header)!=9 or len(head)<4:raise ValueError('Truncated database input')
    compressed=len(head)>=2 and head[0]&15==8 and ((head[0]<<8)|head[1])%31==0
    digest=hashlib.sha256();size=0;prefix=b''
    if compressed:
        stream=NativeStream(path)
        try:
            while True:
                chunk=stream.read(1048576)
                if not chunk:break
                if len(prefix)<32:prefix+=chunk[:32-len(prefix)]
                size+=len(chunk);digest.update(chunk)
        finally:stream.close()
    else:
        with path.open('rb') as f:
            f.read(9)
            while True:
                chunk=f.read(1048576)
                if not chunk:break
                if len(prefix)<32:prefix+=chunk[:32-len(prefix)]
                size+=len(chunk);digest.update(chunk)
                if size>1073741824:raise ValueError('Unexpected native body size')
    return dict(header_hex=header.hex(),compression='ZLIB_CHECKSUM_AND_EOF_PASS' if compressed else 'RAW_BODY_NOT_TYPED_VALIDATED',
                expanded_bytes=size,expanded_sha256=digest.hexdigest(),prefix_hex=prefix.hex(),leading_int32=struct.unpack_from('<i',prefix)[0] if len(prefix)>=4 else None)


def classify_manifest(folder):
    path=folder/'manifest.json'
    if not path.exists():return dict(classification='UNDECLARED_CANDIDATE_NOT_COMPATIBILITY_PROOF',evidence=None)
    if path.stat().st_size>4194304:raise ValueError('Oversized root manifest')
    m=json.loads(path.read_text(encoding='utf-8-sig'))
    if not isinstance(m,dict):raise ValueError('Root manifest is not an object')
    variant=m.get('Variant');requires=m.get('RequiresModernUefaModule')
    if variant not in (None,'CLASSIC','EXT') or requires not in (None,True,False) or (requires is not None and type(requires) is not bool):raise ValueError('Unknown/invalid explicit database declaration')
    if variant=='CLASSIC' and requires is True or variant=='EXT' and requires is False:raise ValueError('Conflicting classic/EXT declarations')
    modern=variant=='EXT' or requires is True
    return dict(classification='DECLARED_EXT_PROFILE_COMPATIBILITY_PENDING' if modern else 'DECLARED_CLASSIC_CANDIDATE' if variant=='CLASSIC' or requires is False else 'UNDECLARED_CANDIDATE_NOT_COMPATIBILITY_PROOF',
                evidence='manifest.json',variant=variant,requires_modern_uefa=requires,parent_hashes_are_not_current_file_acceptance=True)


def inspect_source(source):
    source=Path(source).resolve()
    report=dict(schema=1,source=str(source),status='REFUSED_INPUT',recognized_format=False,conversion_ready=False,native_writes=0,reasons=[],scope='Intake metadata/header/compression checks only. Native entity structures and exact UEFA profile remain separate gates.')
    if not source.is_dir():report['reasons'].append('Expected a database directory; save files and other single files are unsupported');return report
    before=wb.inventory(source);report['source_files']=before
    required=MAIN+HISTORY
    missing=[name for name in required if name not in before]
    xml=source/(source.name+'.xml')
    if missing:report['reasons'].append('Incomplete database files: '+', '.join(missing))
    if not xml.is_file():report['reasons'].append('Missing native database XML matching its folder name')
    if report['reasons']:return report
    try:
        props=metadata(xml);report['properties']=props
        heads={}
        for name in required:
            with (source/name).open('rb') as stream:heads[name]=stream.read(9)
        report['header_signatures']={name:h.hex() for name,h in heads.items()}
        if props.get('required_version')!='8.0.2':raise ValueError('Unsupported required_version '+str(props.get('required_version')))
        if any(h!=expected_header(name) for name,h in heads.items()):raise ValueError('Typed DAT signature differs from observed FM08 8.0.2 profile')
        report['bodies']={name:body(source/name) for name in MAIN}
        for name in MAIN[:3]:
            if report['bodies'][name]['expanded_bytes']<16:raise ValueError('Truncated native main body '+name)
        report['declaration']=classify_manifest(source)
        report['recognized_format']=True
        report['status']='FM08_802_FORMAT_CANDIDATE_NATIVE_STRUCTURES_PENDING'
        if any(report['bodies'][name]['compression'].startswith('RAW') for name in MAIN[:3]):report['reasons'].append('Uncompressed main file: current isolated legacy reader needs an explicit adapter before native entity validation')
        if report['declaration']['classification'].startswith('DECLARED_EXT'):report['reasons'].append('Existing EXT declaration requires matching versioned module profile; do not convert again as classic')
        report['not_proved']=['Complete COMP/TEAM/PERSON identity and relation coverage','Initial UEFA inputs and target profile compatibility','Safe application plan','SI/new career/season acceptance']
    except (ValueError,KeyError,ET.ParseError,zlib.error) as e:report['reasons'].append(str(e))
    if wb.inventory(source)!=before:raise ValueError('Source changed during converter intake')
    return report


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();source,output=Path(a.source).resolve(),Path(a.output).resolve()
    if output==source or source in output.parents:raise ValueError('Intake report must stay outside source')
    report=inspect_source(source);wb.dump_new(output,report)
    print(json.dumps(dict(status=report['status'],recognized_format=report['recognized_format'],conversion_ready=False,reasons=report['reasons']),indent=2))


if __name__=='__main__':main()
