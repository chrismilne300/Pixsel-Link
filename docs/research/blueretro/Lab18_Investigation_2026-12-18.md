# Pixsel Studios — Pixsel Link Lab18
## Bluetooth transport investigation | 18 December 2026

**Disposition:** Read-only investigation complete. Direct Pixel-to-BlueRetro photo transfer remains blocked. Do not root the phone, flash either device, delete pairing files or modify the accepted Lab17 receiver. Next checkpoint: Lab18A — paired diagnostic capture, followed by a transport decision.

### 1. Inputs and reproducibility

| Input | Size | SHA-256 |
|---|---:|---|
| br_debug_trace.bin (failed phone attempt) | 131072 | fe6324136650453e4c93dfcd0a8b770777292b874083e8a70f30845c22ee8c8a |
| br_debug_trace (1).bin (successful Elves 2 test) | 131072 | 65f76637776927fe90a040b685fa2b76a9e7067a0bae7298dd529ba82b19cec3 |
| NS58_Elves2_V3.7.zip | 56139 | b2a447203f7329e8981050717cfc1aa143a00dd18d50015e9cfdad389e645784 |
| NS58_Elves2_V3.7.bin (inside ZIP) | 51188 | 486c308e857b24adde6e7b623af67c8d0a74b6038f57ffc41ea7e2b94683e1eb |

Adapter identifies itself as BlueRetro3, v25.07-beta-24-gddfc31b-dirty, ESP-IDF v5.4-dirty. Upstream files were fetched directly from darthcloud/BlueRetro at ref ddfc31b; the installed dirty build can differ. JoyConDroid app source was fetched on main (BluetoothControllerService.java blob db7d6cecd6f2e009c4344544a190dae73ba522d4). No binaries were executed.

### 2. Raw trace decoding and comparison

BlueRetro mon.c/mon.h defines an 11-byte packed monitor record header: little-endian length, opcode, flags, header length, timestamp type, timestamp. Total record bytes = encoded length + 2. Opcodes 2/3 = HCI command/event, 4/5 = ACL transmit/receive, 12 = system note. Decode HCI payload length and ACL payload length independently; stop at malformed framing. Search for independently valid records beyond the gap, but do not treat them as a continuous stream.

- Failed trace: 244 consecutive parsed records through offset 6564, including 51 commands/121 events, 62 ACL records, 10 notes. Timestamp span 208.3356 seconds. All validated HCI events are command completions, completed-packets events, LE meta-events, inquiry completions or disconnect. No Classic inquiry result, Classic connection request/completion, authentication-complete or SDP controller identity was found. No HCI Create Connection (0x0405) or Authentication Requested (0x0411) command was found. The previously reported Pixel address does not appear in either byte order. BLE random/private addresses mean this alone cannot exclude all phone traffic.
- Successful trace: 210 consecutive records through offset 5796. Strict scan recovers 1265 candidate records overall including the prefix. Later independently framed records contain SDP identification (offset 5961), Nintendo VID 057E/PID 2009, decoded HID fields, type 4/subtype 0 (offsets 6356 and 8248), and repeated incoming report ID 0x30 (e.g. offset 6287). This is evidence of working Switch Pro-compatible HID traffic, consistent with the hardware test. The first authentication/bonding exchange was not recovered. Timestamp at offset 5770 is 197867, but later offset 5934 contains 180318: do not infer uninterrupted chronological order or a fresh bond from this file.
- Both traces contain HCI Set Event Filter (0x0C05) at offsets 2095 and 2134, with success status 00 in command completions at 2117 and 2157. Inquiry and incoming connection filters match major class 0x05 using mask 0x1F in the middle CoD byte, i.e. Peripheral. Neither filters specific Nintendo service-class bits.
- Debug RAM is not a guaranteed clean or complete capture. The reviewed allocator does not zero all allocated debug data; config ATT writes disable tracing; the monitor writer's block-splitting calls also pass remaining rather than bounded lengths. These are caveats, not proven explanations for the specific gaps. Do not expose raw traces publicly: HCI data may contain secrets and device identifiers.

### 3. Classic HID: actual blocker narrowed, not proven

Upstream hci.c lines 47–60 and 186–189 install the exact filters observed in both traces. Inquiry handlers at 1370–1397 start a connection for an eligible candidate; incoming requests at 1434–1457 can create a generic HID device; successful authentication at 1491–1513 leads toward HID channel creation. SDP parsing (sdp.c 169 onward) reads PnP vendor/product IDs and descriptors. Generic HID is supported, so Nintendo IDs are not necessary for all controllers. SDP and authentication cannot be diagnosed for the phone before an identifiable link reaches those stages.

Critical correction to the earlier class-filter theory: JoyConDroid Companion documentation reports Android may advertise 0x180508 while the actual Nintendo controller uses 0x002508. BOTH match BlueRetro's major-class-only filter: (CoD & 0x001F00) == 0x000500. A phone-class 0x0200 major class would be rejected, but the Pixel's effective class during the actual attempts has not been measured. The Switch's stricter rules do not establish a BlueRetro root requirement.

JoyConDroid's BluetoothControllerService.registerApp supplies name, description, provider, HID subclass and descriptor through Android BluetoothHidDeviceAppSdpSettings; BluetoothHidDevice.connect and connection callbacks are available, but SDP settings do not expose arbitrary local CoD or PnP VID/PID. Changing class directly requires privileged Android permission. Don't spoof MACs, require root or keep rewriting report descriptors without knowing the failed stage. Existing Windows connection confirms functioning Android HID on at least one host.

