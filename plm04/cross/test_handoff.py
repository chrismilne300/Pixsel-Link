"""Host-only composition: READY bytes from actual C wire parser, then PLM03
binary envelope and unchanged PLM02 reverse receiver. NOT physical console I/O."""
import json,sys
from pathlib import Path
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'plm03'))
sys.path.insert(0,str(root/'plm02'/'reverse'))
from file_bridge import make,assemble
from model import Mailbox,Receiver
def main():
    rows=json.loads(Path(sys.argv[1]).read_text())
    assert [r['length'] for r in rows]==[1,9,10,11,19,20,21,255,256,3584,4096]
    messages=0; payload_bytes=0
    for row in rows:
        payload=bytes.fromhex(row['received']);expected=bytes.fromhex(row['expected'])
        assert len(payload)==row['length'] and payload==expected
        n=row['length']; m,frames=make(payload,n)
        journal={};published={};mail=Mailbox(); lease=mail.grant('local-test',1)
        for i,frame in enumerate(frames):
            assert mail.submit(lease,1,100+i,frame)
            o=mail.peek(lease);receiver=Receiver(journal);assert receiver.start(o)
            for j in reversed(range(o.count)):
                data=mail.read(lease,o,j);assert receiver.receive(o,j,data)
                assert receiver.receive(o,j,data)
            assert receiver.commit(o)
            # Drop the first receipt and re-grant same approved peer.
            mail.revoke();assert not mail.receipt(lease,o)
            lease=mail.grant('local-test',i+2);assert mail.receipt(lease,o)
            assert assemble(journal,published,1,100,m)==(i==len(frames)-1)
            messages+=1
        assert published=={(1,n):expected};payload_bytes+=n
    print(f'PASS {len(rows)} READY-to-reference-receiver scenarios; {messages} mailbox messages; {payload_bytes} bytes')
if __name__=='__main__':main()
