"""Offline exhaustive valid-length audit; no physical I/O or persistence."""
from pathlib import Path
import ctypes as C
import hashlib
import subprocess
import sys
import tempfile

ROOT = Path(sys.argv[1]).resolve()
RX = ROOT/'plm05/console-receiver'
sys.path[:0] = [str(ROOT/'plm03'),str(ROOT/'plm02/reverse')]
from file_bridge import make,assemble
from model import Mailbox,Receiver
SHIM = r'''
#include "receiver.h"
#include <string.h>
static pl5_receiver r;
int begin(const uint8_t *id, unsigned len, const uint8_t *digest, uint32_t first) {
 pl5_manifest m; memcpy(m.transfer,id,8); m.length=(uint16_t)len; memcpy(m.digest,digest,32);
 pl5_init(&r); return pl5_begin(&r,1,first,&m);
}
static pl5_offer make(uint32_t e, uint16_t n,uint32_t crc) {pl5_offer o={1,e,n,crc};return o;}
int start(uint32_t e,uint16_t n,uint32_t crc){pl5_offer o=make(e,n,crc);return pl5_offer_start(&r,&o);}
int part(uint32_t e,uint16_t n,uint32_t crc,uint16_t i,const uint8_t*p,size_t k){pl5_offer o=make(e,n,crc);return pl5_offer_part(&r,&o,i,p,k);}
int commit(uint32_t e,uint16_t n,uint32_t crc){pl5_offer o=make(e,n,crc);return pl5_offer_commit(&r,&o);}
int finish(void){return pl5_finish(&r);}
size_t readout(uint8_t*p){size_t n=0;const uint8_t*b=pl5_data(&r,&n);if(b&&p)memcpy(p,b,n);return n;}
void abort_rx(void){pl5_abort(&r);}
'''
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d); (tmp/'shim.c').write_text(SHIM)
    subprocess.run(['gcc','-O2','-std=c11','-Wall','-Wextra','-Werror','-fPIC','-shared','-I',str(RX),str(tmp/'shim.c'),str(RX/'receiver.c'),str(RX/'sha256.c'),'-o',str(tmp/'lib.so')],check=True)
    lib=C.CDLL(str(tmp/'lib.so'))
    fields=[C.c_uint32,C.c_uint16,C.c_uint32]
    lib.begin.argtypes=[C.c_char_p,C.c_uint,C.c_char_p,C.c_uint32]
    lib.start.argtypes=fields;lib.commit.argtypes=fields
    lib.part.argtypes=fields+[C.c_uint16,C.c_char_p,C.c_size_t];lib.readout.argtypes=[C.c_void_p];lib.readout.restype=C.c_size_t
    out=C.create_string_buffer(4096)
    blocks=frags=total=0
    for size in range(1,4097):
        data=bytes(((j*157)^(j>>3)^size)&255 for j in range(size))
        m,frames=make(data,size)
        first=0xffffffff-len(frames)+1
        assert lib.begin(size.to_bytes(8,'big'),size,m.digest,first)
        journal={}; reference=Receiver(journal); box=Mailbox(); lease=box.grant('synthetic',1)
        indices=range(len(frames)) if size%2 else reversed(range(len(frames)))
        for i in indices:
            assert box.submit(lease,1,first+i,frames[i])
            o=box.peek(lease); keys=(o.event,o.length,o.crc)
            assert reference.start(o) and lib.start(*keys)
            assert reference.start(o) and lib.start(*keys)
            assert not reference.commit(o) and not lib.commit(*keys)
            for j in reversed(range(o.count)):
                p=box.read(lease,o,j)
                assert reference.receive(o,j,p) and lib.part(*keys,j,p,len(p))
                if j==0:assert reference.receive(o,j,p) and lib.part(*keys,j,p,len(p))
                frags+=1
            assert reference.commit(o) and lib.commit(*keys)
            assert reference.commit(o) and lib.commit(*keys)
            assert box.receipt(lease,o) and box.receipt(lease,o)
            assert not lib.readout(out)
            blocks+=1
        published={}
        assert assemble(journal,published,1,first,m) and published[1,size]==data
        assert lib.finish() and lib.finish()
        assert lib.readout(out)==size and out.raw[:size]==data
        assert hashlib.sha256(out.raw[:size]).digest()==m.digest
        # Receiver intentionally doesn't retain commit state after finalization.
        assert not lib.commit(*keys)
        lib.abort_rx()
        assert not lib.readout(out)
        total+=size
    print(f'PASS exhaustive 4096 file lengths; {blocks} blocks; {frags} fragments; {total} bytes; max-event boundary; repeat commits/receipts; exact reference comparison')
