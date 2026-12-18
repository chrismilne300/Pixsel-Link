#!/usr/bin/env python3
"""Local H4 btsnoop status-only summary. No packet bytes or unrelated identifiers emitted."""
import argparse, collections, datetime, struct
EPOCH=0x00dcddb30f2f8000
STATUS={0:"success",4:"page timeout",5:"authentication failure",6:"PIN or key missing",8:"connection timeout",0x0c:"command disallowed",0x0d:"connection rejected: limited resources",0x0e:"connection rejected: security",0x0f:"connection rejected: unacceptable address",0x13:"remote user terminated",0x16:"local host terminated",0x18:"pairing not allowed",0x22:"LMP response timeout",0x3e:"connection failed to be established"}
def status(n): return f"0x{n:02x} ({STATUS.get(n,'other HCI status')})"
def u16(p): return int.from_bytes(p[:2],"little")
def summarize(f, address):
    hdr=f.read(16)
    if len(hdr)!=16 or hdr[:8]!=b'btsnoop\0' or struct.unpack('>II',hdr[8:])!=(1,1002):
        raise ValueError("Expected btsnoop v1 H4 (link type 1002); no other formats guessed.")
    target=bytes.fromhex(address.replace(':',''))[::-1]
    if len(target)!=6: raise ValueError("Expected six-byte selected host address")
    handles={}; pending=collections.defaultdict(collections.deque); rows=[]; packets=0; truncated=0
    def emit(t,m): rows.append(f"{t} {m}")
    while True:
        h=f.read(24)
        if not h: break
        if len(h)!=24: truncated+=1;break
        original,n,flags,drops,stamp=struct.unpack('>IIIIQ',h)
        if n>original or n>16*1024*1024: raise ValueError("Invalid record length")
        p=f.read(n)
        if len(p)!=n: truncated+=1;break
        packets+=1
        try: t=datetime.datetime.fromtimestamp((stamp-EPOCH)/1e6,datetime.timezone.utc).isoformat(timespec='milliseconds')
        except (ValueError,OverflowError,OSError): t="timestamp-unavailable"
        if not p: continue
        if p[0]==1 and len(p)>=4 and len(p)>=4+p[3]:
            op=u16(p[1:3]); q=p[4:4+p[3]]; match=False; label=None
            if op in (0x0405,0x0409,0x040a) and len(q)>=6:
                match=q[:6]==target; label={0x0405:"Classic Create Connection",0x0409:"Accept Connection Request",0x040a:"Reject Connection Request"}[op]
            elif op in (0x0411,0x0413,0x0406) and len(q)>=2:
                match=(u16(q)&0xfff) in handles; label={0x0411:"Authentication Requested",0x0413:"Set Connection Encryption",0x0406:"Disconnect"}[op]
            elif op==0x200d and len(q)>=12:
                match=q[6:12]==target;label="LE Create Connection"
            elif op==0x2043 and len(q)>=9:
                match=q[3:9]==target;label="LE Extended Create Connection"
            if label:
                pending[op].append(match)
                if match: emit(t,"command "+label)
        elif p[0]==4 and len(p)>=3 and len(p)>=3+p[2]:
            e=p[1]; q=p[3:3+p[2]]
            if e==0x0f and len(q)>=4:
                op=u16(q[2:4]); queue=pending[op]
                if queue and queue.popleft(): emit(t,f"command status opcode=0x{op:04x} "+status(q[0]))
            elif e==0x0e and len(q)>=4:
                op=u16(q[1:3]);queue=pending[op]
                if queue and queue.popleft(): emit(t,f"command complete opcode=0x{op:04x} "+status(q[3]))
            elif e==0x04 and len(q)>=10 and q[:6]==target:
                emit(t,"Classic Connection Request (target)")
            elif e==0x03 and len(q)>=11:
                handle=u16(q[1:3])&0xfff
                if q[0]==0: handles.pop(handle,None)
                if q[3:9]==target:
                    emit(t,"Classic Connection Complete "+status(q[0]))
                    if q[0]==0: handles[handle]="Classic"
            elif e==0x3e and len(q)>=12 and q[0] in (1,0x0a):
                handle=u16(q[2:4])&0xfff
                if q[1]==0: handles.pop(handle,None)
                if q[6:12]==target:
                    emit(t,"LE Connection Complete "+status(q[1]))
                    if q[1]==0: handles[handle]="LE"
            elif e in (5,6,8,0x30) and len(q)>=3:
                handle=u16(q[1:3])&0xfff
                if handle in handles:
                    label={5:"Disconnection Complete",6:"Authentication Complete",8:"Encryption Change",0x30:"Encryption Key Refresh Complete"}[e]
                    extra="; reason="+status(q[3]) if e==5 and len(q)>=4 else ""
                    emit(t,handles[handle]+" "+label+" "+status(q[0])+extra)
                    if e==5 and q[0]==0: handles.pop(handle,None)
    return rows,packets,truncated
def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument("capture");ap.add_argument("address");args=ap.parse_args()
    with open(args.capture,'rb') as f: rows,n,truncated=summarize(f,args.address)
    print("Lab18B target-only HCI status summary; identifiers and payloads omitted")
    print(f"records={n}; incomplete tail={truncated}; matched events={len(rows)}")
    for row in rows: print(row)
    print("Absence of matching events is not proof of radio silence: capture coverage, filtering, address resolution and missing handles can limit attribution.")
if __name__=="__main__":main()
