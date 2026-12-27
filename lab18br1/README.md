# Lab18BR1 — BlueRetro bounded discovery and preservation gate

2026-12-27. Parent Lab18I/J/K; sibling Android Lab18M/N diagnostics. Repository branch separate from Android. No flash, no configuration reset, no pairing, no radio contact. Upstream Apache-2.0 reference ddfc31be1fa14a53bfea5b0afd38305c12d5724d (exact source preimages). Retain all upstream copyright and license terms. This is an incremental development patch only, not a flashable device firmware.

## Recovered evidence and protected baseline

- Chris's official OTA screenshot identifies HW1 Genesis v25.07-beta-24-gddfc31b. Earlier debug also said dirty. Exact installed vendor binary and physical board/USB accessibility not recovered. Lab18K official container built upstream, patched-disabled and observer-enabled; application sizes 603,552 / 603,552 / 604,160 bytes. Partition hash matched; app/bootloader hashes differed, not a verified binary equivalent. Old v25.04 HW1 recovery archive verified structurally, not the exact installed beta or proven rollback.
- Pixel Lab18L physical PASS: both private and HID GATT registered and connectable ad callback success. Lab18M adds a neutral profile; independent Windows scan not yet reported. Stage 09 was only a proposed discovery candidate marker. Lab18L/M/N are deliberately distinct diagnostics and must not cause adapter pairing.
- Existing Elves 2 controller, Mega Drive mouse/controller mapping, D-pad, all native HID/controller families, remembered bonds, configuration/OTA and wired port behavior are protected. Host-only tests and source inspection do not prove hardware regression equivalence.

## Implemented in actual upstream source (default off)

Apply original Lab18J patch followed by this incremental patch (three post-Lab18J exact git blob preimages checked). Existing CMake and Kconfig observer option stays default n. Passive observer recognizes additional distinct stage/event classes; logs each class at most once per boot, no addresses or credentials. No radio operations, no scan changes, no allocation, no pairing or data delivery; original host receive dispatch continues. No hci.c, smp.c, att*.c, storage, wired, or mapping changes. Removing guarded observer code from host.c gives the exact original upstream bytes. No new runtime arming command or hidden control interface.

| Marker | HIDS | legacy event type | Meaning |
|---|---|---|---|
|18 08|absent|2 or 3|neutral advertisement|
|18 09|present|0|future candidate hint only|
|18 0A|present|0|Lab18L diagnostic|
|18 0B|present|0|Lab18M profile diagnostic|
|18 0C|absent|2 or 3|PC-only scanner diagnostic|
|18 0D|absent|0|PC-private diagnostic|
|18 0E|present|0|PC joint diagnostic|

All require exact 128-bit private service-data UUID and length, bounded 31-byte legacy AD, no Appearance or manufacturer field; malformed entire H4 report envelopes return nothing. Diagnostics remain observations only; native paths continue unmodified. No independent RF reception claimed until a physical remote scanner reports these markers. The source cannot suppress a native decision made independently of this observer.

## Host-only one-shot window (not built into adapter)

discovery_window.c is a model for later eligibility review, not an operational connector. Explicit owner action, exact selected address type/address, 15-second monotonic lease, one candidate only, original inquiry active, no native candidate, no known bond and slot available. Accepts only exact 09 HIDS hint in a single complete legacy H4 report; 08 and 0A–0E rejected, multi-report frames conservatively ignored, timeout/clock reversal disarm. Public address and marker are NOT authentication. Returns an eligible observational hint; it has no radio/HCI command calls and must not be used to bypass security/ownership gates.

## Critical native route blockers (exact reviewed source)

