# Lab45 — entry audit
2026-12-17

Lab44 normal SDK dual-core control run 49645964588 passed both pinned tasks and notification; UART artifact 16931321349. Stock bare-metal phase trace run 49646041788 printed A=00000000 B=00000001 C=00000000 D=40082dbc, phase 0, no acknowledgement within 15 seconds; UART artifact 16929801853. Normal dual-core execution works; specific bare-metal startup route remains blocked. Phase zero does not prove no instructions executed.

Lab45 workflow commit 40dffa85a515e0f13a30d7a40a55686a7b880d75 adds exact entry disassembly and sentinel symbol addresses to archived build logs, retaining the original handshake and phase trace. Compare entry register against ELF symbol, inspect prologue and first sentinel store before choosing a further emulator diagnostic. No production code changed, no synthetic acknowledgement or hardware release. Electrical buffer direction and actual XBAND turnaround remain unresolved. New workflow outcome pending.
