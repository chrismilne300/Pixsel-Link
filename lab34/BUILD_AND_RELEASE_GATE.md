# Lab 34 — native keyboard compile checkpoint (2026-12-15)

## Verified CI evidence
- Stock workflow: run 49611219621, job 152780753409, success.
- Stock app size 0x93c00 (605184 bytes); 0x6c400 free in 0x100000 app partition.
- Input-only workflow: run 49614484707, job 152792509456, success.
- Input patch SHA256 a3a1fc2f58c7afa2f49faa40a01305b0f54cdcfdd55bc04e9f958056f6b4edd8 passed; git apply check passed.
- Upstream revision e1a9831a875f5313a923160a1379a7ebbfaa2b11, HW1 Genesis, SDK image ghcr.io/darthcloud/idf-blueretro:v5.5.0_2024-12-02.
- All three expected object files compiled: pixsel_xband.c.obj, pixsel_xband_input.c.obj, pixsel_xband_staged.c.obj.
- Experimental app size 0x94350 (607056 bytes); delta +1872 bytes; 0x6bcb0 free (42% rounded).
- Audit artifacts: stock 16914417178, experimental 16915736741. These are logs/ELF/map, not flash packages; retain beyond Actions retention if needed.
- Experimental artifact SHA256 fc244e3587f2702de270592c7d011874ba249082b3b5db6f682a636fe2a00617.

## Release gate
Compilation only, not proof of execution, timing, or electrically safe hardware. Keyboard acceptance hook deliberately returns false. Compiled objects do not establish live code reachability or retention by linker. No controller or mouse regression was run on hardware. No flashing authorized.

## Electrical investigation
Original HW1 cable reference uses AHCT buffers; disabling ESP32 GPIO outputs is not sufficient evidence that the external console-side driver is high impedance. Obtain adapter model/revision or schematic and verify console-side direction control for each of the four data pins. Do not assume the original DIY cable represents this commercial adapter.
References: https://github.com/darthcloud/BlueRetro/wiki/BlueRetro-Cables-Build-Instructions ; https://github.com/darthcloud/BlueRetroHW ; https://gendev.spritesmind.net/forum/viewtopic.php?t=2556

Before enabling XBAND mode:
1. Establish external OE/direction circuit and safe startup/turnaround/abort states. Determine if hardware supports the write transaction at all.
2. Audit native driver integration and mixed port register ownership (P2 TL upper bank); no changes to stock pad/mouse/multitap code without tests.
3. Audit cache-off/IRAM/DRAM placement, cross-core single-producer/consumer ownership, bounded timings and linked symbols.
4. Compile and verify real firmware in CI, then controlled hardware validation only when approved.

Alternative for Pixsel-compatible games if native XBAND electrical support is absent: transport typed characters over stock mouse or gamepad protocol with a Pixsel-specific console receiver. Not native XBAND compatibility and not yet implemented/verified on hardware.
