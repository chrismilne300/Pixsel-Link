# Pixsel Link Lab18C — Classic connection rejection
19 December 2026 | Read-only evidence checkpoint; no APK, ROM, firmware or hardware changes.

## Disposition
Verified: Pixel 7 writes a Phone class to its controller, successfully registers HID but its selected BlueRetro Classic ACL connection fails with status 0x0F. Both earlier BlueRetro monitor captures show the same successfully installed Peripheral-only class filters. Class mismatch is the strongest causal explanation; exact remote-side rejection is not yet directly observed in a simultaneous trace. Do not change addresses, bonds, HID descriptors, firmware or hardware to guess at a fix.

## Inputs and recovery
Parent Lab18B: 598cfc45ea7a009ca5fb20cad29cbd907daf7533. Its source and Lab18A findings remain intact. Lab18B's four Python tests pass again locally. Lab18B uses SUBCLASS2_GAMEPAD in SDP registration; successful registration is not a Classic ACL connection.

Original evidence remains in the user's private files/chat, not copied into this repository. The 19 December screenshots show:
- 1000011895.png: previous Windows virtual-cable association, bond 12, dual mode, disconnected, not the selected adapter. Does not establish causation.
- 1000011896.png: BLE advertisement from selected address, first RSSI -61, 52 observations during 15-second scan.
- Screenshot_20261219-153958.png / 1000011899.png: Android cached type LE (2); ordinary discovery candidate same address. Cached type does not establish the absence of Classic support.
- 1000011902.png: foreground HID registration successful; selected device unbonded; connect true then CONNECTING then DISCONNECTED; terminal callback elapsed 371 ms, no public reason. Foreground re-registration works. App times align with HCI capture below.
- HCI filtered log was enabled then switched off by user.

| Private input | Bytes | SHA-256 |
|---|---:|---|
| btsnoop_hci.log.filtered | 34369 | 9661c0fbea93c8d5062c44fa77181d46fdd8b013a9497efa9dd6b7db73e4d610 |
| br_debug_trace.bin (prior failed test) | 131072 | fe6324136650453e4c93dfcd0a8b770777292b874083e8a70f30845c22ee8c8a |
| br_debug_trace (1).bin (Elves 2 successful test) | 131072 | 65f76637776927fe90a040b685fa2b76a9e7067a0bae7298dd529ba82b19cec3 |

## Independent phone HCI validation
Btsnoop v1, link type 1002 (H4); 649 complete records (231 commands, 418 events), no record truncation, no recorded drops, all original/captured lengths equal, all H4 lengths match. Coverage 15:44:07.793135–15:51:58.469696 UTC. Filtered capture contains no ACL data; absence of payloads is not evidence of absence on other links. Lab18B summary and separate Lab18C decoder agree on the three target connection records.

| File offset (decimal) | UTC | HCI observation |
|---|---|---|
| 2631 | 15:44:07.898117 | Write Class of Device 0x0C24, bytes 0C 42 5A -> 0x5A420C |
| 2662 | 15:44:07.898676 | Command Complete 0x00, class write succeeded |
| 19770 | 15:44:54.657406 | Classic Create Connection 0x0405 for selected BlueRetro address |
| 19811 | 15:44:54.671387 | Command Status 0x00: command accepted, not link established |
| 19842 | 15:44:54.996990 | Classic Connection Complete 0x03, status 0x0F, link type ACL |

339.584 ms from create command to failure. The capture starts with HCI Reset, contains only one class write and no read-class command or later reset; no class update between successful write and attempt observed. The last recorded controller class is Phone, major 0x02. No successful target ACL or target-address authentication exchange recovered; the failure precedes usable Classic ACL, SDP and HID reports. Filtered log cannot verify an unseen over-the-air class or remote controller internal reason.

## BlueRetro comparison
Installed revision identifies as v25.07-beta-24-gddfc31b-dirty, not guaranteed byte-identical to upstream. Both earlier (not simultaneous with phone) monitor traces have an initial contiguous framed prefix, with validated command/event lengths and matching selected address from Read BD_ADDR completion (record offset 722). Both:
- offsets 1239/1254 clear filters, success;
- offsets 2095/2117 Set Event Filter payload 01 01 00 05 00 00 1F 00, status 00 (inquiry);
- offsets 2134/2157 Set Event Filter payload 02 01 00 05 00 00 1F 00 01, status 00 (connection; auto-accept off).
Upstream hci.c lines 47–60 and 187–188 match these bytes. It filters on major class only, not specific VID/PID or minor/service bits. Incoming connection request handler 1434–1457 accepts a new device when a slot is available; no explicit reject command path found in this source file. Successful connection handling precedes SDP/HID.

    required = 0x000500
    mask     = 0x001f00
    Pixel    = 0x5a420c & mask = 0x000200   FAIL
    Peripheral example 0x002508 & mask = 0x000500 PASS

