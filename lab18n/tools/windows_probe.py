"""Isolated, opt-in Pixsel Link BLE radio/private-echo diagnostic; standard input prompts gate pairing."""
import argparse
import asyncio
import secrets
import sys

PRIVATE="b6e11818-7b42-4f46-a1bc-18a800000001"
MARKER="b6e11819-7b42-4f46-a1bc-18a800000001"
CHALLENGE="b6e1181a-7b42-4f46-a1bc-18a800000001"
RESPONSE="b6e1181b-7b42-4f46-a1bc-18a800000001"
HID="00001812-0000-1000-8000-00805f9b34fb"
MODES={"scan": b"\x18\x0c", "private": b"\x18\x0d", "joint": b"\x18\x0e"}


def matching(ad, mode):
    # No name or vendor spoofing; exact 128-bit service data and marker.
    data = {k.lower(): bytes(v) for k,v in ad.service_data.items()}
    uuids = {u.lower() for u in ad.service_uuids}
    return data.get(PRIVATE) == MODES[mode] and ((HID in uuids) == (mode=="joint"))


def frame(nonce):
    if len(nonce) != 8:
        raise ValueError("nonce must be exactly 8 bytes")
    return b"PLN\x01" + nonce


def valid_echo(request, response):
    return (len(request) == 12 and request[:4] == b"PLN\x01"
            and bytes(response) == b"PLN\x81" + request[4:])


async def await_enter(prompt, expected):
    return await asyncio.to_thread(input, prompt) == expected


async def exchange(client, nonce):
    request = frame(nonce)
    await asyncio.wait_for(client.write_gatt_char(CHALLENGE, request, response=True), timeout=15)
    response = bytes(await asyncio.wait_for(client.read_gatt_char(RESPONSE), timeout=15))
    if not valid_echo(request, response):
        raise RuntimeError("PRIVATE ECHO MISMATCH")


async def run(mode, connect):
    from bleak import BleakScanner, BleakClient
    print("Scan starts in 12-second window. Start the matching Lab18N mode on Pixel.")
    found = await BleakScanner.discover(timeout=12, return_adv=True)
    hits = [(d,a) for d,a in found.values() if matching(a, mode)]
    if len(hits) != 1:
        print("REMOTE ADVERTISEMENT NOT QUALIFIED; EXACT MATCHES", len(hits))
        return 2
    d,a = hits[0]
    print("REMOTE ADVERTISEMENT PASS", d.address, "RSSI", a.rssi, "marker", MODES[mode].hex())
    if not connect:
        print("SCAN ONLY; no connection, service read or pairing inferred.")
        return 0
    if not await await_enter("Verified isolated PC test? Type CONNECT to initiate a connection (or Enter to stop): ", "CONNECT"):
        print("Cancelled before connection")
        return 1
    try:
        # No forced pair on construction. Some OSes pair automatically during discovery;
        # user must approve only the test peer in the app and any matching OS prompt.
        async with BleakClient(d, services=[PRIVATE], timeout=25, winrt={"use_cached_services": False}) as client:
            print("PC CONNECTED", client.is_connected)
            if not await await_enter("Approve this PC in Lab18N. Then type PAIR to request Windows pairing (Enter stops): ", "PAIR"):
                return 1
            await asyncio.wait_for(client.pair(), timeout=30)
            print("PAIR REQUEST RETURNED; Android's bond status and OS confirmation still authoritative")
            remote_marker = bytes(await asyncio.wait_for(client.read_gatt_char(MARKER), timeout=15))
            if remote_marker != MODES[mode]:
                raise RuntimeError("REMOTE MARKER MISMATCH")
            print("PRIVATE MARKER READ PASS", remote_marker.hex())
            x = secrets.token_bytes(8)
            y = secrets.token_bytes(8)
            while x == y:
                y = secrets.token_bytes(8)
            await exchange(client, x)
            await exchange(client, y)
            print("PRIVATE TWO-NONCE ECHO PASS; not HID/console or MITM-security proof")
            return 0
    except Exception as e:
        print("TRANSPORT NOT QUALIFIED", type(e).__name__, str(e))
        return 3


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--mode",choices=MODES,default="scan")
    p.add_argument("--connect",action="store_true")
    a=p.parse_args()
    if a.connect and a.mode=="scan":
        p.error("scan-only mode is nonconnectable")
    try:
        return asyncio.run(run(a.mode,a.connect))
    except ImportError:
        print("Install the BLE dependency using: py -m pip install bleak")
        return 4
    except (KeyboardInterrupt, EOFError):
        print("Cancelled")
        return 1
    except Exception as e:
        print("SCAN ERROR", type(e).__name__, str(e))
        return 2


if __name__=="__main__":
    sys.exit(main())
