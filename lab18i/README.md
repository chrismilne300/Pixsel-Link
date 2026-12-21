# Lab18I — explicit opt-in discovery feasibility
21 December 2026. Parent Lab18H physical Pixel 7 results. No firmware change, build, flash, new APK or radio operation.

## New evidence since Lab18H
- Lab18G: private GATT and HIDS 0x1812 local registration succeeded separately on physical Pixel 7 API 37. Lab18H: local nonconnectable advertisement start callback succeeded. Neither demonstrated remote reception, joint registration/advertising, pairing or HOGP.
- Retrieved exact upstream `main/bluetooth/hci.c` at `ddfc31b` (blob `4e2f39be7dc66f765315b9375831afd893189dc8`) and archived master (blob `9217881bb90e996ba0ada7b1ef9bdbc8c4a981ed`). Both retain the initial GAP Appearance condition and do not accept a HID UUID list alone. Archived master adds an additional vendor-ID check to its manufacturer-specific path; therefore the older Lab18F manufacturer predicate must not be generalized to master. Neither vendor path is a Pixsel identity. Prior dirty hardware build not recovered/identified exactly; no claim that either source is its precise firmware.
- ddfc31b `bt_hci_start_inquiry()` sets `inquiry_state=1` and active scan; stop clears state and uses passive scan. Auto inquiry may set the state, so inquiry alone is NOT an explicit owner opt-in.

## Proposed interoperability route (requires separate Chris approval before firmware integration)
An owner-controlled, temporary Pixsel pairing window, disabled by default and separate from normal automatic inquiry. Use a genuine connectable advertisement carrying HIDS UUID 0x1812 and a private Pixsel discovery marker. Legacy advertisement budget: 3 flags bytes + 4 HID UUID-list bytes + 20 bytes 128-bit service data = 27 bytes (31 max); the marker differs from Lab18H's nonconnectable diagnostic in version byte 09. The phone must actually register genuine HIDS and matching private service before advertising this future packet. No manufacturer's identity, impersonation, privileged Android APIs, or hidden Bluetooth operations. The marker is public, not proof of authenticity or a security credential.

The host-only C reference function `pixsel_candidate` is an eligibility predicate, NOT a BlueRetro patch. Requires all of: explicit arm, inquiry, free slot, ADV_IND, bounded 31-byte legacy payload, valid HID UUID list and exact 128-bit Pixsel service data. It rejects Appearance/manufacturer AD types to leave native paths alone; rejects malformed field lengths and duplicate private markers. No link creation, credentials or radio calls. Future integration must check HCI report extent, per-report event type/address, bounded lengths and queue ownership before use; retain native known-bond/Appearance/vendor behavior and apply extension only for otherwise rejected devices, with no normal automatic acceptance. Source locations to investigate: `BT_HCI_EVT_LE_ADVERTISING_REPORT`, `bt_hci_start_inquiry`, `bt_hci_stop_inquiry`; existing `connect` path handles allocation and connection. No actual integration point or new state lifetime has been qualified. Reject stale/unarmed requests, expire/disarm after one candidate or time window, and avoid background scanning changes. Existing parser untouched and not validated by this prototype.

## Verification
`python3 lab18i/test_discovery.py` compiles the isolated C predicate with host cc warnings-as-errors and runs eight unittest groups. PASS: 2,048 event/arm/inquiry/free-slot combinations, six field permutations, 27 truncations, 144 single-bit marker mutations, 19 negative fixtures, packet budget, partial UUID-list positive, null pointer. No actual ESP32 build, firmware execution, Android implementation or radio observation. These counts are deterministic input assertions, not production safety proof.

## Required subsequent gates
1. Owner decision on a source-only BlueRetro interoperability fork. Identify exact adapter firmware/hardware revision and maintain backup/recovery plan before any separate deployment decision. Existing Elves 2 functionality preserved. No flash or OTA here.
2. Build genuine Android HOGP service: report map/ID and characteristic values, encrypted access, valid report reference, CCC, control point, lifecycle, real private service, sequential callbacks; verify simultaneous registration and connectable advertisement on physical phone. Do not call a service a working controller before this.
3. Observe advertisement on independent scanner (actual fields/event); then test temporary opt-in adapter discovery, normal secure pairing and encryption, validated service/descriptor discovery and CCC subscription. The marker is only a candidate hint. Ensure failure does not affect existing controller bonds; verify native behavior before introducing any management of newly created bonds.
4. Send multiple neutral reports and then a known benign controller symbol, verify it at unchanged Lab17 receiver. No photo transport or arbitrary input until this passes. No requirement to repeat Lab18G/H.

## References
- https://github.com/darthcloud/BlueRetro/blob/ddfc31b/main/bluetooth/hci.c
- https://github.com/darthcloud/BlueRetro/blob/master/main/bluetooth/hci.c
- https://developer.android.com/reference/android/bluetooth/le/AdvertiseData.Builder
- Lab18D/F/G/H Git branches and Lab18H user hardware log.
