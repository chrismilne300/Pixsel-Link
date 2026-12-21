"""Verify required upstream preimages, then check (not apply) the patch."""
from pathlib import Path
import subprocess,sys
if len(sys.argv)!=2: raise SystemExit("Usage: python3 verify_apply.py /path/to/BlueRetro")
repo=Path(sys.argv[1]).resolve()
expected={
    "main/bluetooth/host.c":"89b69922b0f0b884515c6c9c1a625b5c83b72d19",
    "main/Kconfig.projbuild":"bb8d58108a6cc9ad9897f42a50e39de9770f43ce",
    "main/CMakeLists.txt":"9133784b5fc2dab43735e351d3a2c330c79ca102",
}
for p,sha in expected.items():
    actual=subprocess.check_output(["git","hash-object",str(repo/p)],text=True).strip()
    if actual!=sha: raise SystemExit(f"STOP: wrong preimage {p}: {actual}")
    print(p,actual)
patch=Path(__file__).with_name("0001-pixsel-passive-observer.patch")
subprocess.run(["git","-C",str(repo),"apply","--check",str(patch)],check=True)
print("Preimages and patch applicability PASS; no changes applied.")
