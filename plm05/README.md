# PLM05 — offline master checkpoint (2026-12-29)

Preserve all original BlueRetro controller/configuration/OTA functionality. Additive research only, not a release, install image, hardware test, or authorization to flash.

## Immutable inputs

- Parent 2ff0e5db58742709640976baca14f8bbafa1f257.
- Firmware aff553c810a8341b9947dd0965e103e8244752d2; build retry af9456f4ce26e80529330b9b9bc7c60c75104d78. [Target CI](https://github.com/chrismilne300/Pixsel-Link/actions/runs/52601149370): four jobs passed for exact upstream ddfc31be1fa14a53bfea5b0afd38305c12d5724d, HW1 Genesis. Image report upstream and disabled 603427 B, enabled 605643 B (+2216); IRAM 125271 B unchanged; DRAM 55516 -> 59644 (+4128). Not binary equivalence or installed identity. No binary distributed.
- Client b81ab729ef9143b8badcbacbad36b82738aa3fff.
- Approval 8e8afd854332159cab184470f6641497c2c228cb: host CI passed (1024 proof/binding combinations, ten revocations, 616 stock probes). Stock config lacks qualified authenticated peer and local consent; no production arm provider. BOOT gestures reserved.
- Console receiver 7807f65667d4744f0d966d0f5bec6374cfeb37e3: existing PLM02 Offer/Part/Commit and PLM03 PLF1 canonical envelopes, SHA256, RAM-only. 39 host scenarios, 19 fixtures, 63 blocks, 14089 bytes. Target CI tracked separately; latest harness-only correction addresses fortified memcpy.
- Recovery eb33a22766de849925665380f4d7b7d1964e6520: 13 synthetic tests, actual board/recovery unknown, flash_authorized=false.

## Integrated tests

Actual PLM04 client writes to actual C ATT dispatcher through test-only IPC. Proposed private value handles 0x72 (10-byte selection lease/event/offset) and 0x74 (echoed selection plus up to 10 bytes) expose non-destructive READY RAM. No service registration, target patch, production BLE access, or direct test copy from mailbox. Artificial arm confined to test pipe. Production must observe trusted gate before private access, reset cursor on revocation/new epoch, and qualify handle allocation/discovery. Unrelated ATT operations delegate unchanged; no hardware regression.

Local: 4096 length/lease/revocation checks under ASan/UBSan (local LSan disabled due sandbox). 15 JS/C scenarios, 855 successful writes, 8282 independently read-back bytes in 11 files (1–4096 B). Unchanged PLM03 Python envelope creation hands only those verified bytes to actual C receiver with PLM02 10-byte fragments, duplicates and reversed order. 11 exact files, 37 PLF1 blocks, 8282 bytes, no partial exposure, SHA256 pass. Host orchestration, not actual BLE or electrical Mega Drive transport.

Run bash plm05/run.sh <firmware att-integration dir> <client.js> <console receiver dir>. Master CI verifies five immutable pins, runs original PLM04 cross regression, readback/receiver, separate approval and recovery tests.

## Next gates

Identify exact adapter exterior/vendor and safe recovery. Preserve mappings and pairing. No factory reset/OTA/physical writes. Develop trustworthy local approval and authenticated link provider. Keep feature disabled until qualified. Test actual BLE and controller-port framing/timing on isolated qualified spare, then stock controller/mouse/pairing/config/OTA regression before owner installation. No production or stock branch changes.
