import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'plm02'/'reverse'))
from model import Mailbox, Receiver
from file_bridge import *
import unittest
import random

class TestBridge(unittest.TestCase):
    def run_file(self,data,reconnect=False):
        m,frames=make(data,7)
        journal={}; published={}; box=Mailbox(); lease=box.grant('approved-phone',1)
        recv=Receiver(journal)
        for i,frame in enumerate(frames):
            self.assertLessEqual(len(frame),500)
            self.assertTrue(box.submit(lease,1,100+i,frame))
            o=box.peek(lease)
            self.assertTrue(recv.start(o))
            for n in reversed(range(o.count)):
                part=box.read(lease,o,n)
                self.assertTrue(recv.receive(o,n,part))
                self.assertTrue(recv.receive(o,n,part))
            self.assertTrue(recv.commit(o))
            if reconnect:
                box.revoke()
                self.assertFalse(box.receipt(lease,o))
                lease=box.grant('approved-phone',2+i)
                recv=Receiver(journal)
                self.assertTrue(recv.start(o))
                for n in range(o.count):
                    self.assertTrue(recv.receive(o,n,box.read(lease,o,n)))
                self.assertTrue(recv.commit(o))
            self.assertTrue(box.receipt(lease,o))
            self.assertEqual(assemble(journal,published,1,100,m),i==len(frames)-1)
            if i<len(frames)-1:self.assertEqual(published,{})
        self.assertEqual(published,{(1,7):data})
        self.assertTrue(assemble(journal,published,1,100,m))
        return journal,published,m
    def test_boundary_lengths(self):
        for n in (1,2,3,281,282,283,564,565,3584,4095,4096):
            self.run_file(random.Random(n).randbytes(n))
    def test_photo_reconnect_every_message(self):
        self.run_file(random.Random(77).randbytes(3584),True)
    def test_max_reconnect_every_message(self):
        self.run_file(bytes(range(256))*16,True)
    def test_binary_all_values(self):
        self.run_file(bytes(range(256)))
    def test_envelope_rejected(self):
        m,f=make(b'\x00',7)
        for bad in (None,b'',f[0]+b'\n',f[0][:-1],f[0].replace(b'AA==',b'AB=='),f[0].replace(b'PLF1',b'PLF2'),f[0].replace(b'|00|',b'|01|')):
            self.assertIsNone(parse(bad))
    def test_bounds(self):
        for d,t in ((b'',1),(bytes(4097),1),(b'x',0),(b'x',2**64),(bytearray(b'x'),1)):
            with self.assertRaises(ValueError):make(d,t)
    def test_corruption(self):
        j,p,m=self.run_file(bytes(600));p={}
        target=j[(1,101)]
        j[(1,101)]=target[:-4]+b'AQAA'
        self.assertFalse(assemble(j,p,1,100,m))
        self.assertEqual(p,{})
    def test_missing_swapped_wrong_manifest(self):
        j,p,m=self.run_file(bytes(600));p={}
        self.assertFalse(assemble(j,p,1,101,m))
        self.assertFalse(assemble(j,p,1,0xffffffff,m))
        self.assertFalse(assemble(j,p,2,100,m))
        j[(1,100)],j[(1,101)]=j[(1,101)],j[(1,100)]
        self.assertFalse(assemble(j,p,1,100,m))
        self.assertEqual(p,{})
    def test_no_overwrite_or_second_file(self):
        j,p,m=self.run_file(b'a')
        m2,f2=make(b'b',7)
        self.assertFalse(assemble({(1,100):f2[0]},p,1,100,m2))
        m3,f3=make(b'b',8)
        self.assertFalse(assemble({(1,100):f3[0]},p,1,100,m3))
        self.assertEqual(p,{(1,7):b'a'})
    def test_no_partial_output(self):
        m,frames=make(bytes(4096),7)
        journal={(1,100+i):f for i,f in enumerate(frames)}
        for i in range(len(frames)):
            copy=dict(journal);del copy[(1,100+i)];p={}
            self.assertFalse(assemble(copy,p,1,100,m));self.assertEqual(p,{})
    def test_bit_flips(self):
        m,frames=make(bytes(range(256)),7)
        for i in range(len(frames[0])):
            for b in range(8):
                x=bytearray(frames[0]);x[i]^=1<<b;p={}
                self.assertFalse(assemble({(1,100):bytes(x)},p,1,100,m))
                self.assertEqual(p,{})

if __name__=='__main__': unittest.main(verbosity=2)
