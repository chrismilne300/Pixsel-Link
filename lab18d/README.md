# Pixsel Link Lab18D — stock Android BLE HID feasibility
19 December 2026 | Parent: Lab18C 074e044d362bae2dc9515fb86d3ca0412290c922

## Disposition
Direct, newly discovered BLE HID from a stock Pixel 7 is **blocked at the documented advertising API gate** for the reviewed BlueRetro revision ddfc31b. Do not ship a speculative APK. Lab18C's Classic rejection remains a separate, verified class mismatch and strongly supported causal explanation, not a proven remote-side rejection event. Existing firmware (dirty build), hardware, pairing records, Lab17 receiver, and Lab18A/B APKs remain untouched.

## 1. Exact BlueRetro discovery path
Upstream hci.c blob 4e2f39be7dc66f765315b9375831afd893189dc8, same as Lab18C. At lines 1087–1155 the legacy LE Advertising Report handler:
- For ADV_IND, first checks for an existing LE LTK matching address and address type.
- Accepts ADV_DIRECT_IND as a separate branch (not a supported arbitrary app workaround).
- For an unrecognized device, iterates top-level AD structures, recognizes GAP Appearance (AD type 0x19), requires appearance category 0x0F and subtype 1–4. A nonmatching Appearance immediately skips.
- Has a separate manufacturer-specific identification branch; not approved for Pixsel Link and not a legitimate generic-ID substitute. No vendor impersonation or packet tricks proposed.
- Does not match HID service UUID or service data; on eligibility, checks device slot and creates LE connection. It is an eligibility gate, not a connection guarantee.

hci.h blob e4fecfd0d6881398a953895428c132399f3f7f68 confirms the AD type constants. Appearance values per Bluetooth SIG: 0x03C1 keyboard, 0x03C2 mouse, 0x03C3 joystick, 0x03C4 gamepad. Generic HID 0x03C0 is excluded. Gamepad AD structure: 03 19 C4 03. HIDS UUID 0x1812 is distinct from the Appearance field. A normal advertising packet with flags and HIDS UUID but no Appearance is ineligible unless an independently valid special branch applies.

Active discovery is enabled in bt_hci_start_inquiry (1264–1273); active scan policy 0 accepts all advertisements (869–879). Outside inquiry, passive scan policy 1 uses accept-list filtering (882–892, 1276–1283). Actual scan state, advertisement event type, address, free slot, pairing and encryption remain additional gates.

## 2. Offline verification
verify_discovery.py extracts the actual upstream field loop at lines 1107–1132 after matching its complete Git blob hash, compiles a temporary native C harness and compares all 65,536 Appearance values with the four expected values. Ten additional well-formed packet fixtures:
- flags only, flags+HIDS UUID, HID service data, nested Appearance bytes inside service data, transport discovery data, solicitation UUID, local name, TX power: all ineligible;
- flags+HIDS+gamepad Appearance: eligible;
- flags+HIDS+generic HID Appearance: ineligible.
65,546/65,546 PASS. No radio, device identity, controller firmware, malformed packets, address allowlist, or full HCI path simulated. The extracted expression runs on a little-endian host, and no full ESP32 firmware or Android runtime was emulated. Results prove field eligibility under the source logic, not successful pairing.

Reproduce: obtain exact upstream hci.c from ddfc31b, then run `python3 lab18d/verify_discovery.py /path/to/hci.c` on a little-endian host with C compiler. No raw Bluetooth traces required.

## 3. Android public API gate
Android's public AdvertiseData.Builder reference (updated 17 Dec 2026 at time of review) permits service UUIDs, service data, solicitation UUIDs, transport discovery data, manufacturer data, device name and TX power. No public Appearance or raw arbitrary AD setter is documented. Examined AOSP AdvertiseData.java blob 6c313d8a71617cfc33402b4b06632adc22f4355b likewise has no Appearance field; archived AOSP AdvertiseHelper.java blob 5f48a07657d497f935c6ee62d10eeb36a31502b8 demonstrates structural encoding with typed length/type wrappers (UUID list 0x03, service data 0x16, transport data 0x26, etc). Encoding Appearance bytes inside those payloads does not create top-level AD 0x19, as offline tests demonstrate. AdvertisingSet APIs still consume AdvertiseData. Address-type overrides and directed advertisements require privileged permission per official documentation. No hidden APIs, root, malformed packet techniques or privileged workarounds pursued.

