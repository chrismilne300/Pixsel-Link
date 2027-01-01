"""Synthetic-only lifecycle matrix against pinned PLM02/03 reference."""
from dataclasses import replace
from pathlib import Path
import random
import sys
import unittest
import zlib

repo = Path(sys.argv.pop(1)).resolve()
sys.path[:0] = [str(repo/'plm02/reverse'), str(repo/'plm03')]
from file_bridge import Manifest, make, assemble
from model import Mailbox, Receiver, Offer
from receipt_lifecycle import Attempt, Sender, Receipt, ReceiptSource, RAM_VERIFIED

COUNTS = dict(files=0, blocks=0, bytes=0, duplicate_stage=0, duplicate_final=0,
              delayed_stage=0, delayed_final=0, cancellations=0, premature=0)
SIZES = (1,2,3,10,281,282,283,564,565,1024,2048,4095,4096)
SEEDS = (17,29,53,97)

def fixture(size, seed):
    rng = random.Random(seed)
    data = bytes(rng.randrange(256) for _ in range(size))
    manifest, frames = make(data, (seed << 16) | size)
    first = 0xffffffff-manifest.count+1 if seed == 97 else 100
    return rng, data, Attempt(7,first,manifest), frames

def expected_offer(attempt, i, frame):
    return Offer(attempt.game,attempt.first_event+i,len(frame),zlib.crc32(frame))


