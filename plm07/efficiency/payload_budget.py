#!/usr/bin/env python3
"""Offline PLF1 payload-budget measurement; no hardware, transport, or firmware operations.

Only uses existing PLM03 make()/assemble(). A hypothetical compression budget adds
a configurable, 48-byte-by-default size-only metadata placeholder (zero bytes),
NOT a new file/transfer format.
Nothing in this script is installed on a phone, adapter, or console.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import random
import sys
import zlib
from pathlib import Path

SIZES = (1, 32, 64, 128, 256, 281, 282, 283, 512, 1024, 2048, 4096)
KINDS = ('zero', 'tiles', 'text', 'sparse', 'random')
METADATA_ALLOWANCE = 48  # sensitivity-study assumption, not a format or implementation
BAUD = 1200              # prior PLM03 simulated parameter only, not a recommendation
BITS_PER_BYTE = 10       # modeled 8N1 payload lower bound, no request/response overhead


def payload(kind: str, n: int) -> bytes:
    if kind == 'zero':
        return bytes(n)
    if kind == 'tiles':
        pattern = bytes.fromhex('0000111122223333444455556666777788889999aaaabbbbccccddddeeeeffff')
        return (pattern * (n // len(pattern) + 1))[:n]
    if kind == 'text':
        pattern = b'PIXSEL synthetic game notes. Object one; object two; stage complete.\n'
        return (pattern * (n // len(pattern) + 1))[:n]
    rng = random.Random(0x745100 + n)
    if kind == 'sparse':
        return bytes(rng.randrange(256) if i % 16 == 0 else 0 for i in range(n))
    if kind == 'random':
        return bytes(rng.randrange(256) for _ in range(n))
    raise ValueError(kind)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('bridge', type=Path, help='directory containing unchanged PLM03 file_bridge.py')
    ap.add_argument('--csv', type=Path, help='optional output table; offline measurement only')
    ap.add_argument('--metadata-allowance', type=int, default=METADATA_ALLOWANCE, choices=range(129),
                    metavar='0..128', help='size-only sensitivity assumption (default 48)')
    args = ap.parse_args()
    allowance = args.metadata_allowance
    sys.path.insert(0, str(args.bridge.resolve()))
    from file_bridge import make, assemble, BLOCK, LIMIT
    assert BLOCK == 282 and LIMIT == 4096

    def measure(data: bytes) -> tuple[int, int, int]:
        m, frames = make(data, 1)
        journal = {(7, 100+i): fr for i, fr in enumerate(frames)}
        out = {}
        assert assemble(journal, out, 7, 100, m)
        assert out[(7, 1)] == data and m.digest == hashlib.sha256(data).digest()
        return len(frames), sum(map(len, frames)), sum((len(fr)+9)//10 for fr in frames)

    rows = []
    for n in SIZES:
        for kind in KINDS:
            data = payload(kind, n)
            blocks, raw_bytes, fragments = measure(data)
            packed = zlib.compress(data, level=6)
            assert zlib.decompress(packed) == data
            trial_size = allowance + len(packed)
            trial = None if trial_size > LIMIT else measure(bytes(allowance) + packed)
            trial_bytes = None if trial is None else trial[1]
            # Compare byte counts only; do not implement an encoding/selection policy.
            lower_bound = raw_bytes * BITS_PER_BYTE / BAUD
            trial_bound = None if trial_bytes is None else trial_bytes * BITS_PER_BYTE / BAUD
            rows.append(dict(kind=kind, original_bytes=n, raw_plf1_blocks=blocks,
                             raw_plf1_bytes=raw_bytes, raw_fragments=fragments,
                             raw_payload_seconds=round(lower_bound, 3),
                             zlib_bytes=len(packed), hypothetical_app_bytes=trial_size,
                             hypothetical_plf1_blocks=None if trial is None else trial[0],
                             hypothetical_plf1_bytes=trial_bytes,
                             hypothetical_fragments=None if trial is None else trial[2],
                             hypothetical_payload_seconds=None if trial_bound is None else round(trial_bound,3),
                             savings_percent=None if trial is None else round(100*(raw_bytes-trial_bytes)/raw_bytes,2)))

    assert len(rows) == len(SIZES)*len(KINDS)
    assert all(r['raw_plf1_bytes'] == 6889 for r in rows if r['original_bytes'] == LIMIT)
    print('PLF1 unchanged; payload-only lower-bound model, no carrier/ACK/processing time.')
    print(f'{len(rows)} deterministic synthetic cases; zlib runtime {zlib.ZLIB_RUNTIME_VERSION}; metadata allowance {allowance} bytes (size-only placeholder).')
    print('n=4096; kind       raw bytes  hypothetical bytes  raw s  hypothetical s  savings')
    for r in rows:
        if r['original_bytes'] != LIMIT:
            continue
        print(f"{r['kind']:8} {r['raw_plf1_bytes']:10d} {str(r['hypothetical_plf1_bytes']):>19} {r['raw_payload_seconds']:6.2f} {str(r['hypothetical_payload_seconds']):>15} {str(r['savings_percent']):>8}")
    fits = [r for r in rows if r['hypothetical_plf1_bytes'] is not None]
    wins = [r for r in fits if r['hypothetical_plf1_bytes'] < r['raw_plf1_bytes']]
    print(f'Hypothetical smaller: {len(wins)}/{len(rows)}; over budget: {len(rows)-len(fits)}/{len(rows)}; ties/expansion: {len(fits)-len(wins)}/{len(rows)}.')
    if args.csv:
        with args.csv.open('w', newline='') as f:
            w = csv.DictWriter(f, fieldnames=list(rows[0]))
            w.writeheader()
            w.writerows(rows)


if __name__ == '__main__':
    main()
