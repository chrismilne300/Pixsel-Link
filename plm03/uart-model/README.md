# PLM03: native serial carrier reference and guarded software bridge

## Evidence, pinned 29 December 2026

- GenesisESP Modem [e24287d1b67fa335f17db337dfe2fd3dcca9ab2f](https://github.com/danfayal/GenesisESP_Modem/tree/e24287d1b67fa335f17db337dfe2fd3dcca9ab2f): [ESP sketch](https://github.com/danfayal/GenesisESP_Modem/blob/e24287d1b67fa335f17db337dfe2fd3dcca9ab2f/MegaDrive-SegaGenesis_Modem/MegaDrive-SegaGenesis_Modem.ino) sets 1200 bps UART, receives HTTP text over WiFi, prints newline-terminated strings. [Console main](https://github.com/danfayal/GenesisESP_Modem/blob/e24287d1b67fa335f17db337dfe2fd3dcca9ab2f/src/main.c#L6-L29) polls ready/read and prints lines to screen; input may exceed the 256-byte display buffer. This is a demo of information delivery, not arbitrary binary transfer, BlueRetro integration, acknowledged file transfer or dual-mode coexistence. Its repo includes GPL-3.0 text.
- [Mega Drive Serial Port](https://github.com/rhargreaves/mega-drive-serial-port/tree/37c7baacc4a4935498dda066e3cfcb334ba1aff6) at 37c7baacc4a4935498dda066e3cfcb334ba1aff6: [README](https://github.com/rhargreaves/mega-drive-serial-port/blob/37c7baacc4a4935498dda066e3cfcb334ba1aff6/README.md) describes console serial mode on port 2, including 4800 bps diagnostic with interrupt receive, warning polling is unreliable above 1200. [serial.h](https://github.com/rhargreaves/mega-drive-serial-port/blob/37c7baacc4a4935498dda066e3cfcb334ba1aff6/src/serial.h) and [serial.c](https://github.com/rhargreaves/mega-drive-serial-port/blob/37c7baacc4a4935498dda066e3cfcb334ba1aff6/src/serial.c) describe ready/error flags, blocking send and optional global interrupt changes. [buffer.c](https://github.com/rhargreaves/mega-drive-serial-port/blob/37c7baacc4a4935498dda066e3cfcb334ba1aff6/src/buffer.c) has 2048-byte ring without explicit full check. These are references only; the pinned tree contained no LICENSE. No external source copied into this branch. Any future reuse requires a license decision and maintaining those obligations.
- BlueRetro [ddfc31be1fa14a53bfea5b0afd38305c12d5724d](https://github.com/darthcloud/BlueRetro/tree/ddfc31be1fa14a53bfea5b0afd38305c12d5724d), from visible version suffix (not exact manufacturer image). [sega_io.c](https://github.com/darthcloud/BlueRetro/blob/ddfc31be1fa14a53bfea5b0afd38305c12d5724d/main/wired/sega_io.c): port pin assignments L21–35, shared masks L85–88, mouse handshake L215–275, combined Genesis task and whole GPIO writes L460–811, native TR direction L1086–1102 and TL direction L1104–1120, combined task selection L1171–1178.

| Carrier | Console sends | Adapter sends | Notes |
|---|---|---|---|
| Stock native pad | TH polling | pad bits TL/TR and direction bits | Native pad drives TR; UART TL would contend with stock TL output |
| Stock Mega Mouse | TH/TR handshake | TL ACK and nibble data | Serial TR/TL semantics conflict |
| Existing Lab23 | clock TH, data TR | data TL, ACK D0 | Existing private synchronous link |
| Hardware serial | TL TX | TR TX to console RX | Reversed data direction relative to Lab23; not drop-in, stock worker and buffers need qualification |

No probing, driving, flashing, or modification of actual BlueRetro code is attempted. A physically absent native port does not prove that the combined native worker no longer writes that port. Adapter output-buffer directions and Nomad board feasibility remain unverified. No automatic mode selection or controller masquerade.

## Test-only bridge

Reuses exact historical Lab23 codec, transport, console client from base 6948f5fa6958e0a21834911418c9de20e7eacd8f plus the exact two ownership-gate files from sibling b86c41f3e87952435c31ab0bb09e61228afd9968 (previously qualified on host). No existing files changed:

- wire_gate.c blob 26e6ccfce34761eaad4faa207172960d6fbf9234
- wire_gate.h blob ddf9882ef681d0f1004637e2eb63358b1f71ebad
- transport.c blob 8929697fa36a261e0b81fdfd8c3c727260a26814
- link.c blob c4246d8f472b997881ec4f8bfbd529411c28ad6b
- pl_client.c blob aad8ff74dde21d4d3776ccd134bc859e621e7a84

The new model accumulates precisely one 32-byte request, validates stock Lab23 CRC/format, reuses the unchanged bit-level simulation through the ownership gate, and exposes the captured prior-slot response as 32 sequential bytes. Existing PLClient semantics preserved: reply reflects previous request, so explicit POLLs remain needed. It is NOT a new frozen serial protocol nor a hardware driver. No MMIO, native interrupts, GPIO or radio. No automatic resync, untrusted input cannot acquire the mode, no pipelining. Local trusted caller supplies existing gate approval, both native owners absent, electrical qualification etc; these are assertions, not measurements. Invalid CRC/format, unexpected overlapping request, RX/TX timeout, caller fault and withdrawal stop current session and discard queues. Stale ticket cannot revoke a newer owner. Loss of reply after complete request may leave uncertain delivery; no retry without reconciliation. Caller must supply a timely clock/tick; no real watchdog. Model gap/phase/lease bounds are 50ms/500ms/60s, not production requirements.

This bridge only proves **console-originated** legacy binary messages through an alternative mock carrier to a simulated endpoint, not arbitrary phone-file delivery or durable storage. Reverse delivery semantics in PLM02 remain separate. Native game ports and controller/mouse modes stay untouched in repository; physical preservation and restoration remain mandatory release gates.

## Throughput limits

Nominal 8N1 modelling with sequential 32-byte request + 32-byte response, no BLE latency or processing overhead:
- 1200 bit/s => at least 533 ms/slot. One-byte legacy message 10 slots = 5.333 seconds modelled; 500-byte legacy transfer 206 slots = ~109.9 seconds (cannot fit existing 60s test lease).
- 4800 bit/s => at least 133.3 ms/slot, 500-byte transfer 206 slots = 27.475 seconds modelled. 484-byte transfer with test ACK delay 402 slots = 53.617 seconds.
- The reference notes polling risk above 1200 bps; do not choose 4800 merely on these estimates. A future qualified file handoff can use batching while preserving CRC, durable receipt and session isolation; avoid legacy per-10-byte commit overhead for large files. No measured timings or throughput.

## Reproduce

Run bash plm03/uart-model/check.sh. Local ASan/UBSan passes (local ptrace needs ASAN_OPTIONS=detect_leaks=0; no allocation in new code). Test 430 scenarios, 718 request/reply slots, 103 simulated endpoint reports; exact binary recovery 1/484/500 bytes including arbitrary byte values. Compare responses with exact original full-duplex implementation across timer wrap; refuse all 256 single-bit frame corruptions, revoke at all 65 byte boundaries, stale lease, gap/phase/lease/time bounds, overlap. UartModel state 456 bytes on local host ABI. CI additionally builds same model in strict m68000 Linux user-mode harness, no claim of real hardware timing or a bootable Mega Drive ROM. CI evidence should be checked for the exact commit.

## Integration gates

1. BLE file reception into separately scoped RAM mailbox; never OTA/memory card/config rewrites. Verify identity and GATT path on exact stock device without mutating it.
2. Board level proof of direction/isolation, exclusive scheduler and reversible native mode handoff. No shared GPIO reconfiguration while native task is running, no automatic fallback. Verify exact recovery before any device test.
3. Implement bounded game-loop serial receive with frame and hardware error detection, preserve original interrupt state and establish no data loss/voltage conflict. Native test mode selection and restore must be separately approved and tested; diagnostics not installed here.
4. Phone-to-console receive/receipt protocol, replay, bounds, transfer integrity and user consent. No automatic exposure of BlueRetro file/firmware/save storage to game. Preserve exact existing settings and controller / Mega Mouse regressions before deployment.

Local regression reproduced twice against Git blob-verified source; no toolchain on local host, so m68000 validation is delegated to CI.
