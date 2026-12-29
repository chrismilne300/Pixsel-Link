#!/usr/bin/env python3
"""Stock baseline manifest and default-disabled patch source equivalence.

Does not imply flashed binary identity, electrical safety, or functional equivalence.
Checks only source inputs; full build symbol/image comparisons must be separate.
"""
from pathlib import Path
import argparse
import hashlib
import json
import re
import subprocess
import tempfile
import shutil
import sys

MANIFEST = Path(__file__).with_name("manifest.json")
M = json.loads(MANIFEST.read_text())
GUARD = "PIXSEL_LINK_EXPERIMENT"
# These integration files only; additions outside require audit revision.
PATCHABLE = {"main/CMakeLists.txt", "main/bluetooth/host.c",
             "main/bluetooth/att_cfg.c", "main/bluetooth/hci.c"}

def blob(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()

def verify_baseline(root):
    for path, expected in M["blobs"].items():
        actual = blob((root / path).read_bytes())
        assert actual == expected, f"upstream blob changed: {path}: {actual}"
    print(f"PASS {len(M['blobs'])} pinned upstream source blobs")

def no_feature_c(text):
    result = []
    depth = 0
    for line in text.splitlines():
        normalized = line.strip()
        if not depth:
            if re.fullmatch(r"#\s*ifdef\s+" + GUARD, normalized) or re.fullmatch(
                    r"#\s*if\s+defined\s*\(\s*" + GUARD + r"\s*\)", normalized):
                depth = 1
                continue
            result.append(line)
        else:
            if re.match(r"#\s*if(?:def|ndef)?\b", normalized):
                depth += 1
            elif re.match(r"#\s*endif\b", normalized):
                depth -= 1
            elif depth == 1 and re.match(r"#\s*(?:else|elif)\b", normalized):
                raise AssertionError("top-level experiment guard must have no else/elif")
    assert not depth, "unbalanced experiment guard"
    return result

def no_feature_cmake(text):
    result = []
    depth = 0
    saw_option = False
    for line in text.splitlines():
        n = line.strip()
        if not depth:
            if re.fullmatch(r"option\s*\(\s*" + GUARD + r'\s+"[^"]*"\s+OFF\s*\)', n, re.I):
                assert not saw_option, "duplicate experiment option"
                saw_option = True
                continue
            if re.fullmatch(r"if\s*\(\s*" + GUARD + r"\s*\)", n, re.I):
                depth = 1
                continue
            result.append(line)
        else:
            if re.match(r"if\s*\(", n, re.I):
                depth += 1
            elif re.match(r"endif\s*\(", n, re.I):
                depth -= 1
            elif depth == 1 and re.match(r"(?:else|elseif)\s*\(", n, re.I):
                raise AssertionError("experiment CMake guard must have no else/elseif")
    assert not depth, "unbalanced experiment CMake guard"
    return result

def normalize(lines):
    # Blank lines have no meaning here; no code-token or comment normalization.
    return [x for x in lines if x.strip()]

def verify_patch(root, patch):
    # Inspect exact patch via git's parser, then apply only against a private
    # temporary copy of manifest inputs; never change the upstream checkout.
    proc = subprocess.run(["git", "apply", "--numstat", str(patch.resolve())],
                          capture_output=True, text=True, check=True)
    stats = []
    for line in proc.stdout.splitlines():
        a, d, path = line.split("\t")
        assert path in PATCHABLE, f"unexpected patch path: {path}"
        assert d == "0", f"existing stock lines deleted at {path}: {d}"
        assert a.isdecimal() and int(a) > 0
        stats.append((path, int(a)))
    assert stats, "empty patch"
    with tempfile.TemporaryDirectory() as tmp:
        temp = Path(tmp)
        for path in M["blobs"]:
            target = temp / path
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(root / path, target)
        subprocess.run(["git", "apply", "--check", str(patch.resolve())], cwd=temp, check=True)
        subprocess.run(["git", "apply", str(patch.resolve())], cwd=temp, check=True)
        for path in M["blobs"]:
            stock = (root / path).read_bytes()
            candidate = (temp / path).read_bytes()
            if path not in dict(stats):
                assert stock == candidate, f"unexpected change: {path}"
                continue
            reduced = no_feature_cmake(candidate.decode()) if path.endswith("CMakeLists.txt") else no_feature_c(candidate.decode())
            assert normalize(stock.decode().splitlines()) == normalize(reduced), f"disabled source differs: {path}"
            print(f"PASS default-disabled source retains all stock nonblank lines: {path}")
    print(f"PASS {len(stats)} additive guarded patch files; {sum(n for _,n in stats)} added lines")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("upstream", type=Path)
    parser.add_argument("--patch", type=Path)
    args = parser.parse_args()
    verify_baseline(args.upstream)
    if args.patch:
        verify_patch(args.upstream, args.patch)
    else:
        print("NOTE no candidate patch supplied; blob manifest only")

if __name__ == "__main__":
    main()
