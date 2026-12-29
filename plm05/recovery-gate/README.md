# PLM05 – recovery gate (offline only; no flash permission)

## Confirmed versus inferred

- Owner's OTA screenshot reported `v25.07-beta-24-gddfc31b`, MD-GEN and both HW2 flags false. That qualifies a likely **HW1 Genesis source-build target**, not the precise external adapter PCB revision, wiring, bootloader, flash capacity, vendor changes or installed binary. Do not determine board pinouts from the advertised name.
- Exact source is [ddfc31be1fa14a53bfea5b0afd38305c12d5724d](https://github.com/darthcloud/BlueRetro/commit/ddfc31be1fa14a53bfea5b0afd38305c12d5724d), with [partition CSV](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/partitions.csv) and [HW1 Genesis config](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/configs/hw1/genesis). Its 4 MiB partition profile is a candidate reference, not measured on the owner's unit.
- [Lab18K build evidence](https://github.com/chrismilne300/Pixsel-Link/blob/056dd2900a0862038617be4596e17a4ab8808af2/lab18k/Build_Results.md) ([CI](https://github.com/chrismilne300/Pixsel-Link/actions/runs/50837263523)): stock and disabled observer app files equal in length (603552 B), IRAM and DRAM equal; app and bootloader hashes differed. The v25.04 archive contains a different-version HW1 Genesis app, not a validated recovery image for this adapter.
- PLM04 audit [362956087](https://github.com/chrismilne300/Pixsel-Link/tree/362956087e05c0947914b3f9ecb8c3d1b8229df1/plm04/stock-audit) checks exact guarded additions and stock source integrity, not installed firmware equivalence.
- As of 29 December 2026, public search and the archived [upstream releases](https://github.com/darthcloud/BlueRetro/releases) and [beta discussion #1261](https://github.com/darthcloud/BlueRetro/discussions/1261) did not establish an accessible exact v25.07-beta-24-gddfc31b HW1 Genesis artifact. GitHub's commit-specific push workflow run query returned none for the exact commit. The release repository lists v25.04 and newer, different v25.10-beta; [official download page](https://darthcloud.itch.io/blueretro) offers published versions. Neither an arbitrary beta nor a source rebuild is a substitute for the exact installed backup. The best recovery source remains the identified vendor's signed/matched recovery package, or verified full physical readback subject to the board and security qualification below.

## Build verification – completed, not installed

[Run 52601149370](https://github.com/chrismilne300/Pixsel-Link/actions/runs/52601149370) at build-retry commit af9456f4ce26e80529330b9b9bc7c60c75104d78 completed all four jobs. The logs report compilation of BlueRetro_hw1_genesis.bin; no binaries were uploaded. No attached hardware was tested.

| Variant | Job | Total image size report, bytes* | Static IRAM | Static DRAM |
|---|---:|---:|---:|---:|
| upstream | 162767086744 | 603427 | 125271 | 55516 |
| patched-disabled | 162767086888 | 603427 | 125271 | 55516 |
| patched-enabled | 162767086674 | 605643 | 125271 | 59644 |
| host sanitizer | 162767086262 | n/a | n/a | n/a |

*Size report, rather than padded app file length. Enabled adds 2216 reported image bytes, 4128 static DRAM, 0 IRAM. Remaining mapped IRAM is 5801 B and enabled static DRAM headroom is 64936 B, **not** runtime heap. Equal disabled reported sizes do not prove binary equivalence. There is no integrated trusted local arm provider; successful enabled target compile does not authorize custom-transfer writes.

## Actual safe next steps

1. With the adapter unpowered, obtain photographs of the whole enclosure, markings, connectors and purchase listing/manufacturer. If board inspection is necessary later, confirm owner wishes and vendor service instructions first; do not open/short pads or assume USB data/serial simply because a connector exists.
2. Match exact product and board revision to manufacturer directions for recovery, identify whether supported ROM download/serial or service connector exists. The [BlueRetro wiki](https://github.com/darthcloud/BlueRetro/wiki/) describes USB serial for compatible hardware, not a promise on every external MD-GEN dongle. A generic [BlueRetro support page](https://www.blue-retro.com/support/) shows micro-USB on a DB25 product; that is not evidence of this adapter's connector.
3. Baseline existing controller functions on existing firmware and record current settings with read-only observations. OTA web UI can identify firmware as already done, but [BlueRetro web manual](https://github.com/darthcloud/BlueRetro/wiki/BlueRetro-BLE-Web-Config-User-Manual) documents update, not full backup/export. The Files Manager/RAM tools are not a flash backup mechanism. Do not reset, change pairing, select file or click Update.
4. If and only if the vendor/PCB documentation matches, validate voltage levels, electrical isolation (including console versus service power), reset and boot entry safely, and secure boot/flash encryption status. Then seek explicit owner consent for two independent non-writing captures and separate identity/boot-state inspection. Espressif [basic command documentation](https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html) documents identification and `read-flash`; [flash encryption docs](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/security/flash-encryption.html) explain why secure modes may restrict reads or make a dump unusable. No concrete port, pins, hardware command, wiring, power-up, or physical reset is recommended before that gate.
5. Secure both local backups; raw full flash may include NVS Bluetooth keys and identifiers, game/save data and private configuration. Do not upload raw dumps, keys, MAC addresses, or raw capture logs to GitHub, ChatGPT, or public storage. A reviewer can inspect locally, verify completeness against detected capacity, validate actual partition table, boot selection and installed image, verify backup protection and appropriate board-matched recovery workflow. This program checks a few necessary conditions only; a restored boot/functional test would ultimately require authorized hardware and preferably a spare matched board.
6. Only after independently reviewed recovery path, exact board qualification, local authorization implementation and functional regression plan, ask for specific permission to test a candidate. Never use factory reset as a substitute for recovery: exact-source `att_cfg.c` schedules the next app partition on successful OTA completion; that does not guarantee rollback for valid-but-broken apps. `manager.c` resets metadata/storage when factory reset is triggered; preserve the owner's mappings, keys and saves.

## Offline verifier (no serial drivers, no network, no flashing)

Run with Python 3. The included manifest represents the current unknowns, not permission claims.

```sh
python -m unittest -v
python verify.py evidence.current.example.json
```

The second command should return exit code 2 / `BLOCKED`. There are 13 synthetic unit tests, including matching 4 MiB synthetic reads, wrong size, corrupt checksum and non-independent hardlinks.

An eventual local evidence manifest, outside the repository, can be based on the example. All true values require documentary evidence reviewed by a human, not assumptions. An appropriately qualified technician who already has two independent local dumps may run the purely offline checker:

```sh
python verify.py /private/local/evidence.json --read-a /private/local/capture1.bin --read-b /private/local/capture2.bin
```

This requires separate regular files, full length, exact equality, expected ESP-IDF partition entries and MD5, and basic boot/app magic hints. The expected 4 MiB layout and strict exact MD5/padding check may reject differently provisioned boards; **stop and investigate instead of relaxing checks**. This checker does not independently verify evidence provenance or independence, app checksums or boot slot selection, restoration success, or any control-path authorization. It does not accept encryption/secure boot as qualified. Even its best result `MANUAL_REVIEW_REQUIRED` has `flash_authorized: false`. It never writes to any flash or emits hashes, file names, raw bytes or private identifiers. Keep real manifests/dumps outside the repository. No owner hardware has been accessed, and there is no rollback package qualified yet.
