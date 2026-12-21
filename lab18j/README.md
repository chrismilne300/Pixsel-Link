# Lab18J — Pixsel Link experimental BlueRetro compatibility firmware, stage 1
21 December 2026. Owner approved experimental firmware development provided original functionality remains. No authorization to flash hardware. Parent Lab18I.

## Protected compatibility baseline
Lab18C record identifies installed adapter as v25.07-beta-24-gddfc31b-dirty (MD-GEN F33E). Exact dirty source/build and hardware revision are still not confirmed. Upstream ddfc31b is a trace-correlated development reference, NOT a bit-identical rollback image. Existing Elves 2, Mega Drive mouse/controller mappings, all existing controller types, pairing/bonds, config/OTA behavior and normal wired port behavior are protected requirements. No config write, bond removal, firmware install or device action took place.

## Stage 1 source patch
Patch applies to exact upstream Apache-2.0 BlueRetro revision ddfc31b. This is an experimental patchset maintained on Pixsel Link branch, not a complete standalone fork checkout or firmware binary. Source paths: main/Kconfig.projbuild (new feature defaults n), main/CMakeLists.txt (conditional module), main/bluetooth/host.c (conditional observer call at H4 receive), two new standalone C files. No existing line removed. With feature off the guarded host source projection after removing the guards is byte-identical to original upstream; actual firmware equivalence/build not yet measured.
With feature on, observer reads actual H4 packet length, legacy LE advertising report count and exact per-report bounds, distinguishes neutral 0x18/0x08 nonconnectable marker from future connectable 0x18/0x09 HID hint. Reports each marker class at most once per boot in local diagnostics; no address/credential logging. Existing dispatch always proceeds, no changes to advertising/scanning state, no pairing/connection, device allocation, HID reports, config or stored keys. Does not claim active scan or independent reception already occurred. No runtime arm/control or operational new controller support in this checkpoint.
Original BlueRetro code stays Apache-2.0; upstream license and notices must be retained in full fork/release: https://github.com/darthcloud/BlueRetro/blob/ddfc31b/LICENSE . Patch carries original context and new source SPDX identifiers.

## Verified
- Exact three edited preimages (Git blob SHA) checked by verify_apply.py; wrong preimages stop. Patch --check, clean application and reverse-check PASS. 80 additions, 0 deletions across five paths.
- Seven host unittest groups on patched code PASS using host cc -std=c11 -Wall -Wextra -Werror. 1,024 event/packet combinations, 288 single-bit marker mutations, six mixed report permutations, complete truncation test of three frame types, envelope checks, no-impersonation fixtures and distinct marker checks. These are synthetic H4 frames; no real ESP32/RF trace or gameplay test.
- Default-disabled host source projection byte-identical. No ESP-IDF toolchain found; no target firmware build/signature or size report. No assumption that dirty build matches three preimages.

## Reproduce
On a clean upstream ddfc31b checkout:
python3 lab18j/verify_apply.py /path/to/BlueRetro
git -C /path/to/BlueRetro apply /absolute/path/to/lab18j/0001-pixsel-passive-observer.patch
BLUERETRO_TREE=/path/to/BlueRetro python3 lab18j/test_observer.py
These commands affect source only. Do not enable or flash firmware without further qualification.

## Next gates
1. Recover exact installed firmware image, variant HW1/HW2 and variant/backup instructions using read-only existing records or Chris's original image; independently verify safe restore path. No need to alter current adapter.
2. Reproduce vanilla reference builds for relevant ESP32 profiles; compare flag-off binary/map and controller regression versus baseline. Test representative native HID, specifically Elves 2 mappings, mouse mode, D-pad/edge scroll, classic reconnect/bonds, BLE HID, configuration and wired modes. Compare feature-on latency and memory. Feature defaults off; no claim original functionality already verified in hardware.
3. Before enabling new controller discovery, qualify standard secure pairing/encryption, report map and validation. Lab18F noted the native legacy SMP peer-confirm handling lacks a check in reviewed source; do not assume it establishes a safe new trust path. Do not modify existing pairing behavior or use the public marker as authentication. A future explicit opt-in pairing window and bounded rollback of only new candidate state require separate design/test.
4. Develop full phone-side HOGP profile and genuine private service; qualify joint registration/advertising and external reception. Only after adapter candidate selection and validated new connection, pair and test benign controller symbols in unchanged Lab17. No photos or custom transport yet.
