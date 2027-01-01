# PLM08 reference audit — counted synchronization and queue ownership

Status: additive documentation only, based on unchanged PLM07 master 043f25fb4d25edca3cfb9f3d8390cc873e9497c6. No code imported, hardware accessed, target driver changed, new protocol deployed, or permission to flash.

## Verified new external references

- little-scale/smsggdj-link-esp32 at [d217bde](https://github.com/little-scale/smsggdj-link-esp32/tree/d217bde0dc21b5ea4fe537cccc41f15147adc977). [WIRING.md](https://github.com/little-scale/smsggdj-link-esp32/blob/d217bde0dc21b5ea4fe537cccc41f15147adc977/WIRING.md) blob dfa75732e0ca3e9b2e71d1b095e975ad2698fa22 and [CLAUDE.md](https://github.com/little-scale/smsggdj-link-esp32/blob/d217bde0dc21b5ea4fe537cccc41f15147adc977/CLAUDE.md) blob d1ae2b215675d8ae99225a9b9e595848dcd0c87e. The authors report Mega Drive clock-sync hardware confirmation on 2026-06-25. The counter is a rolling binary two-bit value, not Gray code. Modulo-four sampling cannot unambiguously distinguish a full wrap between observations; don't extrapolate to unbounded pauses or reliable arbitrary bytes.
- The separate MIDI takeover result dated 2026-07-07 is explicitly Mega Drive 2 in Master System mode. Their idle-gap resync discarded one frame after queue pop but before presentation; single events exposed the issue whereas bursts masked it. Authors report a fix, with settle-time work remaining. This is an adjacent hardware example, not proof of a Nomad BlueRetro data path.
- little-scale/genmddj at [c61bdb5](https://github.com/little-scale/genmddj/tree/c61bdb5e41f293ed0535700bf1848f4544620c12). [README](https://github.com/little-scale/genmddj/blob/c61bdb5e41f293ed0535700bf1848f4544620c12/README.md) blob 6ee618b85a402c29b22ac0a0502b3e9596ea0711 reports real PAL/NTSC Genesis/Mega Drive/Nomad execution and Game Gear-to-Nomad sync using a Chipbridge PCB. This independently motivates timing experiments; it does not demonstrate general bidirectional files or our physical adapter. These are project-author reports, not tests performed by Pixsel Link.
- The bridge documentation identifies GPL-2.0-or-later; do not import its source into the Apache-2.0 BlueRetro-derived project without a licensing decision. No external code imported.

## Existing project evidence remains controlling

PLM03 already reviewed GenesisESP_Modem and mega-drive-serial-port, at explicit commits, including their license and timing limitations. See [PLM03 UART model](https://github.com/chrismilne300/Pixsel-Link/tree/ee21ef4083e1f4be5c9e26152330c70ba860fae3/plm03/uart-model). Physical UART and native controller modes are not interchangeable. The external report's Zero Tolerance/XBAND claims require separate source and hardware qualification before selecting a carrier, especially given the reported Nomad exception. No selection here.

The actual PLM05 C receiver is application-level, RAM-only, with 282-byte binary blocks feeding existing PLM02/03 Offer/Part/Commit. It does not implement a mouse/nibble/UART driver. PLM07 already distinguishes block staging and final verified RAM receipt. Neither a stage acknowledgment nor queue presentation means whole-file delivery. Source cannot assume bytes still exist after cancellation or reset.

## Proposed offline integration checkpoint

Keep immutable PLM07 and exact firmware/receiver input pins. Use only synthetic fixtures and an abstract handoff boundary, not electrical or radio operations. Add explicit queue lifecycle tests: selection must not retire a queued item; interrupted or delayed handoff must not silently drop an item; duplicate verified completion must not re-publish; cancellation and ownership loss must invalidate the current attempt and remove partial publication. Explore sparse isolated transfers separately from bursts. Compare bounded scheduling assumptions and timeout behavior without changing the existing target authorization or timing. Reuse the PLM02 ownership gate and PLM07 receipt model rather than claiming a new physical link. Test first in software and on isolated qualified bench equipment before any console connection.

## Hardware and recovery hold

The native Genesis worker shares GPIO resources; a simple flag alone does not prove physical ownership or safe direction changes. Do not multiplex user input with an unqualified transfer, infer electrical levels from another board, or assume indefinitely paused protocol operation. Existing BOOT gestures are occupied; no new physical approval behavior is authorized. No production authorization provider exists, and the target stays unarmed.

The owner's firmware suffix/HW2 flags suggest an HW1 Genesis source build target, NOT a verified board, flash size, bootloader or restore image. A second matching hash would not prove a restore is possible. Dual OTA slots do not establish configured rollback, as documented by [Espressif OTA](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/ota.html). Keep PLM05 recovery gate blocked. Do not open, connect auxiliary interface, reset, acquire private flash or install anything on the owner's working adapter. First obtain unpowered exterior photos and exact original vendor listing, then seek manufacturer-matched recovery qualification on a spare. Keep raw dumps and device identifiers private. No hardware change in this audit.

Result: new verified reference and focused regression requirement; no new hardware result, deployment, installable firmware or physical transfer claim.
