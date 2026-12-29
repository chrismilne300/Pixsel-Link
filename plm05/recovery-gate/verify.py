#!/usr/bin/env python3
"""Offline, conservative review gate. No hardware I/O, no firmware writer."""
import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path

FLASH_BYTES = 4 * 1024 * 1024
TABLE_OFFSET = 0x8000
EXPECTED = [
    ("nvs", 1, 2, 0x9000, 0x4000, 0),
    ("otadata", 1, 0, 0xd000, 0x2000, 0),
    ("phy_init", 1, 1, 0xf000, 0x1000, 0),
    ("factory", 0, 0, 0x10000, 0x100000, 0),
    ("ota_0", 0, 0x10, 0x110000, 0x100000, 0),
    ("ota_1", 0, 0x11, 0x210000, 0x100000, 0),
    ("storage", 1, 0x82, 0x310000, 0xf0000, 0),
]
# Self-attestations require separately verified evidence; not inferred by this program.
GATES = {
    "exact_board_identity": "PCB revision and documented connection matched",
    "documented_recovery_interface": "Vendor/board-specific recovery interface documented",
    "electrical_qualification": "Voltage, power/isolation and wiring verified",
    "read_only_consent": "Owner separately approved non-writing readback",
    "independent_capture": "Two independent read sessions from same physical adapter",
    "stock_baseline": "Controller, settings and config behavior recorded",
    "privacy_storage": "Recovery files stored privately and access protected",
    "active_app_identity_verified": "Installed app and boot-selection state identified offline",
    "recovery_plan_reviewed": "Board-matched recovery/restoration plan independently reviewed",
    "candidate_target_verified": "Candidate target build and stock regression evidence reviewed",
}
ALLOWED_KEYS = frozenset(GATES) | {
    "flash_bytes_reported", "secure_boot", "flash_encryption"
}


def unique_pairs(pairs):
    result = {}
    for k, v in pairs:
        if k in result:
            raise ValueError("duplicate manifest key")
        result[k] = v
    return result


def table_matches(data):
    table = data[TABLE_OFFSET:TABLE_OFFSET + 0x1000]
    entries = []
    for pos in range(0, 0xc00, 32):
        row = table[pos:pos+32]
        if row[:2] == b"\xeb\xeb":
            # ESP-IDF MD5 marker, checksum of binary records before marker.
            if row[2:16] != b"\xff" * 14:
                return False
            return (entries == EXPECTED
                    and row[16:] == hashlib.md5(table[:pos]).digest()
                    and table[pos+32:] == b"\xff" * (len(table)-pos-32))
        if row[:2] != b"\xaa\x50":
            return False
        _, typ, subtype, offset, size, label, flags = struct.unpack("<HBBII16sI", row)
        try:
            name = label.rstrip(b"\0").decode("ascii")
        except UnicodeDecodeError:
            return False
        entries.append((name, typ, subtype, offset, size, flags))
    return False


def read_backup(path):
    if path.stat().st_size != FLASH_BYTES or not path.is_file():
        raise ValueError("file size/type mismatch")
    with path.open("rb") as handle:
        data = handle.read(FLASH_BYTES+1)
    if len(data) != FLASH_BYTES:
        raise ValueError("file changed during read")
    return data


def review(evidence, read_a=None, read_b=None):
    blockers = []
    if not isinstance(evidence, dict):
        evidence = {}
        blockers.append("Invalid evidence manifest.")
    if set(evidence) - ALLOWED_KEYS:
        blockers.append("Unknown evidence keys (avoid private identifiers).")
    for key, description in GATES.items():
        if evidence.get(key) is not True:
            blockers.append(f"Missing attested evidence: {description}.")
    if type(evidence.get("flash_bytes_reported")) is not int or evidence["flash_bytes_reported"] != FLASH_BYTES:
        blockers.append("Reported flash capacity is not verified as 4 MiB.")
    for key in ("secure_boot", "flash_encryption"):
        if evidence.get(key) != "disabled_verified":
            blockers.append(f"{key} is enabled or unverified; this raw-dump gate cannot qualify it.")
    if read_a is None or read_b is None:
        blockers.append("Two private local full readback files required.")
    else:
        a, b = Path(read_a), Path(read_b)
        try:
            if a.samefile(b):
                blockers.append("Readback files are the same underlying file.")
            else:
                aa, bb = read_backup(a), read_backup(b)
                if hashlib.sha256(aa).digest() != hashlib.sha256(bb).digest() or aa != bb:
                    blockers.append("Two full dumps are not byte-identical.")
                if not table_matches(aa) or not table_matches(bb):
                    blockers.append("Readback partition table/MD5 differs from source reference.")
                # These are only header hints, not cryptographic or image validation.
                if aa[0x1000] != 0xe9 or not any(aa[p[3]] == 0xe9 for p in EXPECTED if p[1] == 0):
                    blockers.append("Expected ESP32 boot/app header hints not present.")
        except (OSError, ValueError):
            blockers.append("Could not read two distinct regular local files of exact expected size.")
    return {
        "status": "BLOCKED" if blockers else "MANUAL_REVIEW_REQUIRED",
        "flash_authorized": False,
        "blockers": blockers,
        "limitations": [
            "Offline checks are not proof of capture provenance, correct wiring, app validity, physical rollback, or authorization.",
            "Evidence booleans are self-attestations, not independently verified by this program.",
            "No board identity, hashes, device secrets, file contents or paths are emitted.",
        ],
    }


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("manifest", type=Path, help="Local evidence JSON")
    p.add_argument("--read-a", type=Path)
    p.add_argument("--read-b", type=Path)
    args = p.parse_args(argv)
    try:
        evidence = json.loads(args.manifest.read_text(), object_pairs_hook=unique_pairs)
    except (OSError, ValueError):
        print(json.dumps({"status":"BLOCKED", "flash_authorized":False,
                          "blockers":["Unreadable or malformed manifest."]}))
        return 2
    result = review(evidence, args.read_a, args.read_b)
    print(json.dumps(result, indent=2))
    return 2 if result["status"] == "BLOCKED" else 0


if __name__ == "__main__":
    sys.exit(main())
