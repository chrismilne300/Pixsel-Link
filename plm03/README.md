# PLM03 — stock BLE reuse investigation (master checkpoint)

Base: PLM02 6948f5fa6958e0a21834911418c9de20e7eacd8f. No production paths changed.
User's adapter screenshot v25.07-beta-24-gddfc31b, MD-GEN, updater reports HW2 false. Hardware model/rollback binary not confirmed. Do not flash.

## Direction
Phone as BLE client to BlueRetro's existing configuration role, not HID emulation. Preserve current controllers, mouse, mappings, pairing keys, config, storage, OTA and native timing. Keep new path disabled by default. A separate RAM-only mailbox is preferable to using memory card or firmware flash. Verify original stock availability by read-only service discovery before any write. Stock memory-card data reads advance a global cursor; do not read them for the probe. Avoid stock command, config, memory-card and OTA writes.

References:
- https://github.com/darthcloud/BlueRetro/tree/ddfc31be
- https://github.com/darthcloud/BlueRetroWebCfg
- https://blueretro.io/n64_ctrlpak.html
- https://github.com/darthcloud/BlueRetro/issues/1336 (general file upload requested, not shipped proof)
- https://github.com/hudsonbrendon/blueretro-ble/tree/0910e253e53fcb6f2f2c6299e3364e87fa055158 (independent BLE transfer precedent)
- https://github.com/danfayal/GenesisESP_Modem (serial text precedent, not a BlueRetro file solution)

## Master compatibility bridge
An additive host-only experiment reuses the unchanged PLM02 reverse Mailbox/Receiver and its existing 500-byte UTF-8 limit. It proves binary payloads (including the 3584-byte photo-sized payload) can transit that abstraction without changing message semantics. 282 binary bytes per envelope, max 471 bytes ASCII, maximum 4096 bytes / 15 messages. SHA256 and strict canonical base64 detect damaged or mismatched transfers. Caller supplies trusted manifest and event range; this is not authentication. The model publishes only one complete verified file in a dictionary; this is not persistent storage, actual BLE or a console runtime. No journal recycling, no wire opcode assignment, no throughput claim. A future direct binary carrier should avoid base64 overhead.
11 test groups include boundary lengths, all byte values, repeated disconnect after commit before receipt, independent chunk corruption / every bit flip of a 256-byte envelope, missing/swapped packets, replay/overwrite protection, and 4096-byte bound; original PLM02 tests run unchanged in CI.

## Acceptance gates
1. Read-only discovery on exact target, no controller connected during config session. Record characteristic metadata, app/HW version; no reads with side effects.
2. Separate optional RAM-only BLE endpoint, prove no change to stock storage or OTA routes; authenticate/authorize explicitly, bounded length/offset, no dynamic timing burden in controller hot path.
3. Compile exact MD-GEN firmware candidate; test unchanged firmware when new feature disabled and stock pad/mouse behavior in both modes. Physical electrical and timing checks before private port route; prior result requires native ownership separation.
4. Get verified exact rollback image and recovery method before any optional hardware flash. Physical pairing and game tests are separate from host CI.

## Combined host test
Pinned specialist C mailbox c93f47424b1556d8c332feaebb1c57159fa77552 (unchanged C/header blobs aa2d3975ad046a861e7d0106a3fbf62efe191b9f / 4ee41c9aaee5b8e9c890763ab7440305414eeedb). Cross-model harness calls real C functions through ctypes, then unchanged PLM02 Python receiver and binary compatibility layer. 20 transfers / 128 messages / 32984 original payload bytes, 4 modeled MTUs (23,64,247,517), 1,282,283,3584,4096-byte lengths, duplicate writes and simulated receiver reconnect; C receipt only after trusted host confirms reconstructed file and clears staging. No actual BLE, UART, hardware timing or persistent storage. Receipt trusts caller; no remote receipt proven.

## Specialist checkpoints
- [BlueRetro file reuse](https://github.com/chrismilne300/Pixsel-Link/tree/c93f47424b1556d8c332feaebb1c57159fa77552/plm03/blue-retro-file-reuse): upstream ddfc31be1fa14a53bfea5b0afd38305c12d5724d. Stock ATT helpers/offset approach identified; new standalone C model, no stock runtime code copied yet. RAM-only, disabled-by-default integration proposed. Logical MTU chunk budget excludes future headers. CI 52564519744: 24576 transfers + 4 gates, 1083614 chunks.
- [Read-only BLE probe](https://github.com/chrismilne300/Pixsel-Link/tree/cc142a2be398c7563d7556451b019104ff626327/plm03/read-only-ble): stock device-name filter and UUIDs, metadata and two direct identity reads only, 22 mock tests CI 52564535938, no physical proof.
- [Console UART model](https://github.com/chrismilne300/Pixsel-Link/tree/ee21ef4083e1f4be5c9e26152330c70ba860fae3/plm03/uart-model): 430 scenarios, 718 modeled request/reply slots, 103 endpoint reports, host and m68000 CI 52564447743. Console-to-mock endpoint transport, not reverse handoff or physical UART. Existing ownership gate unchanged.
