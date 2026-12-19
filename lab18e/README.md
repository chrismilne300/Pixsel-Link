# Lab18E — Alternative Android Classic HID profiles
19 December 2026 | Parent Lab18D f3d88c7663a3348e2b35b8e832bea17e56160cfe

## Disposition
User wants wireless phone-to-Nomad, no laptop bridge, no cables, root, firmware flash, hardware modification or speculative app changes. Source review shows mouse/keyboard/combo profiles use the same SDP registration pathway as gamepad; no supported change of the Bluetooth adapter's major class was identified. Do not build a speculative APK or ask for repeated bug reports. No new hardware test performed. Existing Lab18A–D, phone, adapter, firmware, ROM and bonds preserved.

## 1. Profile registration vs actual radio class
Official Android BluetoothHidDevice API defines gamepad subclass 0x02, keyboard 0x40, mouse 0x80, combo 0xC0. These are one-byte SDP subclass values, not the 24-bit local controller Class of Device. Android's current public BluetoothHidDeviceAppSdpSettings exposes a descriptor and SDP subclass, not local CoD configuration.
- AOSP btif_hd.cc pinned db88f358a32fc583ee907eea9d8b87d738badb63, blob 742e9fd87e300c6f05027445d56e0eabe25779cb: register_app copies subclass into app_info alongside descriptor; no class setter found in this function. The constants COD_HID_KEYBOARD/POINTING/COMBO/MAJOR do not demonstrate setting the local class.
- Source cross-check of LineageOS lineage-23.0 (AOSP-derived; NOT the exact installed Pixel build) follows the chain:
  - system/btif/src/btif_hd.cc blob d2a93a3405cb2b6f3c3a272d36e3427be9833373 lines 407–445 copies subclass and disables HID host; 171–179 registers HID device.
  - system/bta/hd/bta_hd_api.cc blob 336c24ec2c5aa79b314ce1534f559ca134294980 lines 106–131 forwards subclass.
  - system/bta/hd/bta_hd_act.cc blob daba90fd461566fd908d7b7f995b4696389254b5 lines 170–223 validates descriptor and calls HID_DevAddRecord, adds HID service UUID and enables incoming policy.
  - system/stack/hid/hidd_api.cc blob 58d9bdc07ac59625efaa4b8e1dcdf7ab40c8a2bb lines 231,247–248 writes subclass to SDP ATTR_ID_HID_DEVICE_SUBCLASS. Registration is not a CoD write.
  - system/bta/dm/bta_dm_api.cc blob 89ce30b5bc6a88c7ed57462cbbd6c422c81ce224 lines 52–56 registers EIR update callback; bta_dm_act.cc blob ddc481171f0a806fba7906b023c639b0ab8222eb lines 1352–1369 updates service UUIDs in extended inquiry response, not major class.
  - bta_dm_act.cc 232–250 sets device class from btif_dm_get_local_class_of_device on startup. system/btif/src/btif_dm.cc blob e10606b9dd58f9af1da8413863d06d34e9f8574a lines 2726–2843 reads bluetooth.device.class_of_device, with example 90,2,12; adjusts service bit for LE Audio, not HID major class. Official AOSP main btif_dm.cc corroborates separate system property pathway.
Lab18C actual filtered HCI confirms class 0x5A420C at startup and no later write in that capture. Even the AOSP example's major class 2 with LE Audio bit set is consistent with measured middle byte 0x42; this is a consistency check, not proof of exact source or property values on Pixel. No evidence of a stock SDK setter changing major class on profile registration. No privileged API or property modification attempted.

## 2. BlueRetro unchanged filter
Exact ddfc31b hci.c blob 4e2f39be7dc66f765315b9375831afd893189dc8 sets class mask 0x001F00 and required 0x000500 in BOTH inquiry and incoming connection filters (47–60). All call sites of bt_hci_cmd_set_event_filter: initialization clear at 170, inquiry and connection setters 187–188; no profile-specific runtime route in reviewed file. Host-initiated discovery also uses class filter, so merely reversing pairing initiation is not a supported workaround. Observed phone class 0x5A420C masks to 0x000200.

Offline arithmetic: verify_class_mask.py checks all 524288 combinations of bits outside the mask with major Phone, all 32 major values, and hypothetical minor-byte replacement by the four public SDP subclasses. All Phone variants excluded; only major Peripheral eligible. Hypothetical replacement is deliberately *not* a claim that Android changes its minor byte. This is a mask model, not live controller testing.

## 3. Community source
Read-only spot check of 8BitGeistLLC/BlueRetro master hci.c Git blob 5c879b4e1b431385916f2a2bbe1d6289d7bc5ee0 shows same major-class masks and BLE Appearance gate. This one fork does not offer a solution; not an exhaustive ecosystem survey. No downloaded firmware run or proposed installation. Official upstream archived; source is still available.

## 4. Next decision
Direct stock Pixel plus unchanged BlueRetro has two confirmed source/API constraints: separate Classic device-class mismatch (Lab18C) and missing public BLE appearance field (Lab18D). Lab18E rules out a *source-supported* reason to expect mouse/keyboard/combo profiles alone to solve it. Exact Pixel OS/HID runtime behaviour for other profiles not measured; if user wants a last bounded check use an existing already-trusted mouse app and an independent Classic scanner on a spare device to observe class before/after registration. The scanner is diagnostic only, not a bridge. No new APK/bugreport needed unless independent observation indicates a change or link succeeds. No repeated pairing, bond removal or firmware writes. 
If the user agrees, next source-only research may inspect an opt-in BlueRetro policy supporting genuine registered Android HID devices, with safety/identity gating, without building or deploying firmware. This is not an approved device modification and would eventually require a separate explicit decision before flashing. Otherwise preserve wireless goal and stop rather than promise a phone-only solution with current constraints. USB and laptop alternatives are declined.

## Sources
- https://developer.android.com/reference/android/bluetooth/BluetoothHidDevice
- https://developer.android.com/reference/android/bluetooth/BluetoothHidDeviceAppSdpSettings
- https://android.googlesource.com/platform/packages/modules/Bluetooth/+/db88f358a32fc583ee907eea9d8b87d738badb63/system/btif/src/btif_hd.cc
- https://android.googlesource.com/platform/packages/modules/Bluetooth/+/refs/heads/main/system/btif/src/btif_dm.cc
- https://github.com/LineageOS/android_packages_modules_Bluetooth/tree/lineage-23.0/system
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/hci.c
- https://github.com/8BitGeistLLC/BlueRetro/blob/master/main/bluetooth/hci.c

Reproduce arithmetic: python3 lab18e/verify_class_mask.py. No device access.
