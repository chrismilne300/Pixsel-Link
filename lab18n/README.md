# Pixsel Link Lab18N — independent PC diagnostic

This is an isolated continuation of Lab18M commit 34b80fa83bf476a4f78d1df872fa3d9bbc46cb4f; it does not supersede Lab22/23 application framing, Lab31 keyboard work, or BlueRetro firmware. Lab18L physically passed joint registration + local connectable advertising on Pixel 7; Lab18M built in CI but remote scan/pairing is unverified. Lab18N divides the next qualification into three modes.

| App mode | Marker | Connectable | Local database | What constitutes a pass |
|---|---|---|---|---|
| Scan-only (default) | 18 0C | No | none | PC records exactly one matching advertisement |
| Private-only | 18 0D | Yes | private characteristics only | explicit approval + bonded Android read + two distinct nonce write/read echoes |
| Joint neutral HID | 18 0E | Yes | private + 1812 report mode | private echo remains valid while joint HID is registered; HID acceptance separately assessed |

These markers are intentionally not BlueRetro automatic connection candidates. No firmware download, pairing/reset, controller injection, persistent state, or user data transfer. Existing HID report layout unchanged: report ID 1, payload 3 bytes, 8 buttons and 2 axes; only neutral input reads, no notifications, no counterfeit identity. HOGP conformance and host recognition not qualified.

## Physical diagnostic
1. Install the Android debug APK independently of earlier app packages. BlueRetro/Nomad and other Bluetooth accessories OFF; keep phone and PC Bluetooth ON.
2. On Windows install Python from a trusted source if required, then run `py -m pip install bleak`. Download the probe.
3. Grant Nearby permissions in Lab18N; confirm isolation; press **1. Start scan-only** and immediately run `py windows_probe.py` on PC. Expected phone local result: connectable=false; independent PC result: `REMOTE ADVERTISEMENT PASS`. Stop after this first result and copy both logs.
4. **Only after a successful scan and explicit approval to pair:** check PC scan passed consent on the phone, press **2. Private-only transport test**, run `py windows_probe.py --mode private --connect`. It rescans and refuses ambiguous matches. Type CONNECT, approve the connected test PC on phone, type PAIR, accept expected matching PC/Pixel OS prompts only. A pairing bond may persist; app never modifies old bonds or automatically unpairs. If any prompt is unexpected, cancel and stop.
5. Expected phone diagnostic logs: private registration PASS; local connectable advertisement PASS; remote connection and peer explicitly approved; read marker; two accepted challenges and read responses. PC: remote advertisement PASS, PC CONNECTED, PAIR REQUEST RETURNED (not standalone bond evidence), private marker read PASS, PRIVATE TWO-NONCE ECHO PASS. Keep app visible. Windows may reserve HID resources or auto-pair during enumeration; record failures, do not weaken OS security or rerun repeatedly. Android visibility loss, disconnect/foreign connection, explicit stop, 120s test window clean up transient services. Keep phone log and command output.
6. Joint neutral mode is an optional next approved phase only after private transport passed. `py windows_probe.py --mode joint --connect`; the PC probe deliberately reads only the private service. No claim that a Windows HID device or BlueRetro connection has been achieved.

## Private diagnostic wire values
Private service `b6e11818-7b42-4f46-a1bc-18a800000001`.
- Marker READ `b6e11819-7b42-4f46-a1bc-18a800000001`
- Challenge WRITE-with-response `b6e1181a-7b42-4f46-a1bc-18a800000001`
- Response READ `b6e1181b-7b42-4f46-a1bc-18a800000001`

Encrypted permissions on all three; app also requires explicit per-session peer approval, visible-user consent boxes, bonded state, peer match. Request exactly 12 bytes: ASCII PLN, 0x01, 8-byte arbitrary nonce. Response PLN, 0x81, same nonce. Test vector `504c4e010001020304050607` -> `504c4e810001020304050607`. A malformed or immediately repeated request fails without modifying the prior response. Before first valid challenge, response reads get an application error. Per-session state is reset on start and cleanup. No notifications, prepare writes or fragmentation; a full 12-byte response fits minimum ATT MTU. This echo is not cryptographic authentication, MITM protection, production protocol, HID input or console delivery. OS-encrypted permissions plus BOND_BONDED alone are not proof of secure authenticated pairing.

## Verification
Host-independent Java checks cover report length/neutrality, bounded reads, CCC, control, modes, challenge and echo state. Python tests cover advertisement matching, mode separation, malformed data and exact echo. Both are independent of radio and Windows OS behaviour. GitHub Actions compiles Android SDK35 and verifies debug APK signature. Sources: Android BluetoothGattServer official API docs; Bleak client and Windows backend docs.