class Tests(unittest.TestCase):
    def transport(self, attempt, frames, rng):
        """Use legacy Python staging/assembler, never hardware I/O."""
        box = Mailbox()
        lease = box.grant('synthetic',1)
        journal, published = {}, {}
        receiver = Receiver(journal)
        sender, source = Sender(attempt,frames), ReceiptSource(attempt)
        order = list(range(len(frames))); rng.shuffle(order)
        for ix in order:
            frame = frames[ix]
            self.assertTrue(box.submit(lease,attempt.game,attempt.first_event+ix,frame))
            o = box.peek(lease)
            self.assertEqual(o,expected_offer(attempt,ix,frame))
            self.assertTrue(receiver.start(o))
            self.assertFalse(receiver.commit(o))
            self.assertIsNone(source.retry(attempt))
            ids=list(range(o.count));rng.shuffle(ids)
            for i in ids:
                b=box.read(lease,o,i)
                self.assertTrue(receiver.receive(o,i,b))
                self.assertTrue(receiver.receive(o,i,b))
            self.assertTrue(receiver.commit(o))
            self.assertTrue(receiver.commit(o))
            self.assertTrue(box.receipt(lease,o))
            self.assertTrue(box.receipt(lease,o))
            COUNTS['blocks'] += 1
            if ix != order[-1]:
                self.assertTrue(sender.staged(o,attempt))
                self.assertTrue(sender.staged(o,attempt))
                COUNTS['duplicate_stage'] += 1
                self.assertFalse(assemble(journal,published,attempt.game,attempt.first_event,attempt.manifest))
                self.assertFalse(published)
                self.assertFalse(sender.confirmed)
        self.assertTrue(assemble(journal,published,attempt.game,attempt.first_event,attempt.manifest))
        actual=published[attempt.game,attempt.manifest.transfer]
        return sender,source,actual,o,len(journal)

    def test_matrix(self):
        for seed in SEEDS:
            for size in SIZES:
                with self.subTest(seed=seed,size=size):
                    rng,data,a,frames=fixture(size,seed)
                    sender,source,actual,last,staged=self.transport(a,frames,rng)
                    self.assertEqual(staged,a.manifest.count)
                    self.assertEqual(actual,data)
                    self.assertFalse(sender.all_staged)
                    self.assertFalse(sender.confirmed)
                    r=source.verified(actual)
                    self.assertIsNotNone(r)
                    self.assertFalse(sender.accept(r)) # last stage ACK delayed
                    COUNTS['premature'] += 1
                    self.assertTrue(sender.staged(last,a))
                    self.assertTrue(sender.staged(last,a))
                    COUNTS['duplicate_stage'] += 1
                    self.assertTrue(sender.all_staged)
                    self.assertFalse(sender.confirmed) # still no final receipt accepted
                    self.assertIs(source.retry(a),r) # original response lost
                    self.assertTrue(sender.accept(source.retry(a)))
                    for _ in range(3):
                        self.assertIs(source.verified(actual),r)
                        self.assertTrue(sender.accept(source.retry(a)))
                        COUNTS['duplicate_final'] += 1
                    self.assertEqual(source.finalizations,1)
                    self.assertTrue(sender.confirmed)

                    # Cancel local context; cannot revoke already emitted object,
                    # but cancelled sender and fresh attempts must reject it.
                    sender.cancel(); source.cancel(); COUNTS['cancellations'] += 1
                    self.assertFalse(sender.confirmed)
                    self.assertFalse(sender.accept(r))
                    self.assertFalse(sender.staged(last,a))
                    self.assertIsNone(source.retry(a))
                    self.assertIsNone(source.verified(actual))
                    b=Attempt(a.game,a.first_event,a.manifest)
                    fresh,fresh_source=Sender(b,frames),ReceiptSource(b)
                    for _ in range(2):
                        self.assertFalse(fresh.staged(last,a))
                        COUNTS['delayed_stage'] += 1
                        self.assertFalse(fresh.accept(r))
                        COUNTS['delayed_final'] += 1
                        self.assertIsNone(fresh_source.retry(a))
                    for i,frame in enumerate(frames):
                        self.assertTrue(fresh.staged(expected_offer(b,i,frame),b))
                    self.assertFalse(fresh.accept(r)) # even with all current block ACKs
                    COUNTS['delayed_final'] += 1
                    self.assertTrue(fresh.accept(fresh_source.verified(actual)))
                    self.assertEqual(fresh_source.finalizations,1)
                    self.assertTrue(fresh.confirmed)
                    COUNTS['files']+=1;COUNTS['bytes']+=size

    def test_cancel_early(self):
        for phase in range(4):
            _,data,a,frames=fixture(565,17)
            s,t=Sender(a,frames),ReceiptSource(a)
            r=None
            if phase >= 1:
                self.assertTrue(s.staged(expected_offer(a,0,frames[0]),a))
            if phase >= 2:
                for i,f in enumerate(frames):
                    self.assertTrue(s.staged(expected_offer(a,i,f),a))
                r=t.verified(data)
            if phase >= 3:
                self.assertTrue(s.accept(r))
            s.cancel();t.cancel();COUNTS['cancellations']+=1
            self.assertFalse(s.confirmed)
            self.assertFalse(s.all_staged)
            self.assertEqual(s.staged_count,0)
            self.assertFalse(s.staged(expected_offer(a,0,frames[0]),a))
            self.assertFalse(s.accept(r))
            self.assertIsNone(t.retry(a))
            self.assertIsNone(t.verified(data))

    def test_errors(self):
        _,data,a,frames=fixture(283,17)
        s,t=Sender(a,frames),ReceiptSource(a)
        self.assertFalse(s.staged(expected_offer(a,0,frames[0]),None))
        bad=replace(expected_offer(a,0,frames[0]),crc=0)
        self.assertFalse(s.staged(bad,a))
        self.assertFalse(s.staged(replace(bad,crc=[]),a))
        for i,frame in enumerate(frames):
            self.assertTrue(s.staged(expected_offer(a,i,frame),a))
        self.assertIsNone(t.verified(data[:-1]))
        self.assertIsNone(t.verified(bytes([data[0]^1])+data[1:]))
        self.assertIsNone(t.verified(bytearray(data)))
        self.assertEqual(t.finalizations,0)
        self.assertFalse(s.accept(None))
        self.assertFalse(s.accept(expected_offer(a,0,frames[0])))
        r=t.verified(data)
        for wrong in (replace(r, length=r.length+1),
                      replace(r,digest=b'\0'*32),
                      replace(r,status='STAGED'),
                      replace(r,attempt=Attempt(a.game,a.first_event,a.manifest))):
            self.assertFalse(s.accept(wrong))
        self.assertTrue(s.accept(r))
        self.assertTrue(s.confirmed)
        self.assertEqual(r.status,RAM_VERIFIED)
        self.assertEqual(t.finalizations,1)
        for args in ((0,a.first_event,a.manifest),(a.game,0,a.manifest),
                     (a.game,0xffffffff,a.manifest),
                     (a.game,a.first_event,Manifest(0,1,b'\0'*32))):
            with self.assertRaises(ValueError):
                Attempt(*args)
        for badframes in (frames[:-1],tuple(reversed(frames)),(b'bad',frames[1])):
            with self.assertRaises(ValueError):
                Sender(a,badframes)

if __name__=='__main__':
    suite=unittest.defaultTestLoader.loadTestsFromTestCase(Tests)
    result=unittest.TextTestRunner(verbosity=2).run(suite)
    if result.wasSuccessful():
        assert COUNTS['files']==52 and COUNTS['blocks']==220 and COUNTS['bytes']==53016
        print('PASS receipt lifecycle: '+', '.join(f'{k}={v}' for k,v in COUNTS.items()))
    sys.exit(not result.wasSuccessful())
