# Lab 35 — native wire-linker readiness audit
2026-12-15

Lab 34's input-only compilation succeeded; compiling objects alone does not prove the linker retains the consumer routines. Lab 35 adds a separate CI workflow (.github/workflows/keyboard-linker.yml) that applies the verified Lab 33 patch, maps the two consumer modules to BlueRetro's existing noflash scheme, forces eight exported consumer symbols into the ELF and inspects their actual section placement and direct branch/literal-load instructions. No physical GPIO path is added or enabled. Required symbols: px_prepare, px_finish, pw_init, pw_stage, pw_select, pw_edge, pw_end, pw_abort.

Fresh host regression: 37 test groups passed (11 guard, 8 staged, 10 protocol, 5 decoder, 3 upstream-header), including 10,000 random snapshots and 262,144 configuration combinations. No new hardware or BlastEm run.

Source inspection: Genesis mode selection has a reserved DEV_GENESIS_XBAND_KB enum, but no case selecting it; stock GPIO initialization drives data lines as outputs. P2 TL is on upper GPIO register bank; mixed-port whole-register writes and external buffer enable/direction require separate analysis. No stock driver changes in this audit.

Run 49616319155 submitted; result pending at time of report. A successful linker placement test would not establish transitive cache-off safety, timing, bus ownership or device operation. Existing queue consumer next_target() has an unbounded retry loop for discarding stale snapshots; audit/bound before real-time deployment. Physical adapter model and direction circuitry remain unknown. No flash package, no approval to flash.
