# Lab 39 — successful ESP32 diagnostic and guard runtime expansion
2026-12-15

Verified run 49625254393: build job 152831147367 and emulate job 152834534727 succeeded. esp-emu 1.5.0 booted ESP-IDF v5.5-dev-698-g030c9957db from merged flash image. UART emitted PL37 PASS make, PL37 PASS abort and break, PL37 PASS stale queue recovery, PL37 TARGET SELFTEST PASS. Artifact IDs 16921865251 (diagnostic image/logs) and 16918889826 (UART). No physical device or complete BlueRetro execution.

New isolated guard runtime suite carries the existing Lab 30/36 abstract read-only bus guard and all 11 guard cases. Local host GCC ASan/UBSan run passed all 11. Target source explicitly keeps assertions enabled. New workflow keyboard-guard-runtime.yml commit f82f19754b7a666962f18e7c6f2d818ddc96afef builds the same bounded keyboard modules plus guard and requires eleven PASS lines and final UART marker. Outcome pending. Guard uses mock drive/release/ack callbacks and externally provided ownership, not physical GPIO. It cannot establish voltage-buffer behavior or signal turnaround. It is not linked into production firmware.

Next gating work: verify actual adapter PCB/buffer direction, then implement hardware backend with tested direction ownership and timing; no flash release approved. Avoid confusing isolated emulation with native BlueRetro keyboard operation.
