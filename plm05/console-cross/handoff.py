"""Use bytes independently returned by C ATT readback, not direct mailbox access."""
import ctypes as C
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import zlib

src, bridge, evidence = map(lambda p: Path(p).resolve(), sys.argv[1:4])
sys.path.insert(0, str(bridge.parent))
from file_bridge import make
SHIM = r"""
#include "receiver.h"
#include <string.h>
static pl5_receiver r;
int begin(const uint8_t *id, unsigned len, const uint8_t *digest) {
    pl5_manifest m;
    memcpy(m.transfer,id,8); m.length=len; memcpy(m.digest,digest,32);
    pl5_init(&r); return pl5_begin(&r,1,100,&m);
}
int offer(unsigned i, const uint8_t *p,unsigned n,unsigned crc) {
    pl5_offer o={1,100+i,n,crc};
    if(!pl5_offer_start(&r,&o)) return 0;
    for(unsigned j=(n+9)/10;j;j--) {
        unsigned off=(j-1)*10, count=n-off; if(count>10)count=10;
        if(!pl5_offer_part(&r,&o,j-1,p+off,count) ||
           !pl5_offer_part(&r,&o,j-1,p+off,count))return 0;
    }
    return pl5_offer_commit(&r,&o);
}
int finish(void){return pl5_finish(&r);}
unsigned readout(uint8_t *p){size_t n=0;const uint8_t *b=pl5_data(&r,&n);if(b)memcpy(p,b,n);return n;}
"""
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    (tmp/'shim.c').write_text(SHIM)
    subprocess.run(['gcc','-Wall','-Wextra','-Werror','-std=c11','-shared','-fPIC','-I',str(src),str(tmp/'shim.c'),str(src/'receiver.c'),str(src/'sha256.c'),'-o',str(tmp/'rx.so')],check=True)
    lib = C.CDLL(str(tmp/'rx.so'))
    lib.begin.argtypes = [C.c_char_p,C.c_uint,C.c_char_p]
    lib.offer.argtypes = [C.c_uint,C.c_char_p,C.c_uint,C.c_uint]
    lib.readout.argtypes = [C.c_void_p]
    total = blocks = cases = 0
    out = C.create_string_buffer(4096)
    for idx,row in enumerate(json.loads(evidence.read_text()),1):
        expected, data = bytes.fromhex(row['expected']),bytes.fromhex(row['received'])
        assert expected == data and len(data)==row['length']
        m, frames = make(data,idx)
        assert lib.begin(idx.to_bytes(8,'big'),m.length,m.digest)
        for i in reversed(range(len(frames))):
            frame=frames[i]
            assert lib.offer(i,frame,len(frame),zlib.crc32(frame))
            assert lib.readout(out)==0
            if i: assert not lib.finish()
            blocks+=1
        assert lib.finish()
        assert lib.readout(out)==len(expected) and out.raw[:len(expected)]==expected
        assert hashlib.sha256(out.raw[:len(expected)]).digest()==m.digest
        total+=len(expected); cases+=1
    assert cases==11 and total==8282
    print(f"PASS {cases} independently read-back file handoffs, {blocks} PLF1 blocks, {total} exact binary bytes")
