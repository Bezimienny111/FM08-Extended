"""Complete supported SERVER CLUB_BASE suffix after names/kits; unknown fields stay opaque."""
import struct
from io import BytesIO


def need(ok,why):
    if not ok:raise ValueError(why)


def encode(row):
    teams=row['TeamIndices'];refs=[bytes.fromhex(x)for x in row['OpaqueReferenceRowsHex']]
    triples=[bytes.fromhex(x)for x in row['OpaqueTripleReferenceRowsHex']]
    flags=bytes.fromhex(row['OpaqueFlagsHex']);kits=[bytes.fromhex(x)for x in row['OpaqueKitRowsHex']]
    need(len(teams)<=127 and len(set(teams))==len(teams)and all(type(i)is int and 0<=i<=2147483647 for i in teams),'Invalid CLUB TEAM indices')
    need(len(refs)<=127 and all(len(x)==8 for x in refs),'Invalid opaque CLUB reference rows')
    need(len(triples)<=32767 and all(len(x)==14 for x in triples),'Invalid opaque CLUB triple-reference rows')
    need(len(flags)==17 and len(kits)<=127 and all(len(x)==20 for x in kits),'Invalid opaque CLUB flags/kit rows')
    return (bytes([len(teams)])+b''.join(struct.pack('<i',i)for i in teams)+bytes([len(refs)])+b''.join(refs)
        +struct.pack('<H',len(triples))+b''.join(triples)+flags+bytes([len(kits)])+b''.join(kits))


def decode(raw):
    need(isinstance(raw,bytes)and 22<=len(raw)<=1024*1024,'CLUB suffix outside supported bounds')
    stream=BytesIO(raw)
    def take(n):
        b=stream.read(n);need(len(b)==n,'Truncated CLUB suffix');return b
    def count():
        n=take(1)[0];need(n<=127,'Signed CLUB list count invalid');return n
    teams=[struct.unpack('<i',take(4))[0]for _ in range(count())]
    refs=[take(8).hex()for _ in range(count())]
    n=struct.unpack('<H',take(2))[0];need(n<=32767,'Signed CLUB reference count invalid')
    triples=[take(14).hex()for _ in range(n)];flags=take(17).hex();kits=[take(20).hex()for _ in range(count())]
    need(stream.tell()==len(raw),'Unread bytes after complete CLUB suffix')
    row=dict(TeamIndices=teams,OpaqueReferenceRowsHex=refs,OpaqueTripleReferenceRowsHex=triples,OpaqueFlagsHex=flags,OpaqueKitRowsHex=kits)
    need(encode(row)==raw,'Complete CLUB suffix inverse differs');return row
