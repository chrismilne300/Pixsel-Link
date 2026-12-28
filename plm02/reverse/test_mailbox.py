import unittest
from model import Mailbox,Receiver,Offer
class Tests(unittest.TestCase):
    def setUp(self):
        self.m=Mailbox();self.l=self.m.grant('approved phone',1);self.j={};self.r=Receiver(self.j)
        self.data=('Pixsel Milo ✨ '*30).encode()
    def queue(self,game=7,event=123,data=None):
        self.assertTrue(self.m.submit(self.l,game,event,self.data if data is None else data))
        o=self.m.peek(self.l);self.assertTrue(self.r.start(o));return o
    def fill(self,o):
        self.assertTrue(self.r.start(o))
        for i in reversed(range(o.count)):
            d=self.m.read(self.l,o,i);self.assertTrue(self.r.receive(o,i,d));self.assertTrue(self.r.receive(o,i,d))
    def finish(self,o):
        self.fill(o);self.assertTrue(self.r.commit(o));self.assertTrue(self.m.receipt(self.l,o))
    def test_exact_reordered_duplicates(self):
        o=self.queue();self.finish(o);self.assertEqual(self.j,{(7,123):self.data});self.assertIsNone(self.m.peek(self.l))
        self.assertTrue(self.m.receipt(self.l,o));self.assertTrue(self.m.submit(self.l,7,123,self.data));self.assertIsNone(self.m.peek(self.l))
    def test_partial_restart(self):
        o=self.queue();self.assertTrue(self.r.receive(o,0,self.m.read(self.l,o,0)));self.assertFalse(self.r.commit(o))
        self.r=Receiver(self.j);self.finish(o);self.assertEqual(len(self.j),1)
    def test_receipt_loss_and_reconnect(self):
        o=self.queue();self.fill(o);self.assertTrue(self.r.commit(o))
        self.m.revoke();self.assertIsNone(self.m.peek(self.l));self.assertIsNone(self.m.grant('other phone',2));self.l=self.m.grant('approved phone',2)
        self.r=Receiver(self.j);self.finish(o);self.assertEqual(len(self.j),1)
    def test_invalid_lease_or_receipt(self):
        o=self.queue();self.assertIsNone(self.m.read(object(),o,0));self.assertFalse(self.m.receipt(object(),o));self.assertFalse(self.m.receipt(self.l,Offer(7,123,o.length,o.crc^1)))
    def test_queue_conflict(self):
        o=self.queue();self.assertFalse(self.m.submit(self.l,7,123,b'conflict'));self.assertFalse(self.m.submit(self.l,7,124,b'new'));self.assertEqual(self.m.peek(self.l),o)
    def test_invalid_input(self):
        for v in (b'',bytes(501),b'\xff',bytearray(b'abc')):self.assertFalse(self.m.submit(self.l,7,123,v))
        self.assertFalse(self.m.submit(self.l,0,1,b'x'));self.assertFalse(self.m.submit(self.l,1,0,b'x'))
    def test_corruption(self):
        o=self.queue()
        for i in range(o.count):
            d=self.m.read(self.l,o,i)
            if i==0:d=bytes([d[0]^1])+d[1:]
            self.assertTrue(self.r.receive(o,i,d))
        self.assertFalse(self.r.commit(o));self.assertEqual(self.j,{})
    def test_conflicting_chunk(self):
        o=self.queue();d=self.m.read(self.l,o,0);self.assertTrue(self.r.receive(o,0,d));self.assertFalse(self.r.receive(o,0,b'0'*len(d)));self.assertIsNone(self.r.offer)
    def test_full_journal(self):
        self.r=Receiver(self.j,1);self.finish(self.queue());o=self.queue(event=124,data=b'new');self.fill(o);self.assertFalse(self.r.commit(o));self.assertEqual(len(self.j),1);self.assertEqual(self.m.peek(self.l),o)
    def test_boundary_lengths(self):
        for event,size in enumerate((1,10,11,499,500),200):
            self.finish(self.queue(event=event,data=b'x'*size))
            self.assertEqual(len(self.j[(7,event)]),size)
    def test_stale_lease_after_new_grant(self):
        o=self.queue();old=self.l;self.l=self.m.grant('approved phone',2);self.assertIsNone(self.m.peek(old));self.assertFalse(self.m.receipt(old,o));self.finish(o)
    def test_old_event_conflict(self):
        self.finish(self.queue());self.finish(self.queue(event=124,data=b'new'))
        o=self.queue(data=b'changed');self.fill(o);self.assertFalse(self.r.commit(o));self.assertEqual(self.j[(7,123)],self.data)
if __name__=='__main__':unittest.main(verbosity=2)
