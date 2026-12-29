"""Connect the C RAM staging model to unchanged Python PLM02 + file bridge.
Only trusted host test code calls receipt after verifying the final output."""
import ctypes as C
from pathlib import Path
import sys
import tempfile
import subprocess
import random
import zlib
from file_bridge import make, assemble
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'plm02'/'reverse'))
from model import Mailbox, Receiver

SHIM = r'''
#include "mailbox.h"
static pl_ram_mailbox m;
void init(void) { pl_ram_init(&m); }
int grant(uint32_t l,uint16_t mtu){return pl_ram_grant(&m,l,true,true,mtu);}
int begin(uint32_t l,uint32_t e,uint32_t n,uint32_t crc){return pl_ram_begin(&m,l,e,n,crc);}
int write_chunk(uint32_t l,uint32_t e,uint32_t o,const uint8_t *b,size_t n){return pl_ram_write(&m,l,e,o,b,n);}
int finish(uint32_t l,uint32_t e){return pl_ram_commit(&m,l,e);}
int read_chunk(uint32_t l,uint32_t e,uint32_t o,uint8_t *b,size_t n){return pl_ram_read(&m,l,e,o,b,n);}
int receipt(uint32_t l,uint32_t e){return pl_ram_receipt(&m,l,e);}
'''
def check(source):
    with tempfile.TemporaryDirectory() as tmp:
        f=Path(tmp); (f/'shim.c').write_text(SHIM)
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-I',str(source),str(source/'mailbox.c'),str(f/'shim.c'),'-o',str(f/'test.so')],check=True)
        lib=C.CDLL(str(f/'test.so'))
        u=C.c_uint32; p=C.c_void_p; sz=C.c_size_t
        for name,args in [('grant',[u,C.c_uint16]),('begin',[u,u,u,u]),('write_chunk',[u,u,u,p,sz]),('finish',[u,u]),('read_chunk',[u,u,u,p,sz]),('receipt',[u,u])]:
            fn=getattr(lib,name);fn.argtypes=args;fn.restype=C.c_int
        lib.init.argtypes=[];lib.init.restype=None
        cases=0; messages=0; payload_bytes=0
        for mtu in (23,64,247,517):
            for size in (1,282,283,3584,4096):
                lib.init();l=100+cases;event=55
                data=random.Random(size).randbytes(size)
                assert lib.grant(l,mtu)==0
                assert lib.begin(l,event,len(data),zlib.crc32(data))==0
                assert lib.receipt(l,event)!=0
                step=min(244,mtu-3)
                for o in range(0,size,step):
                    chunk=data[o:o+step]
                    assert lib.write_chunk(l,event,o,chunk,len(chunk))==0
                    assert lib.write_chunk(l,event,o,chunk,len(chunk))==0
                assert lib.finish(l,event)==0
                staged=C.create_string_buffer(size)
                assert lib.read_chunk(l,event,0,staged,size)==0
                assert staged.raw==data
                manifest,frames=make(staged.raw,7)
                journal={}; published={}; box=Mailbox(); lease=box.grant('approved-phone',1)
                for i,frame in enumerate(frames):
                    assert box.submit(lease,1,100+i,frame)
                    offer=box.peek(lease);rx=Receiver(journal);assert rx.start(offer)
                    for j in reversed(range(offer.count)):
                        d=box.read(lease,offer,j)
                        assert rx.receive(offer,j,d)
                    assert rx.commit(offer)
                    box.revoke();lease=box.grant('approved-phone',i+2)
                    assert box.receipt(lease,offer)
                    assert assemble(journal,published,1,100,manifest)==(i==len(frames)-1)
                    messages+=1
                assert published=={(1,7):data}
                # Only this trusted integration harness declares a final receipt.
                assert lib.receipt(l,event)==0
                assert lib.read_chunk(l,event,0,staged,size)!=0
                cases+=1;payload_bytes+=size
        print(f'PASS {cases} cross-model transfers, {messages} mailbox messages, {payload_bytes} payload bytes')
if __name__=='__main__':
    check(Path(sys.argv[1]).resolve())
