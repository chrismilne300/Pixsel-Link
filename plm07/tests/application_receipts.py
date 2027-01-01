"""Offline end-to-end application fixture using unchanged PLM02/03/05 code.

No sockets, Bluetooth, console-port driver, persistence or authentication.
Python controls a host-compiled copy of the existing console receiver.
"""
import ctypes as C
import hashlib
from pathlib import Path
import random
import subprocess
import sys
import tempfile

ROOT = Path(sys.argv[1]).resolve()
LIFECYCLE = Path(sys.argv[2]).resolve()
RX = ROOT/'plm05/console-receiver'
sys.path[:0] = [str(ROOT/'plm03'), str(ROOT/'plm02/reverse'), str(LIFECYCLE)]
from file_bridge import make, assemble
from model import Mailbox, Receiver
from receipt_lifecycle import Attempt, Sender, ReceiptSource

SHIM = r"""
#include "receiver.h"
#include <string.h>
static pl5_receiver r;
static pl5_offer m(uint16_t g,uint32_t e,uint16_t n,uint32_t crc) {
    pl5_offer o={g,e,n,crc};return o;
}
int begin(const uint8_t *id,uint16_t n,const uint8_t *sha,uint16_t game,uint32_t event) {
    pl5_manifest a;
    memcpy(a.transfer,id,8);a.length=n;memcpy(a.digest,sha,32);
    pl5_init(&r);return pl5_begin(&r,game,event,&a);
}
int start(uint16_t g,uint32_t e,uint16_t n,uint32_t crc) {
    pl5_offer o=m(g,e,n,crc);return pl5_offer_start(&r,&o);
}
int part(uint16_t g,uint32_t e,uint16_t n,uint32_t crc,uint16_t i,const uint8_t *p,size_t k) {
    pl5_offer o=m(g,e,n,crc);return pl5_offer_part(&r,&o,i,p,k);
}
int commit(uint16_t g,uint32_t e,uint16_t n,uint32_t crc) {
    pl5_offer o=m(g,e,n,crc);return pl5_offer_commit(&r,&o);
}
int finish(void){return pl5_finish(&r);}
size_t readout(uint8_t *p){size_t n=0;const uint8_t *b=pl5_data(&r,&n);if(b)memcpy(p,b,n);return n;}
void abort_rx(void){pl5_abort(&r);}
int erased(void){const uint8_t *p=(const uint8_t*)&r;for(size_t i=0;i<sizeof(r);i++)if(p[i])return 0;return 1;}
"""

