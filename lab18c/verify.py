#!/usr/bin/env python3
"""Read-only, identifier-minimizing Lab18C evidence decoder (Python 3)."""
import argparse
from collections import Counter, deque
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
from struct import unpack_from

EPOCH = 0x00dcddb30f2f8000

def le(data):
    return int.from_bytes(data, "little")

def matches(cod, mask=0x001f00, expected=0x000500):
    return cod & mask == expected & mask

def phone(data, target):
    if data[:16] != b"btsnoop\0\0\0\0\x01\0\0\x03\xea":
        raise ValueError("expected btsnoop v1 H4")
    pos, counts, times = 16, Counter(), []
    pending_class = deque()
    current_class = None
    while pos < len(data):
        original, size, flags, drops, stamp = unpack_from(">IIIIQ", data, pos)
        p = data[pos+24:pos+24+size]
        if not 0 < size <= original or len(p) != size:
            raise ValueError(f"bad record at {pos}")
        typ = p[0]
        # This filtered capture contains only commands and events.
        if typ == 1 and len(p) >= 4:
            expected = 4 + p[3]
        elif typ == 4 and len(p) >= 3:
            expected = 3 + p[2]
        else:
            raise ValueError(f"unsupported packet type/short header at {pos}")
        if expected != size:
            raise ValueError(f"H4 size mismatch at {pos}")
        t = datetime.fromtimestamp((stamp-EPOCH)/1e6, timezone.utc).isoformat()
        counts[typ] += 1
        times.append(t)
        if typ == 1:
            op, q = le(p[1:3]), p[4:]
            if op == 0x0c03:
                current_class = None
            if op == 0x0c24 and len(q) == 3:
                pending_class.append(le(q))
                print(pos, t, f"Write CoD 0x{le(q):06x}")
            if op == 0x0405 and len(q) == 13 and q[:6] == target:
                print(pos, t, "target Classic Create", f"last confirmed CoD={current_class:#08x}; matches={matches(current_class)}" if current_class is not None else "CoD unknown")
        else:
            e, q = p[1], p[3:]
            if e == 0x0e and len(q) >= 4:
                op = le(q[1:3])
                if op == 0x0c24 and pending_class:
                    cod = pending_class.popleft()
                    if q[3] == 0:
                        current_class = cod
                    print(pos, t, f"Write CoD completion status=0x{q[3]:02x}")
                if op == 0x0c23 and len(q) == 7 and q[3] == 0:
                    current_class = le(q[4:7])
                    print(pos, t, f"Read CoD 0x{current_class:06x}")
            if e == 0x0f and len(q) == 4 and le(q[2:4]) == 0x0405:
                print(pos, t, f"Classic Create command status=0x{q[0]:02x} (opcode only)")
            if e == 3 and len(q) == 11 and q[3:9] == target:
                print(pos, t, f"target Classic Connection Complete status=0x{q[0]:02x}")
        pos += 24+size
    print("records", sum(counts.values()), "types", dict(counts), "bytes", pos, "first", times[0], "last", times[-1])

def monitor_record(data, i):
    if i+11 > len(data):
        return
    length, opcode, flags, hdr, ts_type, stamp = unpack_from("<HHBBBI", data, i)
    end = i+length+2
    if length < 9 or end > len(data) or opcode not in (2,3,4,5,12) or (flags,hdr,ts_type) != (0,5,8):
        return
    q = data[i+11:end]
    if opcode == 2 and (len(q)<3 or len(q)!=3+q[2]):
        return
    if opcode == 3 and (len(q)<2 or len(q)!=2+q[1]):
        return
    if opcode in (4,5) and (len(q)<4 or len(q)!=4+le(q[2:4])):
        return
    return end, opcode, stamp, q

def monitor(data, target):
    i, count = 0, 0
    while (r := monitor_record(data,i)):
        i=r[0]
        count+=1
    print("contiguous", count, "end", i)
    counts=Counter()
    for pos in range(len(data)-10):
        r=monitor_record(data,pos)
        if not r:
            continue
        end, op, stamp, q=r
        counts[op]+=1
        where="prefix" if pos<i else "candidate"
        if op==2 and q[:2]==b"\x05\x0c":
            print(pos,where,"Set Event Filter",q[3:].hex())
        elif op==3 and q[:1]==b"\x0e" and q[3:5]==b"\x05\x0c":
            print(pos,where,"filter completion",q[5])
        elif op==3 and q[:1]==b"\x0e" and q[3:6]==b"\x09\x10\x00" and q[6:]==target:
            print(pos,where,"Read BD_ADDR matches selected")
        elif op==3 and q[0] in (2,3,4,6,0x22,0x2f):
            print(pos,where,"Classic event",hex(q[0]))
        elif op==12 and b"VID: 0x057E PID: 0x2009" in q:
            print(pos,where,"Nintendo VID/PID 057e/2009")
        elif op==12 and b"type: 4 subtype: 0" in q:
            print(pos,where,"type 4 subtype 0")
        elif op==5 and len(q)>=10 and q[8:10]==b"\xa1\x30":
            counts["HID a1 30"]+=1
    print("candidate counts",dict(counts))

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target",help="selected BlueRetro address")
    parser.add_argument("phone",type=Path)
    parser.add_argument("monitors",nargs="+",type=Path)
    args=parser.parse_args()
    target=bytes.fromhex(args.target.replace(":",""))[::-1]
    if len(target)!=6: parser.error("expected six-byte address")
    for n,p in enumerate([args.phone,*args.monitors]):
        data=p.read_bytes()
        print(p.name,len(data),sha256(data).hexdigest())
        (phone if n==0 else monitor)(data,target)
