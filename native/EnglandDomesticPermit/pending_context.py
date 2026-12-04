"""Bounded raw context decoder for the specific 902340 -> D58470 call.

No process API, native calls or writes. The caller supplies a coherent entry
register/stack capture and read callback. Decoding is NOT a permit decision.
"""
import struct
import calendar

RETURN_SITE = 0x00902345
PERSON_VTABLE = 0x015AB12C
CONTRACT_ARRAY_VTABLES = {0x0159CA74, 0x0159CB1C, 0x0159CC44}
CONTRACT_TYPES = {0x012A7F74:'FULL', 0x0154CF9C:'LOAN',
                  0x0157908C:'TRIAL', 0x015794BC:'LEAGUE', 0x0159A8E4:'BASE'}


def decode_pending_context(read, esi, esp, ecx):
    def block(address, size):
        if type(address) is not int or not 0x10000 <= address <= 0xFFFFFFFF-size:
            raise ValueError("invalid bounded pointer")
        result = read(address, size)
        if not isinstance(result, bytes) or len(result) != size:
            raise ValueError("short read")
        return result

    def u32(address):
        return struct.unpack('<I', block(address, 4))[0]

    frame = block(esp, 20)
    returned, person, buyer_team, phase, estimate = struct.unpack('<5I', frame)
    if returned != RETURN_SITE:
        raise ValueError("not the scoped pending-permit caller")
    # At 902340 the four already pushed arguments account for 16 bytes;
    # D58470's return address accounts for four more. Original event argument
    # at caller-local ESP+88 is therefore entry ESP+9C.
    event = u32(esp+0x9C)
    event_person, event_club = struct.unpack('<II', block(event+8, 8))
    pending = block(esi, 0x2C)
    proposed_contract = struct.unpack_from('<I', pending, 4)[0]
    contract = block(proposed_contract, 0x14)
    proposed_club = struct.unpack_from('<I', contract, 8)[0]
    proposed_estimate = struct.unpack_from('<I', contract, 0x10)[0]
    if person != event_person or proposed_club != event_club or estimate != proposed_estimate:
        raise ValueError("pending/event/evaluator identity mismatch")
    if u32(person) != PERSON_VTABLE:
        raise ValueError("unsupported PERSON dynamic type")
    displacement = struct.unpack('<i', block(person-4, 4))[0]
    adjusted_person = person-displacement
    aggregate = adjusted_person+0x24
    # Reproduce only the pointer arithmetic observed at90230A..90231F.
    aggregate_vbtable = u32(aggregate+4)
    back_offset = struct.unpack('<i', block(aggregate_vbtable+4, 4))[0]
    if aggregate+back_offset+4 != person:
        raise ValueError("contract aggregate does not reconstruct PERSON")
    contract_list_header = block(aggregate+0x78, 16)
    main_list_count = struct.unpack_from('<b', contract_list_header, 8)[0]
    if main_list_count < 0:
        raise ValueError("invalid native contract-list count")
    array_vtable, array_data = struct.unpack_from('<II',contract_list_header)
    if array_vtable not in CONTRACT_ARRAY_VTABLES:
        raise ValueError('unsupported native CONTRACT array')
    pointer_bytes = block(array_data,main_list_count*4) if main_list_count else b''
    pointers = struct.unpack('<'+'I'*main_list_count,pointer_bytes)
    if len(set(pointers)) != len(pointers):
        raise ValueError('duplicate native contract pointers')
    contracts=[]
    contract_copies=[]
    for pointer in pointers:
        data=block(pointer,0x24)
        contract_copies.append((pointer,data))
        vtable=struct.unpack_from('<I',data)[0]
        kind=CONTRACT_TYPES.get(vtable,'UNRESOLVED')
        contracts.append({'pointer':pointer,'vtable':vtable,'native_class':kind,
                          'person':struct.unpack_from('<I',data,4)[0],
                          'club':struct.unpack_from('<I',data,8)[0],
                          'club_or_nation_selector':data[0x0C],
                          'period14_raw':data[0x14:0x1C].hex(),
                          'period1C_raw':data[0x1C:0x24].hex()})
    full=[c for c in contracts if c['native_class']=='FULL']
    result = {
        'evidence': 'RAW_CALL_CONTEXT_NOT_ELIGIBILITY_OR_OWNER_PROOF',
        'return_site': returned, 'person': person, 'buyer_team': buyer_team,
        'rules_object': ecx, 'rules_vtable': u32(ecx),
        'phase_identifier': phase, 'estimate_raw': estimate,
        'event': event, 'event_club': event_club,
        'pending': esi, 'pending_flags_after_phase_clear': pending[0x2B],
        'pending_transfer_index': struct.unpack_from('<i', pending, 0x0C)[0],
        'proposed_contract': proposed_contract,
        'proposed_contract_vtable': struct.unpack_from('<I', contract)[0],
        'contract_aggregate': aggregate, 'contract_list_count_raw': main_list_count,
        'contract_list_header_hex': contract_list_header.hex(),
        'listed_contracts':contracts,
        'unique_full_contract_candidate':full[0] if len(full)==1 else None,
        'owner_proven': False, 'transaction_kind_proven': False,
    }
    # A caller whose game thread moved cannot reuse a mixed context.
    if (frame != block(esp,20) or pending != block(esi,0x2C) or contract != block(proposed_contract,0x14)
            or contract_list_header != block(aggregate+0x78,16)
            or (main_list_count and pointer_bytes != block(array_data,main_list_count*4))
            or any(data != block(pointer,len(data)) for pointer,data in contract_copies)):
        raise ValueError("context changed during capture")
    return result


