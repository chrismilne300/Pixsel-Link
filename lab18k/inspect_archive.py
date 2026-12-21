"""Offline metadata/integrity check. Does not install or authorize any firmware."""
import argparse, hashlib, json, struct, zipfile
from pathlib import Path
def sha(b): return hashlib.sha256(b).hexdigest()
def inspect(b):
    if len(b)<256 or b[0]!=0xe9: raise ValueError("invalid ESP image")
    segments=b[1]
    if not 1<=segments<=16: raise ValueError("segment count")
    pos=24; xor=0xef
    for i in range(segments):
        if pos+8>len(b): raise ValueError("truncated segment header")
        _,length=struct.unpack_from("<II",b,pos); pos+=8
        if pos+length>len(b): raise ValueError("truncated segment")
        for x in b[pos:pos+length]: xor^=x
        pos+=length
    checksum_offset=pos|15
    if checksum_offset>=len(b) or b[checksum_offset]!=xor: raise ValueError("image checksum")
    end=checksum_offset+1
    hashed=b[23]==1
    if hashed and (end+32!=len(b) or hashlib.sha256(b[:end]).digest()!=b[end:end+32]): raise ValueError("appended hash or image length")
    if not hashed and end!=len(b): raise ValueError("unexpected image tail")
    if struct.unpack_from("<I",b,32)[0]!=0xabcd5432: raise ValueError("app descriptor magic")
    def string(off,n): return b[off:off+n].split(b"\0")[0].decode("ascii")
    return {"bytes":len(b),"sha256":sha(b),"segments":segments,"image_checksum":"pass","appended_hash":"pass" if hashed else "absent","version":string(48,32),"project":string(80,32),"idf":string(144,32)}
def main():
    ap=argparse.ArgumentParser();ap.add_argument("archive",type=Path);args=ap.parse_args()
    with zipfile.ZipFile(args.archive) as z:
        if z.testzip() is not None: raise ValueError("ZIP CRC failure")
        info={n:inspect(z.read(n)) for n in ("BlueRetro_hw1_genesis.bin","BlueRetro_hw1_universal.bin")}
    print(json.dumps({"archive_sha256":sha(args.archive.read_bytes()),"archive_crc":"pass","images":info,"disposition":"older reference only; not an exact backup or flash authorization"},indent=2))
if __name__=="__main__":main()
