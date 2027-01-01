# PLM07 — Hardware readiness: shortest safe next test

**Status: stock-only observation permitted; experimental target test/installation BLOCKED.**
This is an evidence checklist for the owner's Pixel 7, Nomad, and MD-GEN BlueRetro adapter. No live hardware access, firmware change, new pairing, reset, wiring, disassembly, stock configuration write, or firmware update is part of this checkpoint.

## Existing evidence (do not repeat the same tests)

| Evidence already supplied | What it actually demonstrates | Not established |
|---|---|---|
| Pixel 7, reported Android API 37; private control service and HID service `1812` registration PASS | Local Android LE GATT server could register both temporary services; successful callbacks and local lookup; temporary services removed and server closed. | Operational HID profile, controller reports, phone-to-adapter pairing or interoperability. |
| Local advertising start PASS (15 s); joint control+HID registration and connectable advertising PASS (10 s) | Local Android advertiser accepted temporary advertising; service registration and advertising can coexist in that tested app state. | Independent reception, service discovery by another device, connection, pairing, data throughput. The logs explicitly disclaim those results. |
| BlueRetro OTA page connected and reported MD-GEN, `v25.07-beta-24-gddfc31b`; both HW2 indicators false | At the time of screenshot, stock configuration/OTA page could establish its connection and read reported app metadata. Candidate source/build target is Genesis HW1 with upstream suffix `ddfc31b`. | Exact installed binary, PCB/manufacturer revision, flash size, boot/recovery interface or authenticated identity. No update was run; page displayed a file chooser, not a verified backup. |
| Previous ordinary Nomad/controller/mouse use reported by Chris | The owner's baseline use cases include Elves 2 controller, analog mouse motion, ZR click and D-pad scrolling. | Reproducible pre/post experimental firmware parity; no physical new transfer was measured. |
| PLM05 actual HW1 Genesis build and PLM06 offline tests | Correctly compiled candidate source and exact host/application receiver regression from immutable pins. | Verified physical radio/controller-port path or safe recovery on owner's board. |

The phone's local GATT/ad results and the stock BlueRetro configuration connection concern *different independent paths*. Neither implies that BlueRetro can receive a file from the phone. Do not mark the missing physical transfer as passed.

## Ask Chris for only these inputs now

1. With the adapter disconnected/unpowered, photograph its outside: front/back, both ends/connectors, external labels. No opening or removal of labels. Share original purchase link or exact brand/model/revision as shown on the order listing. Hide serial/address identifiers, any account/order info, and credentials.
2. If already available, send the previous version/configuration screenshot (redact Bluetooth address). This already exists; do not revisit OTA or select/upload a file just to obtain it again.
3. During ordinary play with the unchanged installed adapter, note what already works: normal power-up, existing Elves 2 reconnect, 3-/6-button input in already configured modes, mouse motion/buttons in the existing compatible game, established mappings (including left analog/ZR/D-pad when used), and normal operation after an ordinary shutdown/restart. Mark each as PASS/FAIL/NOT USED and record game/mode. Do not change a mode, pairing or mapping merely to fill a row; stop on unexpected behaviour. No factory reset or BOOT-button actions.

Do not ask the owner to probe pads, attach auxiliary USB/serial connections, make flash captures, or install an image. In particular, a displayed `hw2=false` is not a PCB pinout specification, and the previously displayed firmware suffix is not a restore image.

## Gate after owner evidence is received

- Compare literal enclosure/model and purchase listing against the exact manufacturer's instructions; require board identity and documented recovery route, not just an advertised device name. Use a qualified matching spare for experimental hardware qualification, not the working original.
- A recovery plan requires independently verified installed firmware/boot state, flash identity/capacity, trustworthy recovery method, and secure-boot/encryption knowledge, all with separate explicit owner consent wherever applicable. Existing recovery gate must not be relaxed. Keep private raw device data local; do not publish keys, addresses, raw dumps or captures.
- Authorization remains a separate blocker: no verified authenticated peer/local approval provider or physical ownership reservation exists in the current target. Stock config access and phone checkboxes do not qualify. Do not change stock BOOT gestures or rely on a free second port.
- Only after review and explicit authorization on a matching recoverable spare: establish stock baseline, disabled candidate, enabled-but-unarmed stock parity, then an isolated opt-in transfer and demonstrated return to original behavior. Verify no partial file publication, final data integrity, cancellation/timeout, measured transport latency, and stock controllers/mouse/mappings/reconnect/config paths. OTA validation is a separately approved recovery-aware exercise, not part of the first test.
- Report actual observations separately from models. Until gates are satisfied, no installable firmware, no physical transfer claim, and no hardware-write recommendation.

## Immutable evidence

- PLM06 master: [97e7b6f](https://github.com/chrismilne300/Pixsel-Link/tree/97e7b6fef7fcec8894d0504019db0736892d4f3b/plm06), [passing CI](https://github.com/chrismilne300/Pixsel-Link/actions/runs/53101866717).
- PLM05 master: [7d2902d](https://github.com/chrismilne300/Pixsel-Link/tree/7d2902d8c56f3e2ceb49dce47e91f2326c9bd120/plm05), [target build](https://github.com/chrismilne300/Pixsel-Link/actions/runs/52601149370).
- [Recovery gate](https://github.com/chrismilne300/Pixsel-Link/tree/eb33a22766de849925665380f4d7b7d1964e6520/plm05/recovery-gate); exact manifest blob `53ad928675a357df3c855f5f01f04ea9860be659`: all identity/recovery/evidence fields remain false, capacity null, security status unknown.
- [Approval gate](https://github.com/chrismilne300/Pixsel-Link/tree/8e8afd854332159cab184470f6641497c2c228cb/plm05/approval); exact README blob `e943c2674cb55ff13d8f59d4d70c01925aa5821a`: host policy only; no trusted production provider or target arming.