1. main/bluetooth/hci.c blob 4e2f39be7dc66f765315b9375831afd893189dc8: LE advertising handler considers first legacy report, known LTK/directed advertisement, GAP HID Appearance and native manufacturer's conditions. UUID alone is not admitted. Native normal discovery has automatic inquiry; inquiry state is not explicit opt-in. Native connection claims/reset controller slot, disables scan and advertisement, then starts SMP/known-key encryption. No path for private GATT discovery before/alongside HID is established.
2. main/bluetooth/smp.c blob 8fc435d25303e0dda7a75863d9aa29f91b4b6435: legacy no-I/O bonding (Just Works) and code explicitly omits remote-confirm validation. ENCRYPT_CHANGE success is not proof of MITM protection or app authorization. Native pairing accepts distribution keys and writes stored keys. Do not enable a public-marker connection or reuse this path for authenticated app data until reviewed and separately qualified. No modification here.
3. main/bluetooth/host.c blob 89b69922b0f0b884515c6c9c1a625b5c83b72d19: cyclical 16-entry LE key store can evict older entries; native encryption failure clears matching key. Native controller slots are reset with adapter mapping buffer changes. Do not create a new phone bond through this path without separate ephemeral test state or independently verified free-key-slot policy; do not erase current bonds. Address selection alone cannot prevent spoofing or handle privacy rotation.
4. main/bluetooth/att_hid.c blob afc679ea2cdab1cda6fb16dba4c9b7ff6de6a416: native client discovers HID by standard services/characteristic/report map/report reference/CCC and then native controller init. It does not implement an application private-service client; ATT helpers currently read-type with 16-bit UUID. Native parser and response/error sequencing require dedicated bounded validation before arbitrary new profiles are trusted. Existing ACL dispatch uses shared fragment and config state; do not route a private phone connection through the generic config fallback or existing OTA service.
5. Alternative future peripheral route would need separate, authenticated, owner-gated service, separate link/transaction ownership and explicit wire bridge, never piggyback existing global config handle state. Protocol Lab23 / Lab31 application transport is tracked by master; this diagnostic does not replace it.

## Verification and reproduction

Local host checks: exact post-Lab18J git blob preimages, incremental patch check, clean application/reverse check; 9 observer unittest groups and 7 window groups PASS. Observer complete 256 marker x 256 event x 2 HIDS matrix = 131,072 cases; all 7 classes and 144 per-class single-bit mutations (1,008 total); 294 two-marker/multi-report permutations plus truncations, malformed bounds, no impersonation and exact host-disabled projection checks. Window verifies owner/native inquiry/bond/slot matrix (32 cases), 7 class markers, lease boundaries, address matching and ambiguous report rejection. Synthetic host inputs; no RF/hardware claims. CI builds default-off and passive-on target variants using same pinned upstream ref and official container, original Lab18J host tests before incremental patch, actual ESP32 compilation, map-symbol guards, image size and hashes. CI never includes flashable binary artifact; evidence only. Host-only window must be absent in both target map variants.

Reproduce on fresh exact upstream checkout:
- Preserve an untouched copy of main/bluetooth/host.c and set BLUERETRO_ORIGINAL_HOST to its absolute path.
- python3 lab18j/verify_apply.py /path/to/BlueRetro; apply original patch; run original observer test before incremental.
- python3 lab18br1/verify_apply.py /path/to/BlueRetro; apply incremental patch using git apply.
- BLUERETRO_TREE=/path/to/BlueRetro BLUERETRO_ORIGINAL_HOST=/path/to/original-host.c python3 lab18br1/test_observer_v2.py
- BLUERETRO_TREE=/path/to/BlueRetro python3 lab18br1/test_window.py

## Before any installation

1. Confirm specific adapter physical model, accessible external USB or serial read-only path, vendor exact beta/recovery availability. No disassembly/soldering without Chris's separate approval. Full dumps can contain secret Bluetooth keys; keep private and local. No public sharing.
2. Independently verify compatible original image, installed partition layout and restore procedure preserving all settings/bonds; older release alone and stock factory-reset are not proof. No OTA, reset, erase, bootloader/partition writes. A CI build is not authorization to deploy. 
3. First independent Windows/phone passive scan; then PC-only private readback, controlled neutral HID, and app authorization. Test failure must fail closed/no connection. No user hardware experiment using adapter until all gates satisfied.
4. Before candidate connection, qualify native SMP peer-confirm and pairing ownership, no key eviction, handle and timeout lifecycle; then standard secure pairing, profile validation, CCC and benign controller symbols. Compare stock and patched hardware Elves 2, mouse, mappings, native family behavior, reconnect/config/OTA, wired output and input timing. Keep original firmware protected.
