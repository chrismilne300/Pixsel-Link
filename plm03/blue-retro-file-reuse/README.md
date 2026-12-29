# PLM03: exact BlueRetro file transfer audit and RAM-only mailbox

Baseline PLM02 `6948f5fa6958e0a21834911418c9de20e7eacd8f`. No stock source modified, device accessed, or firmware flashed. Upstream exact ref `ddfc31be1fa14a53bfea5b0afd38305c12d5724d` matches reported v25.07-beta-24-gddfc31b suffix (not proof of physical binary, PCB or vendor modifications).

**Do not send test data/format/write stock memory-card, OTA, config or filesystem characteristics.** A new private endpoint/lease must be validated first. This branch is an offline C semantics model, no ATT handler or wire spec.

## Firmware evidence (actual source retrieved)

Exact [upstream commit](https://github.com/darthcloud/BlueRetro/commit/ddfc31be1fa14a53bfea5b0afd38305c12d5724d), path and Git blob SHA:

- main/bluetooth/att_cfg.c: `700ed484d6f0b809c664b8b3e8bd8a88a84283c9`
- main/bluetooth/att.c: `1aad82b42bc0e5e0887ae3d9e3b60b7a55f041b6`
- main/adapter/memory_card.c: `d0509c4ee90b4de367b80a7d2acba04d915a1238`
- main/adapter/memory_card.h: `0acbfea9a8cd34576dd3115a373f97d4ad20c6f7`
- main/bluetooth/host.c: `89b69922b0f0b884515c6c9c1a625b5c83b72d19`
- main/bluetooth/hci.c: `4e2f39be7dc66f765315b9375831afd893189dc8`
- main/main.c: `041d4f80e300b42aeb337e78f2fef77818560e0c`
- main/CMakeLists.txt: `9133784b5fc2dab43735e351d3a2c330c79ca102`

Stock service UUID `56830f56-5180-fab0-314b-2fa176799a00`. Discovery-only facts (not a write guide):

| UUID suffix | Value handle | Purpose |
|---|---|---|
|a07|0x004e|Config/commands|
|a08|0x0050|Firmware OTA data|
|a0a|0x0054|Memory cursor write|
|a0b|0x0056|Memory data read/write|
|a0c|0x0058|Address query|

- att_cfg.c 46–95,155–191 defines handles, global MTU/cursor, derived characteristic UUIDs. Table is unconditional in source; runtime readiness and allocation remain unproven.
- 282–299: memory-card reads cap to MTU-2 and align to 4 bytes (if capped), stop at 4KiB boundary; read advances global cursor and calls mc_read.
- 698–758: writes can update config, OTA flash or memory card. Memory data write increments offset by length.
- 759–794: Prepare Write applies data immediately, not a deferred transaction; execute true can trigger config update, cancel has no rollback. Do not reuse this semantic.
- memory_card.c 157–178: raw copies assume requests do not cross 4KiB blocks. Stock 32 x 4KiB shared heap blocks back persistent saves/debug. Reusing this buffer would overwrite saves or debug data.
- main.c 113–129 allocates before host init, restores after wired init; discovery is not runtime readiness.
- host.c 339–354: unknown-to-controller-table ATT routed to config interface; HID ATT separate.
- hci.c 1420–1426 Classic controller connect disables config ads; 1459–1489 re-enables on last disconnect. Concurrent native control/file mode is not established.

## Web implementation

Source default ref fetched (not asserted contemporaneous with beta), [repository](https://github.com/darthcloud/BlueRetroWebCfg). Blob pins:
- utils/constants.js `b042a3f3d78c279da6b8f615b503da210dd9cee6`: UUIDs, 4096 block, 32KiB pak, 128KiB VMU, 244 byte chunk cap.
- utils/n64WriteRecursive.js `c0cac386bb1d8f4e850050b81cbfce53879168f1`: wait each write; increment offset after promise resolves, cap to block and 244 byte chunk. Routine expects fixed-size pak; not arbitrary-length safe.
- utils/n64ReadFileRecursive.js `0776b56b600c281e1ed239ac8167bf04d2c558f8`: repeated reads until pak size, no independent checksum.
- utils/n64WriteFile.js `1040a9c028d4251c1a6c6e3c6421d8287224e7a6`: select bank by offset, stream, reset cursor.
- utils/n64ReadFile.js `ed7a783bd3d73b6856a5e6f6191f25449b677852`: same control writes (not read-only in strict ATT sense).
- utils/otaWriteFirmware.js `a26bbc2794228c6ce7d5fb201c2891dde3664fb9`: command start/data/end/abort and flash route excluded.

## Reuse versus new code

All lines of mailbox.c/.h and test_mailbox.c are original C. This checkpoint reuses **design only**, no copied upstream code, and no actual ATT routines called. Same central role, separate control/data, offset-sequential transfer, acknowledged write, 244 logical-byte cap, bounded 4KiB staging. New explicit offset per call, CRC32, lease, idempotent duplicate handling and terminal receipt. Raw chunk cap uses ATT MTU-3: if headers go in characteristic data, subtract their size; this is not on-air frame budget. 4096 bytes fits 3584-byte photo but format not allocated. CRC32 detects accidental corruption, not authentication.

Planned genuine code reuse: retain stock att.c unchanged (16–41 bt_att_cmd and error response; 51–57 MTU response; 127–142 normal write ACK helpers; direct bt_att_cmd for read response). Reuse same serialized BT task's existing packet buffer and queue, no wired ISR calls. Keep existing att_cfg.c handlers untouched. Introduce separately compiled flag-off-by-default module in main/CMakeLists and pre-dispatch before config call at host.c:339–342. Disabled builds call original only; enabled dispatcher must validate true config ACL handle, exclusive authorized session, packet lengths and MTU. Independent private UUID and handles beyond 0x58, no reservation yet. Broad service range discovery returns stock first then private on subsequent request; replies for private region only. All unclaimed requests fall through to stock; private prepare must reject, and private execute/cancel must not reach stock config-update side effects. Do not mix pending stock writes with private session. Disconnect/owner/time expiry must revoke before native routing restored. Full dispatcher implementation, lifecycle integration, discovery interoperability, RAM/IRAM budgets and physical validation required. No change to old GATT handlers, controller paths or stock save storage in this branch.

Model never calls mc_write/mc_read/config_update/esp_ota/NVS/filesystem/GPIO. Only CRC-verified READY bytes exposed. Receipt/revoke clears RAM. One event per lease; trusted integration MUST serialize calls, generate fresh lease IDs NEVER reused (model has no replay protection if same ID reused after revoke), revoke on owner or connection changes, verify receipt against actual console delivery. No persistence/durable restart or real GATT/wire. Host-only, no proof native firmware regressions resolved.

## Evidence

Run bash run_tests.sh. C11 warnings-as-errors, ASan/UBSan. Local ASan+UBSan PASS with detect_leaks=0 (environment ptrace prevents LeakSanitizer; model has no dynamic allocation).
- All lengths 1–4096 at six MTUs (23,24,64,185,247,517): 24576 transfers + 4 approval gates.
- 1083614 chunks with duplicate replay, conflict, wrong owner/event, no precommit visibility, exact readback.
- Extra range/overflow/CRC/grant/revoke tests; host static state 4120 bytes.
