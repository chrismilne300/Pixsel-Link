# Lab 40 — complete firmware boot comparison
2026-12-15

Lab 39 guard diagnostic run 49626562920 succeeded in both build and emulator jobs. Actual UART from job 152838950653 contains eleven PASS lines and PL39 GUARD SELFTEST PASS; evidence artifact 16920679698. Tests are of mock bus ownership and callbacks, not actual pin signals. Combined with the three Lab 38 runtime groups, 14 isolated native test groups have passed.

New workflow .github/workflows/blueretro-boot.yml commit f25f503e708a92f6efbed686fab6ba4b5f124862 compares normal HW1 Genesis builds of pinned original BlueRetro and Lab 37 guarded candidate. Both keep original Bluetooth, GPIO and startup code; the guarded keyboard acceptance hook remains disabled. Builds merged images, checks SHA256, boots both with esp-emu 1.5.0 and records UART for a bounded interval. The early "# Hardcoded system :" marker comes from upstream main/main.c, wired_init_task. Marker is not a full startup or Bluetooth success criterion. Emulator hardware limitations may cause failures even in stock firmware. No real GPIO backend added, no physical test, no release approval. Results pending.
