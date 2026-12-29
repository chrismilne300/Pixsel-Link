"""Generate C fixtures from unmodified PLM03 and PLM02 reference implementations."""
import sys, zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'plm03'))
sys.path.insert(0,str(ROOT/'plm02'/'reverse'))
from file_bridge import make
from model import Mailbox,Receiver
def ci(data):return '{'+','.join('0x%02x'%x for x in data)+'}'
lengths=[1,2,3,9,10,11,55,56,63,64,65,281,282,283,564,565,3584,4095,4096]
print('/* generated from exact PLM03 file_bridge and PLM02 Mailbox */')
print('typedef struct {const uint8_t *s; uint16_t n; uint32_t crc;} specimen;')
print('typedef struct {pl5_manifest m; const specimen *arr; uint16_t count;} fixture;')
for i,n in enumerate(lengths):
    data=bytes(((j*157)^(j>>3)^n)&255 for j in range(n))
    manifest,frames=make(data,0x1234567890abcdef+i)
    box=Mailbox();lease=box.grant('test',1);journal={}
    print(f'static const specimen chunks_{i}[]={{')
    for j,f in enumerate(frames):
        assert box.submit(lease,1,100+j,f)
        o=box.peek(lease);receiver=Receiver(journal);assert receiver.start(o)
        for k in reversed(range(o.count)):
            assert receiver.receive(o,k,box.read(lease,o,k))
        assert receiver.commit(o)
        assert receiver.commit(o)
        assert box.receipt(lease,o)
        assert o.length==len(f) and o.crc==zlib.crc32(f)
        print(' {(const uint8_t *)"'+f.decode()+'",'+f'{o.length},0x{o.crc:08x}u'+'},')
    print('};')
print('static const fixture cases[]={')
for i,n in enumerate(lengths):
    data=bytes(((j*157)^(j>>3)^n)&255 for j in range(n));m,frames=make(data,0x1234567890abcdef+i)
    print(' {{'+ci(m.transfer.to_bytes(8,'big'))+f',{n},'+ci(m.digest)+'},'+f'chunks_{i},{len(frames)}'+'},')
print('};')
