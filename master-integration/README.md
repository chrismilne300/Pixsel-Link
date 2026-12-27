# Pixsel Link — PLM01 master recovery and integration
2026-12-27. Workstream coordination checkpoint, not a release. The exact historical ZIPs remain unmodified. This folder copies only the user-owned transport C and persistent Java endpoint source from Lab23 for executable comparison.
 
## Existing architecture retained
Lab17 phone photo stream is a separate controller-report experiment. Lab22/23 uses classic HID 0x70 output (4-byte session + 32-byte PL v1 slot), 0x71 input (7-byte terminal result). Lab18M/N Android BLE GATT registration, scanning and echo are separate diagnostics, not substitutes for the classic HID profile. Lab31 is compile-only XBAND keyboard work, with native routing deliberately disabled; it does not supersede Lab23 transport. PL14IR is a separate GBC raw optical protocol and is not IrDA/K750i interoperability.

## PLM01 new code
console/pl_client.[ch] is a host-qualified, reusable, caller-owned scheduler for existing Lab23 long text. Copy payload <=500 UTF-8 bytes; stable nonzero game and event IDs supplied externally. Initializes with a zeroed struct, validates explicit session and remaining sequence budget before first enqueue, builds the existing fragment and commit slots, separates acceptance from terminal delivery, sends at most one slot per caller scheduling step, uses four bounded BUSY attempts and sixteen pending queries. plc_next prevents parallel exchanges; plc_complete records completion/error; plc_cancel fails closed. Entire frame exchange is still delegated to a future validated physical driver, and caller must arrange deadline and pacing. Does not claim time bounds in milliseconds, authentication, physical link, 68000 compile or a release ROM. A timeout may mean delivery occurred, so no automatic full retry; preserve event ID and explicitly reconcile. No hardware register writes, no flash, no existing game changes. Only supports sending long text so far, not inbound console messages/photos/keyboard. C test adapter is original Lab23, not an ESP32 driver. Java endpoint integration test runs with original Java source, not Android runtime.

## Gates
1. Windows independent scan of Pixel: exact diagnostic marker; no connection until scan proof.
2. Explicit isolated approved PC connection, OS bond and nonce echo. Link encryption is not proof of MITM authentication.
3. BlueRetro: exact HW1 Genesis installed binary/recovery access and backup or equivalent verified rollback; preserve stock existing controller bonds, connection capacity, mouse and OTA behavior. No experimental flash before recovery proof and review.
4. Private carrier: distinct opt-in discovery and authenticated application session, explicit peer identity, no stock HID spoofing, bounded queues, no automatic bond eviction. Confirm real phone↔adapter with separate physical logs. 
5. Wired Mega Drive: physically qualify direction, voltage and timing; do not claim virtual peripheral traces confer safety. Validate bidirectional data and port coexistence.
6. GBC optical: hardware verification of PL14IR and compatibility with actual handset optical carrier (not yet proven). QuickShot firmware recovery is independently gated by read-only USB evidence; no writes.
7. Product: photos, inbox/text, pre-recorded in-game call triggers, keyboard and cross-console extensions each require end-to-end validation and user-approved game allocations. No cellular SMS/calls or real call simulation claimed. No proprietary handset firmware distributed.
 
## Recovery rechecks (2026-12-27)
- Lab23 original C transport test: 11 groups plus 4 discovery groups; 6 Python endpoint groups. Independent historical trace verification: 204 slots, 49 fragments + commit, matching green/red captured frames. Not a new emulator run.
- Lab17 offline photo symbol comparison: 131072 Java symbols against archived Python reference and two-pass stream. Speed model rerun blocked by absent bumble dependency.
- Lab31 34 host groups rerun with ASan/UBSan; LeakSanitizer incompatible with environment, disabled only leak detection; no actual GPIO or wired driver.
- PL14IR saved traces/framebuffers independently reverified: 48 image captures, 688128 pixels. Not a new emulator run or physical IR test.
- PLM01 12 new host test groups: varied 1–500 byte lengths, delayed ACK, session mismatch, timeout, corrupted reply, endpoint failure, queue busy and sequence exhaustion. Java CI interoperability is separate.

## Additional PLM01 cross-format and CI evidence
- CI run 52036084588, job 160893747743, commit 9184c98d48f086770de2d3303355bdfb186442df: successful fresh C and Java compile/run; 12 existing legacy Java + 8 long-message groups, plus new scheduled-client-to-C-to-Java test storing exactly 484 UTF-8 bytes in one record after deliberately dropped ACK, JVM restart, and stale session rejection. No emulator or physical radio involved.
- photo/pl_photo.[ch] converts the existing PL14IR 128x112 2-bit planar tiles to Lab10/Lab17 grayscale row-major packed indices, and reverses exactly. No resampling, compression, or palette invention; both must use the same index convention. Caller supplies disjoint buffers. 104 deterministic patterns (1,490,944 pixel indices), two recovered PL14IR fixture round trips and guard tests passed. This establishes format compatibility only, not GBC-to-phone radio transport.
- Current adapter owner evidence indicates no externally accessible USB socket (prior setup transcript); exact board still unidentified. Do not ask user to plug its nonexistent USB port in; preserve existing hardware and pursue a separate recoverable test adapter or qualified board-specific recovery route.

Approved report bridge: exact agent implementation/test copied from dev/lab23-approved-bridge (commit c313b8f6292d1e4c66eb1b5669a1db74e14ef4f4). New GatedPipe is host-only and supplies explicitly modeled local security state, not an Android or Bluetooth interface. Interoperation must reject delivery before the simulated local approval and require reapproval after JVM restart. The original Java endpoint source is unchanged.