### 4. Elves 2 V3.7

ZIP passes CRC checks; the 51188-byte firmware has entropy 7.996516 bits/byte. No recognizable Bluetooth/Switch/HID identifiers in printable strings. This is consistent with compression or encryption; no distinction or extracted firmware protocol is proven. Successful trace/source comparison is a better reference. No firmware changes warranted.

### 5. BLE routes

**Configuration channel: no direct controller-input transport found.** host.c 339–367 routes unknown ATT connections to configuration, and identified controller ATT connections to HID. att_cfg.c 698–793 implements writes to configuration structures, commands, OTA and virtual memory-card storage, not runtime controller injection. The memory-card handlers read/write the RAM/storage buffer; Genesis adapter mapping consumes controller buttons and axes, not that memory buffer. Debug download is not a photo bridge. Do not use OTA, arbitrary configuration, file operations or memory-card writes as a workaround.

**BLE HID peripheral: source-supported receiver, conditional Android feasibility.** hci.c 1087–1150 filters unbonded LE discovery using advertised HID Appearance category 0x0F and subtype 1–4 (keyboard, mouse, joystick, gamepad; gamepad 0x03C4). There is a special case for manufacturer identifier 0x0553 (assigned to Nintendo); do not use it as a production identity or spoof it to make a speculative connection. It also handles known LE keys/directed advertising. An advertised HID service UUID alone is not sufficient for this firmware's shown new-device path. On an eligible connection BlueRetro encrypts/pairs (hci.c 1054–1074; smp.c; 1562–1577) and att_hid.c discovers HIDS, report map, report references and CCC descriptors. This is a genuine alternate input path, but Android public AdvertiseData.Builder does not list an Appearance/raw AD-field setter. Android's public GATT server APIs support characteristic notifications, but Pixel-specific HIDS registration/advertising and bonding remain unverified. Do not promise BLE HID as a working unrooted solution. Configuration BLE and controller BLE are distinct roles.

### 6. Lab18A acceptance gate (diagnostics only)

1. Recover original Lab17 Android source and retain the verified Lab17 Nomad Port 2 receiver. Confirm exact app build, signing and existing sender framing before code work. No changes to receiver or device firmware.
2. Build a diagnostic-only Android variant using standard APIs if existing source permits. Log HID registration callback, discovery state, effective local CoD where observable, target bond-state transitions, connect return value, HID connection callback, and timestamps. Keep one HID app running and no competing host.
3. With user consent, obtain Pixel-side Bluetooth HCI snoop for one time-bounded attempted connection (Android Developer options; official AOSP instructions). Capture a fresh matching BlueRetro trace from power-on, avoiding web config until after the attempt. Record phone/adapter timestamps, target address and whether the attempt originated in the app or host. Capture one successful Elves control run separately; do not erase existing bonds. Restore Bank 1 thereafter. Only share relevant Bluetooth records privately; a whole Android bugreport may contain unrelated personal information. If filtered logs omit payloads or class information, record as unavailable rather than guessing.
4. Decode both sides and require one of: eligible inquiry response followed by connection request; explicit rejection code; a complete captured absence of Classic activity with known phone class. If class matches, investigate connection initiation/authentication and SDP next. If class does not match and cannot be changed through unprivileged APIs, gate direct Classic HID off.
5. For BLE, first test whether the stock Pixel can advertise an authorized HID Appearance and register a local HID service with no root; only if discovered, proceed to bonding, GATT map/reference/CCC reads and a single neutral report. Do not substitute the config service for HIDS. No vendor impersonation.
6. Before resuming photos, verify end-to-end a single input or known test symbol through BlueRetro to Port 2, then a deterministic short payload with sequence/CRC, then a small colour image. Confirm actual Lab17 wire framing, report mapping, pacing and throughput; neither successful pairing nor BLE GATT transfer proves that the Lab17 protocol can pass through standard Mega Mouse reports.

If both direct phone paths are blocked, propose an optional laptop/Linux software bridge as a separately approved experiment, or a future BlueRetro firmware project with a recovery plan; neither is authorized here.

### 7. Source provenance

Exact upstream revision referenced by installed firmware (dirty suffix means not byte-identical build):
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/hci.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/mon.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/mon.h
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/host.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/sdp.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/att_cfg.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/att_hid.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/smp.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/adapter/memory_card.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/adapter/wired/genesis.c
- https://github.com/darthcloud/BlueRetro/wiki/Debug-trace
- https://github.com/TeamJCD/JoyConDroid/blob/main/app/src/main/java/com/rdapps/gamepad/service/BluetoothControllerService.java
- https://github.com/TeamJCD/JoyConDroidCompanion
- https://developer.android.com/reference/android/bluetooth/BluetoothHidDeviceAppSdpSettings
- https://developer.android.com/reference/android/bluetooth/le/AdvertiseData.Builder
- https://developer.android.com/reference/android/bluetooth/BluetoothGattServer
- https://source.android.com/docs/core/connect/bluetooth/verifying_debugging
- https://android.googlesource.com/platform/frameworks/base/+/android12-release/core/java/android/bluetooth/BluetoothAdapter.java

No hardware changes, APK or ROM builds, firmware writes, source pushes, pairing-file changes or live testing performed. This checkpoint intentionally leaves the cause open and specifies the next verifiable tests.
