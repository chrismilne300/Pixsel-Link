#!/usr/bin/env python3
"""Compile exact notification dispatch + host bridge with mocked dependencies.
No firmware, device, report descriptor parser or wired output execution.
"""
import argparse
import hashlib
import pathlib
import subprocess
import tempfile

def checked(path, sha):
    data = path.read_bytes()
    if hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest() != sha:
        raise ValueError("unexpected upstream blob: " + str(path))
    return data.decode()

HARNESS = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#define BT_HID_GENERIC 0
#define BT_SW2 1
#define HID_MAX_REPORT 4
#define PAD 1
#define REPORT_NONE 0
#define BT_INIT 0
#define BT_ATT_OP_NOTIFY 0x1b
struct hid_report { uint32_t type, len; };
struct bt_dev { struct {uint32_t id, type;} ids; };
struct bt_data { struct {uint32_t report_type, report_id, report_cnt, flags[4], input_len; uint8_t *input;} base; };
struct {struct bt_data data[1];} bt_adapter;
struct bt_att_notify {uint16_t handle; uint8_t value[8];};
struct bt_hci_pkt {struct {uint8_t code;} att_hdr; struct bt_att_notify att_data[1];};
struct bt_att_hid {struct {uint16_t report_hdl; uint8_t id;} reports[HID_MAX_REPORT];};
static struct hid_report known={PAD,2}, ignored={REPORT_NONE,0};
static unsigned bridged, special, checks;
static struct hid_report *hid_parser_get_report(uint32_t dev, uint8_t id) {
    (void)dev; return id==1 || id==2 ? &known : id==3 ? &ignored : NULL;
}
static void atomic_clear_bit(uint32_t *flags, unsigned bit) {*flags &= ~(1u<<bit);}
static int atomic_test_bit(uint32_t *flags, unsigned bit) {return (*flags>>bit)&1;}
static void adapter_bridge(struct bt_data *d) {++bridged; d->base.flags[PAD]=1;}
static void bt_hid_sw2_hdlr(struct bt_dev *d, uint16_t handle, uint8_t *value, uint32_t len) {
    (void)d; (void)handle; (void)value; (void)len; ++special;
}
/* HOST */
static void dispatch(struct bt_dev *device, struct bt_att_hid *hid_data, struct bt_hci_pkt *bt_hci_acl_pkt, uint32_t att_len) {
    switch (bt_hci_acl_pkt->att_hdr.code) {
        /* NOTIFY */
    }
}
static void check(const char *s, int ok) {++checks; if (!ok) {fprintf(stderr,"%s failed\n",s); exit(1);}}
int main(void) {
    struct bt_dev dev={0};
    struct bt_data *d=&bt_adapter.data[0];
    struct bt_att_hid hid={.reports={{10,1},{11,2},{12,3},{13,4}}};
    struct bt_hci_pkt p={.att_hdr={BT_ATT_OP_NOTIFY}, .att_data={{.handle=10,.value={0x11,0x22,0x33,0x44}}}};
    dispatch(&dev,&hid,&p,5);
    check("first known input does not bridge",bridged==0 && d->base.report_cnt==1);
    dispatch(&dev,&hid,&p,5);
    check("second known input does not bridge",bridged==0 && d->base.report_cnt==2);
    dispatch(&dev,&hid,&p,5);
    check("third known input passes",bridged==1 && d->base.report_cnt==3);
    check("report ID from reference, parsed length, no leading ID",d->base.report_id==1 && d->base.input_len==2 && d->base.input[0]==0x11);
    p.att_data[0].handle=99; dispatch(&dev,&hid,&p,5);
    check("unrecognized handle ignored",bridged==1 && d->base.report_cnt==3);
    p.att_data[0].handle=12; dispatch(&dev,&hid,&p,5);
    check("REPORT_NONE ignored",bridged==1 && d->base.report_cnt==3);
    p.att_data[0].handle=13; dispatch(&dev,&hid,&p,5);
    check("unknown parsed ID ignored",bridged==1 && d->base.report_cnt==3);
    p.att_data[0].handle=11; dispatch(&dev,&hid,&p,5);
    check("second recognized reference ID passes",bridged==2 && d->base.report_id==2);
    dev.ids.type=BT_SW2; dispatch(&dev,&hid,&p,5);
    check("SW2 has separate path",special==1 && bridged==2);
    printf("%u cases PASS: notification handle dispatch + mocked generic report bridge\n",checks);
}
'''

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("att_hid",type=pathlib.Path)
    p.add_argument("host",type=pathlib.Path)
    a=p.parse_args()
    att=checked(a.att_hid,"afc679ea2cdab1cda6fb16dba4c9b7ff6de6a416")
    host=checked(a.host,"89b69922b0f0b884515c6c9c1a625b5c83b72d19")
    start=att.index("        case BT_ATT_OP_NOTIFY:")
    end=att.index("\n        default:\n",start)
    hs=host.index("void bt_host_bridge(")
    he=host.index("\n}",hs)+2
    code=HARNESS.replace("/* HOST */",host[hs:he]).replace("/* NOTIFY */",att[start:end])
    with tempfile.TemporaryDirectory() as t:
        src=pathlib.Path(t)/"verify.c"; exe=pathlib.Path(t)/"verify"
        src.write_text(code)
        subprocess.run(["cc","-std=c11","-Wall","-Wextra","-O2",str(src),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=="__main__":
    main()
