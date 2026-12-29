# PLM04 — opt-in RAM-only Web Bluetooth client prototype

Base: PLM03 master commit 64899c8ef3ef6bcc539ff129bf467206fe3ee884. This adds a new client only; the PLM03 read-only diagnostic at cc142a2be398c7563d7556451b019104ff626327 remains unchanged on its own branch. Reuses its verified BlueRetro namePrefix discovery approach, timeout/cleanup policy, exact expected-name confirmation, and explicit isolation. It does not import or call stock firmware OTA, settings, memory card, or command API.

**Not deployable to stock firmware.** Requires experimental PLM04 private service present and locally armed. No actual approval provider exists in the initial firmware candidate; expect unarmed rejection. No firmware binary, pairing, physical transfer, console handoff, persistent save, or original-controller coexistence has been tested. Local consent is not cryptographic authentication. Never flash or operate unknown firmware merely to test this page.

## Wire contract (coordinated with firmware agent)

- Private service UUID: 56830f56-5180-fab0-314b-2fa176799b00.
- Control b01 read and acknowledged write. Data b02 acknowledged write only. Exactly two characteristics; unexpected UUID or permissions fail closed.
- Every value is at most 20 bytes. Data payload limit 10 bytes (4-byte lease + 4-byte event + 2-byte offset).
- Status exactly 18 bytes little-endian: version 1:u8, state:u8 (0 unarmed, 1 armed empty, 2 staging, 3 ready), lease:u32, event:u32, total:u16, written:u16, IEEE CRC32:u32. Require nonzero lease and all other metadata zero for begin.
- BEGIN control [opcode 1, lease:u32, event:u32, total:u16, CRC32:u32] (15 bytes); DATA [lease:u32,event:u32,offset:u16,payload] (11–20); COMMIT [opcode 2,lease:u32,event:u32] (9). Read and verify status after every write. No ABORT command is sent by this client; disconnect on failure instead. No retries, writes without response, long writes, prepare/execute, subscriptions, remotely initiated ARM or terminal receipt.
- Only 1–4096 bytes allowed. Transfer takes 2 + ceil(n/10) acknowledged writes and 3 + ceil(n/10) status reads, excluding BLE setup. No measured throughput. Future higher-MTU optimization requires firmware support, not assumed by browser.
- READY means temporary staging complete and CRC matched according to the remote status, not durable storage or console receipt. Leave connection open after READY; user can disconnect, which may clear RAM. Browser/OS normal GATT negotiation occurs during discovery.

## Running prototype only after qualification

Use Chrome/Edge on Windows over a secure context (local loopback can be served using `python -m http.server 8765 --bind 127.0.0.1` in this directory and visiting http://localhost:8765/), or supported Android Chrome via trusted HTTPS. Source not deployed. Do not use plain LAN HTTP; Android/browser support varies. Actual test requires separately authorized experimental adapter and local arming provider. Confirm exact own device name, isolation, custom endpoint; select test file and approve before send. The page closes connection on transfer failure; late browser operations can still complete, so data delivery may be uncertain after failure. Close page and restore controller only after disconnect. This is not a substitute for physical safety or stock firmware recovery.

## Test

`node plm04/client/test.cjs` executes 39 scenarios against the real client core via injected mocks, including exact 1–4096-byte payload recovery, standard CRC32, minimum ATT value limit, status before and after every write, no writes for stock/missing UUIDs or unarmed/busy/malformed status, stop-on-error/timeouts, and private-only discovery. No actual radio or native browser hardware exercised. A root-level cross-language harness can import client.js and pass characteristic mocks backed by the firmware parser. Client API exported as `transfer({control,data}, payloadUint8Array, {approved:true, isolated:true, customFirmware:true, expectedName, actualName, event, isConnected, timeoutMs})`; the UI is responsible for disconnect on rejection. This model cannot establish device identity beyond user selection and exact name, and the local firmware gate is authoritative.