def fixtures():
    # Locally generated examples; no real personal message, photo or save.
    yield "short-message", "Hello from Pixsel Link! Café ☀".encode("utf-8")
    yield "mono-bitmap", bytes(((i//8) ^ (i%8)) & 1 and 0xaa or 0x55 for i in range(512))
    yield "demo-game-data", bytes((i//32)%5 for i in range(1024))
    yield "maximum-binary", random.Random(7).randbytes(4096)

with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    (tmp/'shim.c').write_text(SHIM)
    subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-I',str(RX),str(tmp/'shim.c'),str(RX/'receiver.c'),str(RX/'sha256.c'),'-o',str(tmp/'lib.so')],check=True)
    lib=C.CDLL(str(tmp/'lib.so'))
    U16,U32,P=C.c_uint16,C.c_uint32,C.c_char_p
    fields=[U16,U32,U16,U32]
    lib.begin.argtypes=[P,U16,P,U16,U32]
    lib.start.argtypes=fields
    lib.part.argtypes=fields+[U16,P,C.c_size_t]
    lib.commit.argtypes=fields
    lib.readout.argtypes=[C.c_void_p]
    lib.readout.restype=C.c_size_t
    lib.abort_rx.restype=None
    out=C.create_string_buffer(4096)
    def readout():
        n=lib.readout(out)
        return out.raw[:n]

    def launch(game,first,manifest,frames):
        a=Attempt(game,first,manifest)
        s=Sender(a,frames)
        r=ReceiptSource(a)
        box=Mailbox()
        lease=box.grant("synthetic",1)
        journal={}
        reference=Receiver(journal)
        assert lib.begin(manifest.transfer.to_bytes(8,"big"),manifest.length,manifest.digest,game,first)
        assert not readout() and not s.confirmed and r.retry(a) is None
        return a,s,r,box,lease,reference,journal

    def stage_all(state,frames,indices,hold_last=False):
        a,s,r,box,lease,reference,journal=state
        order=list(indices)
        held=None
        for i in order:
            event=a.first_event+i
            assert box.submit(lease,a.game,event,frames[i])
            o=box.peek(lease)
            k=(o.game,o.event,o.length,o.crc)
            assert reference.start(o) and lib.start(*k)
            for j in reversed(range(o.count)):
                b=box.read(lease,o,j)
                assert reference.receive(o,j,b) and lib.part(*k,j,b,len(b))
            assert reference.commit(o) and lib.commit(*k)
            assert reference.commit(o) and lib.commit(*k)
            assert box.receipt(lease,o) and box.receipt(lease,o)
            if hold_last and i==order[-1]:
                held=o
            else:
                assert s.staged(o,a) and s.staged(o,a)
            assert not s.confirmed and not readout() and r.retry(a) is None
        return journal,held

    game=7
    attempts=completed=cancelled=blocks=total=0
    for idx,(name,data) in enumerate(fixtures(),1):
        m,frames=make(data,idx)
        first=100
        # Cancel an in-progress attempt, with no final publication.
        state=launch(game,first,m,frames);a,s,r,*_=state
        stage_all(state,frames,range(1))
        assert r.verified(readout()) is None
        s.cancel();r.cancel();lib.abort_rx()
        assert lib.erased() and not readout() and not s.confirmed and r.retry(a) is None
        attempts+=1;cancelled+=1

        # Finish a fresh attempt, but lose the final response.
        state=launch(game,first,m,frames);a,s,r,*_=state
        journal,_=stage_all(state,frames,reversed(range(len(frames))))
        published={}
        assert assemble(journal,published,game,first,m) and published[game,m.transfer]==data
        assert lib.finish() and readout()==data
        old_receipt=r.verified(readout())
        assert old_receipt is not None and not s.confirmed
        assert r.finalizations==1
        # Caller cancels before confirmation; no old attempt may be revived.
        s.cancel();r.cancel();lib.abort_rx()
        assert lib.erased() and not readout() and r.retry(a) is None
        assert not s.accept(old_receipt)
        attempts+=1;cancelled+=1

        # Same file identity in a new, separately created local attempt.
        state=launch(game,first,m,frames);a,s,r,*_=state
        assert not s.accept(old_receipt)
        _,held=stage_all(state,frames,range(len(frames)),hold_last=True)
        assert held is not None and not s.all_staged
        assert not s.accept(old_receipt) and not s.confirmed
        assert lib.finish()
        observed=readout()
        assert hashlib.sha256(observed).digest()==m.digest and observed==data
        # A final confirmation response is lost: cached receipt is repeated,
        # not an extra publication or extra console receiver Commit.
        good=r.verified(observed)
        assert good is not None and not s.confirmed
        recovered=r.retry(a)
        assert recovered==good and not s.accept(recovered) and not s.confirmed
        assert not s.staged(held,old_receipt.attempt)
        assert s.staged(held,a) and s.all_staged and not s.confirmed
        assert s.accept(recovered) and s.confirmed
        for _ in range(3):
            assert s.accept(r.retry(a)) and s.confirmed
        assert r.finalizations==1 and readout()==data
        r.cancel();lib.abort_rx();assert lib.erased()
        assert r.retry(a) is None
        completed+=1;attempts+=1;blocks+=len(frames);total+=len(data)
        print(f"PASS {name}: {len(data)} bytes, {len(frames)} existing PLF1 blocks, one final RAM confirmation")
    print(f"PASS {completed} confirmed files, {cancelled} cancelled attempts, {attempts} total attempts, {blocks} confirmed blocks, {total} exact bytes")