def resolve_pending_purchase(read, canonical, esi, esp, ecx):
    """Read-only typed policy input. canonical(kind,uid) must use actual registries.

    This deliberately supports this ONE native callsite only, and the existing
    non-fallback league rules branches. Unsupported paths remain unresolved.
    No game process is opened, native functions invoked or permits created.
    """
    copies=[]
    def block(p,n):
        if type(p) is not int or not 0x10000<=p<=0xFFFFFFFF-n:
            raise ValueError('invalid typed pointer')
        data=read(p,n)
        if not isinstance(data,bytes) or len(data)!=n:raise ValueError('short typed read')
        copies.append((p,data));return data
    def u32(p):return struct.unpack('<I',block(p,4))[0]
    def identity(kind,p):
        uid=struct.unpack('<i',block(p+0x14,4))[0]
        if uid<=0 or canonical(kind,uid)!=p:raise ValueError('noncanonical '+kind)
        return uid
    def date(raw):
        vt,day,year=struct.unpack('<IhH',raw)
        if vt!=0x154E4C0 or not 1901<=year<=2199 or not 0<=day<365+calendar.isleap(year):
            raise ValueError('unset or invalid contract date')
        return year,day
    ctx=decode_pending_context(block,esi,esp,ecx)
    today_raw=u32(0x1B1EE14);today=(today_raw>>16,today_raw&0xFFFF)
    if not 1901<=today[0]<=2199 or not 0<=today[1]<365+calendar.isleap(today[0]):
        raise ValueError('invalid current date')
    identity('PERSON',ctx['person'])
    active=[]
    for c in ctx['listed_contracts']:
        if c['native_class']=='UNRESOLVED':raise ValueError('unknown listed contract class')
        if c['native_class']!='FULL':continue
        if c['person']!=ctx['person'] or c['club_or_nation_selector']!=0:
            raise ValueError('FULL identity or club selector mismatch')
        start=date(bytes.fromhex(c['period14_raw']));end=date(bytes.fromhex(c['period1C_raw']))
        if start>=end:raise ValueError('invalid contract period')
        # Exact boundary semantics need a real transition fixture; refuse those
        # two days rather than granting through an invented inclusive rule.
        if today in (start,end):raise ValueError('contract date boundary unresolved')
        if start<today<end:active.append(c)
    if len(active)!=1:raise ValueError('unique date-active FULL contract required')
    owner=active[0]['club'];buyer=ctx['event_club']
    proposed=block(ctx['proposed_contract'],0x14)
    if (struct.unpack_from('<I',proposed)[0]!=0x12A7F74 or
            struct.unpack_from('<I',proposed,4)[0]!=ctx['person'] or proposed[0x0C]!=0):
        raise ValueError('proposed contract is not a typed club FULL contract')
    if owner==buyer:raise ValueError('same-owner renewal outside purchase scope')
    def club_team_rules(club):
        identity('CLUB',club)
        cvt=u32(club);getnation=u32(cvt+0x6C)
        if block(getnation,7)!=bytes.fromhex('8b81dc000000c3'):
            raise ValueError('unsupported CLUB nation getter')
        array=block(club+0x64,12);avt,data=struct.unpack_from('<II',array);n=struct.unpack_from('<b',array,8)[0]
        getter=u32(avt+0x2C)
        getter_bytes=bytes.fromhex('8a44240484c07c113a41087d0c8b49040fbec08b0481c20400')
        if block(getter,len(getter_bytes))!=getter_bytes:
            raise ValueError('unsupported CLUB TEAM array getter')
        if not 1<=n<=127:raise ValueError('missing CLUB teams')
        team=u32(data);identity('TEAM',team)
        if u32(team+0x38)!=club or block(team+0x40,1)!=b'\0' or u32(team+0x3C)!=0:
            raise ValueError('club first TEAM is not canonical senior club TEAM')
        nation=u32(club+0xDC);identity('NATION',nation)
        if u32(nation)!=0x15AA73C or block(0x1B1EDE4,1)==b'\0':
            raise ValueError('native nation league context unavailable')
        wrapper=u32(nation+0x1CC)
        if not wrapper:
            country=u32(nation+0xC8)
            if not country:raise ValueError('default country fallback not implemented')
            wrapper=u32(country+0x7C)
        state=u32(wrapper+0x28);rules=u32(state+0x5C)
        return team,rules,u32(rules)
    owner_team,owner_rules,owner_vt=club_team_rules(owner)
    buyer_team,buyer_rules,buyer_vt=club_team_rules(buyer)
    if buyer_team!=ctx['buyer_team'] or buyer_rules!=ctx['rules_object']:
        raise ValueError('requested TEAM or rules differs from typed buyer')
    transfer= u32(esp+0x24)
    index=ctx['pending_transfer_index'];head=block(0x1923EA8+8,12)
    vt,data,count=struct.unpack('<IIi',head)
    getter_bytes=bytes.fromhex('8b44240485c07c0e3b41087d098b49048b0481c20400')
    if block(u32(vt+0x2C),len(getter_bytes))!=getter_bytes:
        raise ValueError('unsupported transfer manager array getter')
    if not 0<=index<count<=1000000 or u32(data+4*index)!=transfer:
        raise ValueError('pending transfer index differs from native manager')
    # Same completed/invalid-state guard used by9021C0/A148E0.
    if block(transfer+0x24,1)[0] in {2,3,0x14,0x0F,0x19,0x10,4}:
        raise ValueError('native transfer state already excluded')
    result={'abi':1,'bytes':56,'person_uid':identity('PERSON',ctx['person']),
            'contract_owner_uid':identity('TEAM',owner_team),'buyer_uid':identity('TEAM',buyer_team),
            'owner_rules_vtable':owner_vt,'buyer_rules_vtable':buyer_vt,
            'transaction_kind':1,'canonical_person':1,'canonical_owner':1,'canonical_buyer':1,
            'unique_active_main_contract':1,'buyer_matches_request':1,'cancelled_or_failed':0,
            'NativeContext':ctx,'Status':'TYPED_READ_ONLY_INPUT_NOT_FM_RUNTIME_APPROVAL'}
    if any(read(p,len(data))!=data for p,data in copies):raise ValueError('typed input changed during capture')
    return result
