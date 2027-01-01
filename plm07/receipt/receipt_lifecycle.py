"""Offline application-level receipt reference. No wire encoding, I/O or auth.

Lifecycle identity is a process-local object, not a serial number or a secret.
A receipt records verified RAM at finalization, not storage or later availability.
All calls are serialized by the trusted local test/orchestration owner.
"""
from dataclasses import dataclass
import hashlib
import zlib
from file_bridge import Manifest, MAX_EVENT, parse
from model import Offer

RAM_VERIFIED = 'RAM_VERIFIED'


@dataclass(frozen=True, eq=False)
class Attempt:
    """Exact local object identity distinguishes retries from a NEW attempt."""
    game: int
    first_event: int
    manifest: Manifest

    def __post_init__(self):
        if (type(self.game) is not int or not 1 <= self.game <= 65535
                or type(self.manifest) is not Manifest or not self.manifest.valid()
                or type(self.first_event) is not int
                or not 1 <= self.first_event <= MAX_EVENT - self.manifest.count + 1):
            raise ValueError('invalid local attempt')


@dataclass(frozen=True)
class Receipt:
    attempt: Attempt
    length: int
    digest: bytes
    status: str


class Sender:
    """Block-stage acknowledgments do NOT confirm whole-file delivery."""
    def __init__(self, attempt: Attempt, frames):
        if type(attempt) is not Attempt:
            raise ValueError('local attempt required')
        chunks, offers = [], []
        frames = tuple(frames)
        if len(frames) != attempt.manifest.count:
            raise ValueError('complete frame set required')
        for i, frame in enumerate(frames):
            parsed = parse(frame)
            if parsed is None or parsed[:2] != (attempt.manifest, i):
                raise ValueError('frame does not match attempt')
            chunks.append(parsed[2])
            offers.append(Offer(attempt.game, attempt.first_event+i,
                                len(frame), zlib.crc32(frame)))
        body = b''.join(chunks)
        manifest = attempt.manifest
        if len(body) != manifest.length or hashlib.sha256(body).digest() != manifest.digest:
            raise ValueError('frame digest mismatch')
        self.attempt = attempt
        self._expected = frozenset(offers)
        self._staged = set()
        self._confirmed = False
        self._cancelled = False

    @property
    def confirmed(self):
        return self._confirmed and not self._cancelled

    @property
    def staged_count(self):
        return len(self._staged)

    @property
    def all_staged(self):
        return not self._cancelled and self._staged == self._expected

    def staged(self, offer, attempt):
        if (self._cancelled or attempt is not self.attempt
                or type(offer) is not Offer
                or any(type(v) is not int for v in
                       (offer.game, offer.event, offer.length, offer.crc))
                or offer not in self._expected):
            return False
        self._staged.add(offer)
        return True

    def accept(self, receipt):
        m = self.attempt.manifest
        if (not self.all_staged or type(receipt) is not Receipt
                or receipt.attempt is not self.attempt
                or type(receipt.length) is not int or receipt.length != m.length
                or type(receipt.digest) is not bytes or receipt.digest != m.digest
                or type(receipt.status) is not str or receipt.status != RAM_VERIFIED):
            return False
        self._confirmed = True
        return True

    def cancel(self):
        self._cancelled = True
        self._confirmed = False
        self._staged.clear()


class ReceiptSource:
    """Caches one metadata-only receipt after verified whole-file local readout.

    Caller owns receiver RAM, finalization and cancel/erase. A source cancellation
    invalidates future local retries, not messages already handed to a caller.
    """
    def __init__(self, attempt: Attempt):
        if type(attempt) is not Attempt:
            raise ValueError('local attempt required')
        self.attempt = attempt
        self._receipt = None
        self._cancelled = False
        self._finalizations = 0

    @property
    def finalizations(self):
        return self._finalizations

    def verified(self, data):
        """Consume only trusted local receiver's finalized readout; never staging."""
        m = self.attempt.manifest
        if (self._cancelled or type(data) is not bytes or len(data) != m.length
                or hashlib.sha256(data).digest() != m.digest):
            return None
        if self._receipt is None:
            self._receipt = Receipt(self.attempt, m.length, m.digest, RAM_VERIFIED)
            self._finalizations += 1
        return self._receipt

    def retry(self, attempt):
        if self._cancelled or attempt is not self.attempt:
            return None
        return self._receipt

    def cancel(self):
        self._cancelled = True
        self._receipt = None