The Peripheral example is NOT a measured Elves CoD. Successful Elves capture contiguous prefix 210 records / 5796 bytes; failed trace 244 / 6564. Independent bytewise scan finds later framed successful-capture candidates at offset 5961 (VID 057E PID 2009), 6356/8248 (type 4 subtype 0), 6287 (inbound ACL HID DATA INPUT A1 30). 1005 framed candidates with A1 30 at the expected L2CAP payload position, not proof of distinct chronological packets. No valid Classic inquiry/connection request, connection complete or authentication-complete event recoverable from either dump; the Elves class and fresh pairing sequence are unmeasured. Non-contiguous candidate records cannot establish chronology; both captures contain stale or structurally incomplete tail regions.

## Interpretation and limits
Bluetooth Core 6.0 Vol 4 Part E 7.3.3 permits class-based connection filtering, and sends a connection request to host on matching filter with auto-accept off. Core Vol 1 Part F 2.15 defines 0x0F as rejected due to unacceptable BD_ADDR, not authentication failure (0x05) or security rejection (0x0E). SIG HCI/HFC/BV-06-C shows a nonmatching *address* filter may cause controller-level 0x0F with no host request event; this is supporting precedent, not a direct test of this class filter. Hence the class mismatch is verified; 0x0F specifically caused by that filter is strongly supported but not independently proven by a simultaneous adapter trace. No evidence that the laptop association caused this attempt's rejection, or that an alternative target address would help. The successful Elves test demonstrates working compatible controller traffic with the same initialized filters. The handset's registered HID SDP subclass is not the controller's CoD, and the normal SDK SDP registration does not expose a class setter. AOSP's class-setting implementation has historically required BLUETOOTH_PRIVILEGED; no supported stock app API demonstrated here to change it. Do not claim all Android versions have the same class.

## Lab18D next gate (no action on devices performed)
1. One controlled comparative discovery/connection capture, using unchanged Lab18B if hardware evidence is needed: power on with existing debug capture workflow only if user approves, keep Elves off for one Pixel attempt with HID registered and discoverable, then retrieve adapter trace using existing read-only download workflow; separately repeat Elves control. No config writes other than previously approved reversible debug capture setting, restore normal bank after; no bond deletion. An independent Classic scanner (e.g. laptop tool that actually exposes Class of Device) can measure both devices, without pairing or changing their identity. Record class, filter setup, inquiry/connection events and exact time. If phone is observed as major 2 and excluded while Elves is observed as major 5, strongest direct comparative confirmation; if a matching class appears or adapter accepts Pixel, investigate next failure stage rather than assuming filter. Do not repeat indefinitely if monitor gaps prevent attribution.
2. Prefer software-only Lab18D feasibility research before asking user for another bugreport: verify whether the existing BlueRetro BLE HID discovery path can receive a standard Android-accessible advertisement containing HID Appearance 0x03C4. Review current public Android advertiser/GATT APIs; no vendor impersonation, privileged API workarounds, config/OTA writes, or photo transfer yet. If stock API cannot set Appearance, document blocker rather than ship a speculative APK. If feasible, build a separate diagnostic advertising a genuine HID service; require observed advertisement, controller connection, GATT discovery and one neutral report before Lab17 receiver test. Existing config BLE detection is not BLE input support.
3. If neither direction meets the gate, stop direct stock-phone route and propose a separately authorized software bridge (not a firmware change). No claim a bridge already works.

## Reproduce privately
Run `python3 lab18c/verify.py SELECTED_MAC phone.log failed.bin successful.bin` with the original private files. It validates the framed streams, reports class and status, and does not print selected address, other addresses, raw ACL or keys. It intentionally accepts command/event-only H4 captures; other packet types are rejected rather than guessed. Also run Lab18B hci_summary.py for independent target-status comparison. No raw capture or screenshot published.

## Sources
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/hci.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/mon.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/mon.h
- https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-60/out/en/host-controller-interface/host-controller-interface-functional-specification.html (7.3.3)
- https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-60/out/en/architecture%2C-change-history%2C-and-conventions/controller-error-codes.html (2.15)
- https://files.bluetooth.com/wp-content/uploads/dlm_uploads/2025/05/HCI.TS_.p37.pdf (HCI/HFC/BV-06-C)
- https://developer.android.com/reference/android/bluetooth/BluetoothHidDeviceAppSdpSettings
- https://android.googlesource.com/platform/packages/apps/Bluetooth/+/refs/heads/android10-dev/src/com/android/bluetooth/btservice/AdapterService.java (historical permission implementation; not exact installed OS)