A public GATT server can request service registration, but successful callback and HIDS runtime availability on this exact Pixel have not been measured. A GATT database Appearance characteristic is not the advertising field and cannot solve the first connection gate by itself. Some Android HID UUID restrictions are client-side; do not assert the Pixel rejects local HID service registration without hardware evidence. The installed Pixel OS/build is not identified by source analysis; documented API limitation is not a proof that no OEM system feature exists. No special HID peripheral system API for ordinary apps was demonstrated.

## 4. No alternate shortcut through existing config BLE
host.c lines 339–359 routes ATT without an identified controller to config handler, not the HID bridge. hci.c 1054–1072 pairs or encrypts identified LE controllers; 1562–1577 begins ATT HID after successful encryption. att_hid.c 160–180 requires discovery of HID service handles; 303–362 reads map/references; 365–373 writes CCC notification subscriptions; 673–689 passes recognized report notifications to host bridge. A phone connecting to BlueRetro configuration service is the opposite role and does not create this controller connection. host.c 650–680 checks/stores actual LE LTK by full address, not merely a phone pairing entry. Existing Classic Windows HID association and previous BLE config connection do not prove matching BlueRetro LE HID bond. No key manipulation considered.

## 5. Software bridge feasibility — next authorized checkpoint
BlueZ on Linux exposes actual uint16 Appearance through org.bluez.LEAdvertisement1, a peripheral advertisement type, ServiceUUIDs and external GATT registration via GattManager1. This is a legitimate documented software route to advertise a real custom HID gamepad, not manufacturer impersonation. Source-based eligibility only: current laptop Windows radio, Linux support, installed BlueZ version, advertisement placement, service registration, security and BlueRetro connection have not been tested. Do not recommend buying hardware, installing another OS, changing a driver or changing bonds without user approval.
Windows native APIs: current Microsoft GATT server documentation permits connectable/discoverable publication and does not list HIDS among its four reserved services, unlike older documentation. That alone is not proof of a usable controller. GattServiceProvider service data is not a top-level Appearance field. No supported connectable-HIDS+Appearance mechanism verified on Windows. Don't state Windows impossible or assume a generic advertisement publisher is sufficient.
Suggested Lab18E: ask whether existing Linux environment is available or user wants Windows-only feasibility; read-only radio capability check for LE peripheral advertising and appropriate BlueZ interface (or Windows equivalent). If available, separately authorize a bounded experiment advertising a real test HID gamepad with standard Appearance, observe it in an independent scanner, then require BlueRetro discovery, successful LE encryption, HIDS map/ref/CCC and one neutral report. No photos before a known symbol reaches unchanged Lab17 receiver. If passed, phone-to-laptop over local Wi-Fi/USB can be evaluated as separate transport. If not available, stop and discuss constraints rather than repeat failed app tests. No firmware/hardware changes needed for research. Optional independent comparative Classic class measurement remains a Lab18C confirmation step if user wants it; no repeat bugreport needed now.

## 6. Sources
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/hci.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/zephyr/hci.h
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/host.c
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/att_hid.c
- https://developer.android.com/reference/android/bluetooth/le/AdvertiseData.Builder
- https://developer.android.com/reference/android/bluetooth/le/BluetoothLeAdvertiser
- https://developer.android.com/reference/android/bluetooth/BluetoothGattServer
- https://android.googlesource.com/platform/packages/modules/Bluetooth/+/refs/heads/main/framework/java/android/bluetooth/le/AdvertiseData.java
- https://android.googlesource.com/platform/packages/apps/Bluetooth/+/master/src/com/android/bluetooth/gatt/AdvertiseHelper.java
- https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Assigned_Numbers/out/en/Assigned_Numbers.pdf (Appearance table)
- https://github.com/bluez/bluez/blob/master/doc/org.bluez.LEAdvertisement.rst
- https://bluez.readthedocs.io/en/latest/gatt-api/
- https://learn.microsoft.com/en-us/windows/apps/develop/devices-sensors/gatt-server
- https://learn.microsoft.com/en-us/uwp/api/windows.devices.bluetooth.genericattributeprofile.gattserviceprovideradvertisingparameters.servicedata
