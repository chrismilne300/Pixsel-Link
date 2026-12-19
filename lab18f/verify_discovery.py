#!/usr/bin/env python3
"""Lab18F offline manufacturer field test of the exact upstream BlueRetro gate.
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
    /* Synthetic well-formed fixtures, never serialized to a radio. */
    uint8_t a[] = {3,0xff,0,0};
    for (unsigned i=0;i<65536;++i) {
        a[2]=i&255; a[3]=i>>8;
        expect("all manufacturer fields",a,sizeof a,i==0x0553);
    }
    uint8_t b[] = {5,0xff,0x53,5,0,0};
    for (unsigned i=0;i<256;++i) {
        b[4]=i; b[5]=255-i;
        expect("extra manufacturer data ignored",b,sizeof b,1);
    }
    uint8_t wrong_first[] = {3,0x19,0xc0,3,3,0xff,0x53,5};
    uint8_t wrong_last[] = {3,0xff,0x53,5,3,0x19,0xc0,3};
    uint8_t valid_first[] = {3,0x19,0xc4,3,3,0xff,0,0};
    uint8_t valid_last[] = {3,0xff,0,0,3,0x19,0xc4,3};
    uint8_t service[] = {3,3,0x12,0x18};
    uint8_t unrelated[] = {3,0xff,0x53,5,3,3,0x12,0x18};
    uint8_t name[] = {5,9,'T','e','s','t'};
    uint8_t nested[] = {5,0x16,0x12,0x18,0x53,5};
    expect("nonmatching appearance first",wrong_first,sizeof wrong_first,0);
    expect("nonmatching appearance last",wrong_last,sizeof wrong_last,1);
    expect("matching appearance first",valid_first,sizeof valid_first,1);
    expect("matching appearance last",valid_last,sizeof valid_last,1);
    expect("HIDS UUID alone",service,sizeof service,0);
    expect("manufacturer + HIDS UUID",unrelated,sizeof unrelated,1);
    expect("neutral name",name,sizeof name,0);
    expect("manufacturer bytes inside service data",nested,sizeof nested,0);
    printf("%u cases PASS: 65536 manufacturer values + 256 payload variations + 8 field fixtures\n",checks);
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
