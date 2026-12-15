# Lab 37 — native IRAM verification and runtime diagnostic
2026-12-15

Lab 35 run 49616319155 / job 152799138374 completed successfully. Actual Xtensa ELF symbol audit confirmed px_prepare, px_finish, pw_init, pw_stage, pw_select, pw_edge, pw_end and pw_abort in .iram0.text. App image 0x94720 bytes, 0x6b8e0 free. Audit artifact 16915769715. This proves placement, not transitive cache-off safety or physical timing. No GPIO changes.

Lab 36 bounded queue patch has been submitted in separate CI run 49617743577 (workflow keyboard-bounded.yml). It applies both patches, executes two host budget fixtures, and rechecks IRAM placement after native compilation. Pending at this checkpoint.

Fresh local verification: reran 34 existing host groups and two queue budget tests successfully. New target_selftest.c is a standalone app_main diagnostic for future ESP-IDF emulator execution; host GCC with ASan/UBSan and HOST_TEST passed all three groups (make, abort and break, stale queue recovery). It has not yet been built for ESP32 or run in the emulator. Existing esp-emu 1.5.0 executable launches its help and supports merged ESP32 flash images and UART exit markers; no fresh target execution yet. This diagnostic is NOT a production BlueRetro entry point.

Next: build a standalone diagnostic with the pinned SDK, package merged image for emulator, verify UART markers. Continue board electrical investigation in parallel. No native XBAND GPIO enabled, no hardware or BlastEm run, no approval to flash.
