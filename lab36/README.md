# Lab 36 — bounded idle queue consumer
2026-12-15

Apply bounded-queue.patch after Lab 33 keyboard-input.patch. next_target() previously had an unbounded retry loop if stale snapshots were continuously replenished. This change consumes at most PX_RING (32) entries per call; if the queue becomes empty it can still recover the latest stable snapshot, and if more entries remain it defers them. No GPIO or gamepad/mouse code changes.

Local verification: git apply --check and resulting source comparison passed against the exact Lab 31 source. 34 existing host groups passed (guard 11, staged 8, native 10, decoder 5); two new budget tests passed under ASan/UBSan. New tests use a full stale ring with a dropped newer desired state, and a synthetic oversized stale backlog to assert the 32-entry cap. The latter is a white-box stress fixture, not a legal SPSC queue state or actual concurrent execution test. No fresh ESP32 compilation for this delta, no emulator or physical hardware tests.

Lab 35 native linker audit run 49616319155 still compiling at last check. Do not enable keyboard output. Prior CI compile of guarded input (Lab 34) succeeded.

Likely adapter family from earlier Right Sprite purchase: RetroScaler BlueRetro Mega Drive / Genesis, https://www.rightsprite.co.uk/shop/sega-mega-drive-blueretro/ . Exact PCB revision and external buffer topology not established by seller listing. No electrical assumptions or release approval.
