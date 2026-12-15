# Lab 38 — bounded native build and target runtime CI
2026-12-15

Verified Lab 37 bounded queue CI run 49617743577, job 152804256539: success. Both host queue budget fixtures passed, all eight required exported routines retained in .iram0.text. App image 0x94730 (608048 bytes), +16 bytes over Lab 35, 0x6b8d0 free in 0x100000 partition. Audit artifact 16918166192.

New workflow .github/workflows/keyboard-runtime.yml, commit c0c937e11e37d4eca1e62b0e72acf64f867d61d6, run 49625254393: submitted, outcome pending. Builds isolated app_main using same two keyboard modules from verified Lab 33 patch plus Lab 36 delta. Requires host test success, compiles and merges ESP32 image, checks image hashes, downloads esp-emu v1.5.0 with hash pinned to existing uploaded Linux x86_64 archive (6913e0dca08023ed0e298499a05ef05518feecfca8c6812ca93ebd9fe5adb9c9), then runs ROM/bootloader/application with bounded timeout and checks all four UART markers. Runtime workflow is not yet verified. No GPIO or Bluetooth driver exercised in standalone diagnostic. No original firmware driver changed. Do not flash diagnostic.

Physical GPIO driver and board revision/voltage-buffer compatibility remain blocking native XBAND release. No new Mega Drive or physical tests.