# Lab 42 — full boot comparison and second-core trace
2026-12-15

Run 49628926855: stock and guarded build jobs succeeded; both emulator jobs failed to observe the hardcoded system marker. Logs from jobs 152848120306 (stock) and 152848120256 (guarded) both show Unicore bootloader, Unicore app, Single core mode, then 15-second emulator timeout with exit code 0. Neither log establishes app_main execution or device initialization. No keyboard-specific startup difference established. Panic intercept registration messages are not a panic.

Pinned upstream main/system/startup.c calls init_app_cpu_baremetal before core component initialization and "App cpu up." log. main/system/bare_metal_app_cpu.c gates/resets core1, loads its entry vector and waits for app_cpu_initial_start. Upstream sdkconfig.defaults configures FreeRTOS unicore; BlueRetro uses second core outside FreeRTOS. A shared stall in that bare-metal handshake is plausible, not yet proven. Source inspected at e1a9831a875f5313a923160a1379a7ebbfaa2b11.

New stock-only trace workflow .github/workflows/blueretro-core1-trace.yml commit 551e1077b96e17a62506f50d2dd45550d02ca4f6 instruments entry/return of initialization and its wait using ROM serial output. No bypass, no changes to controller/GPIO or application startup logic beyond logging. Trace collection is not a boot pass; result pending. Lab41 identification run 49629866768 still in progress. Physical GPIO and electrical compatibility remain unresolved. No flash release.
