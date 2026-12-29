"""Host-only binary bridge using unchanged PLM02 text mailbox; no BLE or flash."""
import base64
import hashlib
import re
from dataclasses import dataclass

LIMIT = 4096
BLOCK = 282
MAX_EVENT = 0xffffffff
PATTERN = re.compile(rb'PLF1\|([0-9a-f]{16})\|([0-9a-f]{4})\|([0-9a-f]{2})\|([0-9a-f]{64})\|([A-Za-z0-9+/=]+)')

@dataclass(frozen=True)
class Manifest:
    transfer: int
    length: int
    digest: bytes
    @property
    def count(self):
        return (self.length + BLOCK - 1) // BLOCK
    def valid(self):
        return (type(self.transfer) is int and 0 < self.transfer < 2**64
                and type(self.length) is int and 1 <= self.length <= LIMIT
                and isinstance(self.digest, bytes) and len(self.digest) == 32)

def make(data, transfer):
    if not isinstance(data, bytes) or not 1 <= len(data) <= LIMIT:
        raise ValueError('bounded binary data required')
    m = Manifest(transfer, len(data), hashlib.sha256(data).digest())
    if not m.valid():
        raise ValueError('invalid transfer ID')
    chunks = []
    for i in range(m.count):
        prefix = f'PLF1|{transfer:016x}|{m.length:04x}|{i:02x}|{m.digest.hex()}|'.encode('ascii')
        frame = prefix + base64.b64encode(data[i*BLOCK:(i+1)*BLOCK])
        assert len(frame) <= 500
        chunks.append(frame)
    return m, tuple(chunks)

def parse(frame):
    if not isinstance(frame, bytes) or len(frame) > 500:
        return None
    match = PATTERN.fullmatch(frame)
    if not match:
        return None
    transfer, length, idx, digest, encoded = match.groups()
    m = Manifest(int(transfer,16), int(length,16), bytes.fromhex(digest.decode()))
    i = int(idx,16)
    if not m.valid() or not 0 <= i < m.count:
        return None
    try:
        data = base64.b64decode(encoded, validate=True)
    except ValueError:
        return None
    if base64.b64encode(data) != encoded or len(data) != min(BLOCK,m.length-i*BLOCK):
        return None
    return m,i,data

def assemble(journal, published, game, first_event, manifest):
    """Trusted local caller binds manifest/event range; one simulated dictionary commit.
    This is not physical SRAM, durable persistence or authentication."""
    if (not isinstance(manifest, Manifest) or not manifest.valid()
        or type(game) is not int or not 0 < game <= 65535
        or type(first_event) is not int or not 0 < first_event <= MAX_EVENT-manifest.count+1):
        return False
    chunks = []
    for i in range(manifest.count):
        parsed = parse(journal.get((game, first_event+i)))
        if parsed is None or parsed[:2] != (manifest,i):
            return False
        chunks.append(parsed[2])
    data = b''.join(chunks)
    if len(data) != manifest.length or hashlib.sha256(data).digest() != manifest.digest:
        return False
    key = (game,manifest.transfer)
    if key in published:
        return published[key] == data
    if len(published) >= 1:
        return False
    published[key] = data
    return True
