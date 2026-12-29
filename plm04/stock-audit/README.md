# PLM04 — independent stock preservation and recovery audit

Source/build investigation only: no physical access, firmware flash, OTA, config write or reset. No flashable image supplied.

## Baseline, not a device backup

The adapter screen reported MD-GEN, v25.07-beta-24-gddfc31b, HW2 flags false. Matching [upstream source ddfc31be1fa14a53bfea5b0afd38305c12d5724d](https://github.com/darthcloud/BlueRetro/commit/ddfc31be1fa14a53bfea5b0afd38305c12d5724d), 2025-06-26, "Add Switch 2 joysticks calibration support", is a likely source base; the suffix does not prove the installed binary is a stock build or establish bootloader, flash contents, board wiring or recovery method.

The [upstream build workflow](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/.github/workflows/build.yml) uses recursive submodules, full git history, ghcr.io/darthcloud/idf-blueretro:v5.5.0_2024-12-02, version.txt from git describe, configs/hw1/genesis, BR_HW=_hw1, BR_SYS=_genesis. HW1/genesis sets CONFIG_BLUERETRO_HW2=n and CONFIG_BLUERETRO_SYSTEM_GENESIS=y. sdkconfig.defaults fixes 4 MiB flash, dual-mode Bluetooth, 240 MHz, single-core FreeRTOS (other CPU managed by bare-metal wired layer), size optimization. This is a source-supported research target profile, not proof of hardware revision.

Prior [Lab18K](https://github.com/chrismilne300/Pixsel-Link/blob/056dd2900a0862038617be4596e17a4ab8808af2/lab18k/Build_Results.md), [CI 50837263523](https://github.com/chrismilne300/Pixsel-Link/actions/runs/50837263523), compiled genuine upstream and patched-disabled: app 603,552 B, IRAM 125,271 B, static DRAM 55,516 B. Observer app 604,160 B, same IRAM/DRAM. App and bootloader hashes differed in disabled build, cause unverified. Equal size is not binary equivalence. IRAM headroom only 5,801 B; DRAM map headroom is not runtime heap. The 4,120-byte PLM03 RAM model needs actual enabled-target measurement; avoid extra IRAM unnecessarily.

## Exact stock invariants

All paths relative to the pinned upstream commit. The manifest pins 30 Git blobs. Local connector-materialized files matched all 30 IDs exactly, including three config files without final line breaks.

| Area | Source lines | Required invariant |
|---|---|---|
| Native Bluetooth dispatch | main/bluetooth/host.c:312–359 | Keep ACL fragment handling, native device lookup, native ATT HID, LE SIG, SMP and BR SIG. Config ATT reached with NULL native device; NULL alone is not authenticated and not proof of config ACL identity. |
| Stock GATT | main/bluetooth/att_cfg.c:45–85, 542–596 | Existing service UUID/properties/handles up to 0x0058 unchanged; private service distinct, absent feature-off. |
| Pair/reconnect | main/bluetooth/hci.c:1420–1426, 1459–1483; host.c:98–170, 584–585, 611–698; smp.c:235–249 | Native connection disables config advertising, last native disconnect can resume it. Pairing/identity/keys unchanged. Hidden advertising does not imply an existing config link cannot persist. |
| Mega Mouse | main/adapter/wired/genesis.c:234–265, 376–449, 472–493; main/wired/sega_io.c:308–322, 497–511, 661–675 | Retain native button/relative axis accumulation and serial nibble output. Private transfer must not use native wire pins or change attachment mode. |
| Config | main/main.c:32–80, 92–135; main/adapter/config.c:389–412, 445–480 | Stock boot/config loading, game configs, reset-on-mode-change unchanged. No private path config_update(). |
| Memory cards | main/bluetooth/att_cfg.c:744–751, 774–777; main/adapter/memory_card.c:132–191 | Global cursor, shared card RAM and persistent save behavior remain. Existing MC APIs assume within-block accesses; never reuse live MC buffers or handles for this project. |
| OTA | main/bluetooth/att_cfg.c:464–488, 505–510, 740–743, 770–773 | Original esp_ota_* start/write/end/abort and boot partition selection unchanged; no private path reaches them. |
| Long writes | main/bluetooth/att_cfg.c:759–792 | Stock prepare mutates immediately. Execute is handle-less and can save config. Private regular writes only, no prepared writes, no claim that malformed clients cannot separately issue stock EXEC. |

Additional stock discovery: hci.c:818–849 advertises name and scan-response UUID unlike actual ATT service UUID bytes. Existing browser probe uses name-prefix; private service must be discovered using metadata. Stock config service has global MTU/cursors and direct config commands, not secure authorization. Private endpoint must bind known config ACL identity and independent physical/local approval; fail closed on owner/pairing activity, disconnect, expiry or ambiguity. Client self-assertion or integrity CRC is not authentication.

## Candidate review

The initial PLM04 firmware specialist upstream.patch applies cleanly at the pinned source. Independent verifier observed exactly 30 added lines, no deletions, in host.c, hci.c, main/CMakeLists.txt. Removing guarded blocks and default-OFF CMake option yields every original nonblank line. All 27 other pinned files byte-identical. No att_cfg.c, controller, OTA, config, memory card, or pairing source changes.

The enabled hook checks device-found flag, matching config ACL handle and packet length. HCI LE/BR connection and disconnect events revoke state. No production arm provider: default-denied private write path, metadata only even feature-on. This is a positive safety property, but not yet a working phone transfer. Existing stock execute-write handler can be reached separately after a rejected private prepare; do not claim arbitrary hostile/malformed-client persistence safety or use long writes. Actual browser continuation discovery, session authorization, ownership and runtime heap remain unproven. The source test is not compiled-code or functionality equivalence.

## Recovery prerequisites (all device-specific entries OPEN)

The pinned [partition table](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/partitions.csv) declares 4 MiB: NVS 0x9000–0xCFFF, OTA metadata 0xD000–0xEFFF, PHY 0xF000–0xFFFF, factory 0x10000–0x10FFFF, ota_0 0x110000–0x20FFFF, ota_1 0x210000–0x30FFFF, SPIFFS 0x310000–0x3FFFFF. This map is source-derived, not verified on the adapter.

Before proposing any physical flash:
1. Confirm vendor/model, HW1/HW2, board revision, flash chip size, voltage, documented reset/boot and vendor recovery path. Never infer pinout from name alone.
2. Obtain legitimate exact OEM recovery image/instructions or verified read-only full flash backup with repeat hash agreement. Confirm boot chain, app slot, partition layout, device security/encryption restrictions through supported read-only inspection. Do not bypass security restrictions.
3. Preserve pairing keys, identity, configs including game-specific mappings, memory-card data, NVS/PHY, bootloader/partition and OTA metadata. fs.h names linkkeys.bin, le_linkkeys.bin, bdaddr.bin, config.bin, mc.bin, bitstream.bit; game configs can also be present. Store backups privately/encrypted, never publish pairing keys or full device image. Never restore another adapter's unique data.
4. Verify recovery on non-production spare first. OTA boot success does not prove a functionally correct image: main/main.c marks pending image valid after limited initialization checks, not wired timing or controller tests. Factory reset can delete pairing/config files and erase OTA metadata (manager.c:527–538; fs.c:35–50). Startup can format SPIFFS on mount failure and erase NVS on NO_FREE_PAGES (fs.c:15–20; main.c:90–96).
5. Stable power, separate approval, spare-only physical qualification. Check boot/cold boot, native controller reconnect/mappings, Mega Mouse, multi-controller, config operations, OTA restore. Test private-mode exclusive owner, expiry, disconnect/revoke, and return to native mode. No production flash until verified.

## Reproduce

Run `python3 plm04/stock-audit/verify_stock.py /path/to/exact-upstream` to verify the baseline. `--patch /path/to/upstream.patch` audits additive guarded paths by applying in a private temporary copy. No original source mutation. Nine guard unit tests cover acceptance/rejection via `python3 plm04/stock-audit/test_guard.py`.

The verifier checks source equivalence only, not binary identity, runtime behavior, timing or electrical safety. Feature-off compilation still requires symbol presence/absence, metadata-aware disassembly comparison, map/partition checks; feature-on still requires real behavior qualification. This audit redistributes only source paths, hashes, findings and original verifier/tests, not upstream source or binaries.

Local patch reviewed SHA-256: 492b9bac6a957b20d2fd4251b9ef4baa6604fa0a8bd42b99363401cd4b809eae.

Rechecked the exact GitHub integration commit [aff553c810a8341b9947dd0965e103e8244752d2](https://github.com/chrismilne300/Pixsel-Link/tree/aff553c810a8341b9947dd0965e103e8244752d2/plm04/att-integration). Retrieved patch hash matches the originally audited patch; rerun passed all 30 upstream blob checks and all 3 additive guarded source checks. CI now checks this pinned candidate and its SHA-256, in addition to the baseline and unit tests.
