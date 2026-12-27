"""Verify post-Lab18J preimages, ensure incremental patch is applicable, no writes."""
from pathlib import Path
import subprocess,sys
if len(sys.argv)!=2: raise SystemExit("Usage: verify_apply.py /path/to/BlueRetro (Lab18J patch already applied)")
repo=Path(sys.argv[1]).resolve()
expected={
    "main/bluetooth/host.c":"43fd6a3a1d5af192898bb517272a306bd012baef",
    "main/bluetooth/pixsel_observer.c":"78bc9fa6783a44a38314505b035dae5f4c019c03",
    "main/bluetooth/pixsel_observer.h":"8c453d178c610eee0bb5ab65f37eb14494ef1a3d",
}
for p,sha in expected.items():
    actual=subprocess.check_output(["git","hash-object",str(repo/p)],text=True).strip()
    if actual!=sha: raise SystemExit(f"STOP: wrong preimage {p}: {actual}")
    print(p, actual)
subprocess.run(["git","-C",str(repo),"apply","--check",str(Path(__file__).with_name("0002-observer-diagnostic-markers.patch").resolve())],check=True)
print("Lab18BR1 incremental preimages and patch check PASS.")
