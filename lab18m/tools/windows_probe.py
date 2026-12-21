"""Windows/other Bleak host, default scan-only; no connection without explicit --connect."""
import argparse, asyncio
PRIVATE="b6e11818-7b42-4f46-a1bc-18a800000001"
VALUE="b6e11819-7b42-4f46-a1bc-18a800000001"
HID="00001812-0000-1000-8000-00805f9b34fb"
MARKER=bytes([0x18,0x0b])
def matching(adv):
    return adv.service_data.get(PRIVATE)==MARKER and HID in adv.service_uuids
async def run(connect):
    from bleak import BleakScanner, BleakClient
    print("Start Lab18M on Pixel now. Scanning for 12 seconds...")
    pairs=await BleakScanner.discover(timeout=12,return_adv=True)
    hits=[(d,a) for d,a in pairs.values() if matching(a)]
    print("Exact marker + HID candidates:",len(hits))
    for d,a in hits: print("REMOTE ADVERTISEMENT PASS",d.address,"RSSI",a.rssi,"marker",a.service_data[PRIVATE].hex())
    if not connect or len(hits)!=1: return
    device,_=hits[0]
    print("Connecting ONLY to the matching Pixel. Approve this PC on the Pixel when prompted.")
    async with BleakClient(device,timeout=15,services=[PRIVATE]) as c:
        print("PC connected:",c.is_connected)
        decision=await asyncio.to_thread(input,"Approve peer on Pixel; type PAIR to request Windows pairing, or Enter to stop: ")
        if decision!="PAIR":return
        await c.pair()
        print("Windows pairing request returned; verify Pixel log and OS prompts.")
        result=bytes(await c.read_gatt_char(VALUE))
        print("PRIVATE READ",result.hex(),"PASS" if result==MARKER else "MISMATCH")
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("--connect",action="store_true")
    asyncio.run(run(p.parse_args().connect))
