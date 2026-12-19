#!/usr/bin/env python3
"""Offline arithmetic verification of BlueRetro ddfc31b class filtering.
No Bluetooth, device access, firmware or APK.
"""
MASK, REQUIRED = 0x001F00, 0x000500
PIXEL = 0x5A420C
PROFILES = {"gamepad": 0x02, "keyboard": 0x40, "mouse": 0x80, "combo": 0xC0}

def matches(cod):
    return (cod & MASK) == REQUIRED

def main():
    assert not matches(PIXEL)
    assert matches(0x002508)
    for profile, subclass in PROFILES.items():
        # Even hypothetical replacement of the minor byte cannot change major class.
        hypothetical = (PIXEL & 0xFFFF00) | subclass
        assert not matches(hypothetical)
        print(f"{profile}: SDP subclass 0x{subclass:02X}; hypothetical class 0x{hypothetical:06X}; excluded")
    # Exhaust all 19 bits not tested by the filter while keeping major class Phone.
    count = 0
    for other in range(1 << 19):
        cod = ((other >> 8) << 13) | 0x0200 | (other & 0xFF)
        assert not matches(cod)
        count += 1
    print(f"{count} non-major-bit combinations with major Phone: all excluded")
    for maj in range(32):
        assert matches(maj << 8) == (maj == 5)
    print("32 major classes checked; only Peripheral passes")
if __name__ == "__main__":
    main()
