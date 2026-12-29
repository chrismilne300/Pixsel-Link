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
