# PLM02 — integrated investigation, not flashable firmware

Base: PLM01 commit 8a3aef35388df208474c5525d9e921991970c5ba. Existing source unchanged. Target validation uses QEMU Linux user-mode with an explicit m68000 CPU, not a Mega Drive ROM or cycle-accurate emulator. Compile uses -m68000; the test-only runtime does not link distro libgcc (previous run linked an incompatible long BSR in arithmetic helpers). No hardware tests, flashing, or native controller regression are claimed.

## Independent branches
- Android BLE chunk carrier: dev/lab23-ble-chunk, 757391ede6e9b6fb1729d8ae173cc5675a09e8cc; CI 52405825103. 5708 new assertions, 384 approval assertions. Three 20-byte values carry a 36-byte logical report, 7-byte ACK unchanged. No actual BLE session or APK.
- Wired owner gate: dev/plm02-wired-owner-gate, b86c41f3e87952435c31ab0bb09e61228afd9968; CI 52406340910. 4750 host scenarios, 425 duplex slots, 103 simulated reports. Both native owners must be absent in this model; stock combined GPIO writes make piggyback unsafe. No measured electrical or MCU behavior.
- QuickShot: K750i dev/pixsel-link-quickshot-b27, c706b485f4ab817846eb6b71b8c83924504de57f. Static cleanup analysis only; concrete provider/actual reset unresolved. No handset writes.

## Reverse mailbox
Python host semantics model only; one in-flight offer and stable event identity, non-destructive reads, matched terminal receipt, bounded receiver journal. Simulated durable dictionary, not physical SRAM. Trusted caller supplies lease and receipt; mailbox does not independently verify durability. No wire opcodes, security, actual radio or console integration. 12 model tests. No automatic reclaim.

## Physical gates
Independent Windows BLE observation, actual GATT exchange and authentication, qualified isolated electrical transport, native controller/mouse regressions, and an exact firmware rollback image remain required. Do not flash production hardware from this branch.
