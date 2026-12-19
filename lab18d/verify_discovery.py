#!/usr/bin/env python3
"""Offline test of the exact upstream BlueRetro LE advertisement field gate.
Read-only source input, temporary native harness, no Bluetooth or device access.
Only well-formed legacy advertising data are tested.
"""
import argparse
import hashlib
import pathlib
import subprocess
import tempfile

BLOB = "4e2f39be7dc66f765315b9375831afd893189dc8"

def extract(path):
    data = path.read_bytes()
    digest = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
    if digest != BLOB:
        raise ValueError("wrong hci.c Git blob; fetch exact ddfc31b source")
    source = data.decode()
    start = source.index("/* Filter HID device */")
    end = source.index("\n connect:" if "\n connect:" in source[start:] else "\nconnect:", start)
    return source[start:end]

HARNESS = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define BT_DATA_GAP_APPEARANCE 0x19
#define BT_DATA_MANUFACTURER_DATA 0xff

static int gate(uint8_t *data, size_t size) {
    uint8_t *end = data + size;
    uint8_t len, type;
    uint16_t value;
    /* UPSTREAM */
connect: return 1;
skip: return 0;
}
static unsigned checks;
static void expect(const char *label, uint8_t *a, size_t n, int result) {
    int got = gate(a,n);
    ++checks;
    if (got != result) { fprintf(stderr,"%s: got %d expected %d\n",label,got,result); exit(1); }
}
int main(void) {
    uint8_t a[] = {3,0x19,0,0};
    for (unsigned i=0;i<65536;++i) {
        a[2]=i&255; a[3]=i>>8;
        expect("all appearances",a,sizeof a,i>=0x03c1 && i<=0x03c4);
    }
    uint8_t flags[] = {2,1,6};
    uint8_t svc[] = {2,1,6,3,3,0x12,0x18};
    uint8_t svcdata[] = {2,1,6,5,0x16,0x12,0x18,0xc4,3};
    uint8_t nested[] = {2,1,6,7,0x16,0x12,0x18,3,0x19,0xc4,3};
    uint8_t tds[] = {6,0x26,1,0,2,0xc4,3};
    uint8_t solicit[] = {3,0x14,0x12,0x18};
    uint8_t name[] = {5,9,'H','I','D','!'};
    uint8_t tx[] = {2,0xa,0};
    uint8_t combined[] = {2,1,6,3,3,0x12,0x18,3,0x19,0xc4,3};
    uint8_t generic[] = {2,1,6,3,3,0x12,0x18,3,0x19,0xc0,3};
    expect("flags",flags,sizeof flags,0);
    expect("HIDS UUID",svc,sizeof svc,0);
    expect("HIDS service data",svcdata,sizeof svcdata,0);
    expect("nested appearance bytes",nested,sizeof nested,0);
    expect("transport discovery data",tds,sizeof tds,0);
    expect("HIDS solicitation",solicit,sizeof solicit,0);
    expect("local name",name,sizeof name,0);
    expect("TX power",tx,sizeof tx,0);
    expect("flags + HIDS + gamepad appearance",combined,sizeof combined,1);
    expect("generic HID appearance",generic,sizeof generic,0);
    printf("%u cases PASS: all 65536 Appearance values plus 10 packet fixtures\n",checks);
    return 0;
}
'''

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("hci_source",type=pathlib.Path)
    args=p.parse_args()
    if __import__("sys").byteorder != "little":
        raise RuntimeError("upstream uses native little-endian uint16 reads")
    code = HARNESS.replace("/* UPSTREAM */", extract(args.hci_source))
    with tempfile.TemporaryDirectory() as tmp:
        c=pathlib.Path(tmp)/"verify.c"
        exe=pathlib.Path(tmp)/"verify"
        c.write_text(code)
        subprocess.run(["cc","-std=c11","-O2","-fno-strict-aliasing",str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
if __name__=="__main__":
    main()
