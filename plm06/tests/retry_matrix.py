"""Offline application receiver resilience test; no Bluetooth, hardware, or writes."""
import ctypes as C
import hashlib
import random
from pathlib import Path
import subprocess
import sys
import tempfile
import zlib

src, bridge = (Path(p).resolve() for p in sys.argv[1:3])
sys.path.insert(0, str(bridge.parent))
from file_bridge import make

SHIM = r"""
#include "receiver.h"
#include <string.h>
static pl5_receiver rx;
static pl5_offer o(unsigned g,unsigned e,unsigned n,unsigned crc) {
    pl5_offer v={(uint16_t)g,e,(uint16_t)n,crc}; return v;
}
int begin(const uint8_t *id,unsigned n,const uint8_t *sha,unsigned game,unsigned event) {
    pl5_manifest m; memcpy(m.transfer,id,8); m.length=n; memcpy(m.digest,sha,32);
    return pl5_begin(&rx,game,event,&m);
}
int start(unsigned g,unsigned e,unsigned n,unsigned crc) {
    pl5_offer v=o(g,e,n,crc);return pl5_offer_start(&rx,&v);
}
int part(unsigned g,unsigned e,unsigned n,unsigned crc,unsigned i,const uint8_t *p,unsigned len) {
    pl5_offer v=o(g,e,n,crc);return pl5_offer_part(&rx,&v,i,p,len);
}
int commit(unsigned g,unsigned e,unsigned n,unsigned crc) {
    pl5_offer v=o(g,e,n,crc);return pl5_offer_commit(&rx,&v);
}
int finish(void){return pl5_finish(&rx);}
void abort_rx(void){pl5_abort(&rx);}
unsigned readout(uint8_t *p){size_t n=0;const uint8_t *b=pl5_data(&rx,&n);if(b)memcpy(p,b,n);return n;}
int erased(void){const uint8_t *p=(const uint8_t*)&rx;for(size_t i=0;i<sizeof(rx);i++)if(p[i])return 0;return 1;}
"""
SIZES=(1,2,3,10,281,282,283,564,565,1024,2048,4095,4096)
SEEDS=(17,29,53,97)
with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp)
    (tmp/'shim.c').write_text(SHIM)
    subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-I',str(src),str(tmp/'shim.c'),str(src/'receiver.c'),str(src/'sha256.c'),'-o',str(tmp/'rx.so')],check=True)
    lib=C.CDLL(str(tmp/'rx.so'))
    U=C.c_uint
    lib.begin.argtypes=[C.c_char_p,U,C.c_char_p,U,U]
    lib.start.argtypes=[U]*4
    lib.part.argtypes=[U]*5+[C.c_char_p,U]
    lib.commit.argtypes=[U]*4
    lib.readout.argtypes=[C.c_void_p]
    lib.readout.restype=U
    out=C.create_string_buffer(4096)
    scenarios=blocks=total=retries=incomplete=stale=aborts=0
    game=7
    def hidden():
        assert lib.readout(out)==0
    def metadata(frame, event):
        return game,event,len(frame),zlib.crc32(frame)
    def send(meta,frame,i):
        p=frame[i*10:i*10+10]
        return lib.part(*meta,i,p,len(p))
    for seed in SEEDS:
        rng=random.Random(seed)
        for size in SIZES:
            body=bytes(rng.randrange(256) for _ in range(size))
            identity=(seed<<16)|size
            m,frames=make(body,identity)
            first=0xffffffff-len(frames)+1 if seed==97 else 100
            def begin():
                assert lib.begin(identity.to_bytes(8,'big'),size,m.digest,game,first)
                hidden()
            lib.abort_rx();assert lib.erased()
            # Interruption after partial offer: no data exposed, explicit abort erases.
            begin()
            meta=metadata(frames[0],first)
            assert lib.start(*meta)
            assert send(meta,frames[0],0)
            assert not lib.commit(*meta);hidden()
            assert not lib.finish();hidden()
            lib.abort_rx();assert lib.erased();hidden();aborts+=1
            # Restart with the same approved manifest in a fresh local receiver.
            begin()
            order=list(range(len(frames)));rng.shuffle(order)
            previous=None
            for seq,i in enumerate(order):
                frame=frames[i];meta=metadata(frame,first+i)
                assert lib.start(*meta)
                if previous is not None:
                    assert not lib.commit(*previous);stale+=1
                ids=list(range((len(frame)+9)//10));rng.shuffle(ids)
                missing=ids.pop()
                for j in ids:
                    assert send(meta,frame,j)
                    assert send(meta,frame,j)
                assert not lib.commit(*meta);incomplete+=1;hidden()
                assert not lib.finish();hidden()
                assert lib.start(*meta)  # repeated Offer after lost response
                assert send(meta,frame,missing)
                assert lib.commit(*meta)
                for _ in range(3):
                    assert lib.commit(*meta);retries+=1;hidden()
                previous=meta;blocks+=1
            assert lib.finish()
            assert lib.finish()
            assert lib.readout(out)==size and out.raw[:size]==body
            assert hashlib.sha256(out.raw[:size]).digest()==m.digest
            assert not lib.commit(*previous) # no staged offer after completion
            lib.abort_rx();assert lib.erased();hidden();aborts+=1
            scenarios+=1;total+=size
    print(f"PASS {scenarios} deterministic file/restart scenarios, {blocks} blocks, {total} exact bytes")
    print(f"PASS {retries} repeated Commit, {incomplete} incomplete Commit, {stale} delayed previous Commit, {aborts} full erasures")
