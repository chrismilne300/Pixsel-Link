# PLM04: BlueRetro ATT adapter and actual sender/parser interoperation

Base: PLM03 master 64899c8ef3ef6bcc539ff129bf467206fe3ee884. No production firmware image installed.

## Chosen approach
Use BlueRetro's configuration-side BLE role on upstream ddfc31be1fa14a53bfea5b0afd38305c12d5724d (matches reported firmware suffix, not proof of binary identity). Reuse native ATT/HCI response functions rather than controller impersonation. Experimental service has its own handles, buffers and opt-in build flag. Original memory-card storage, OTA and settings remain independent.

Prototype wire contract, not production allocation: service 56830f56-5180-fab0-314b-2fa176799b00; control suffix 01 READ+WRITE, data 02 WRITE. ATT MTU23, values <=20 bytes, 10-byte lease/event/offset header, at most 10 data bytes per write. Control begin/commit/abort, 18-byte status. CRC32 integrity, not authentication. Approved local provider must bind lease to actual authorized connection; currently target provider is absent (default-denied). No remote activation. READY is not durable console receipt. Browser device-name match is not cryptographic identity.

## Master integration tests (host)
Actual client JS and firmware C ATT dispatcher in separate processes with a test shim. Shim supplies trusted local simulated arm; this is NOT part of target firmware. Sends characteristic operation values into Read Request and Write Request dispatcher, independently checks complete READY payload.
- 11 successful binary lengths: 1, 9, 10, 11, 19, 20, 21, 255, 256, 3584, 4096 bytes.
- 15 cross-language scenarios (unarmed, corrupt payload, interrupted writes, stock UUID refusal), 8282 exact binary bytes, 855 successful write operations. No actual BLE.
- Exported READY test buffers fed into unchanged PLM03 binary bridge and PLM02 reference receiver; 11 simulated handoffs, 37 mailbox messages, 8282 bytes. Lost receipt + reconnect simulated. Not live wired handoff or storage.
- Baseline PLM02/PLM03 core unchanged. Prior 68000 tests do not qualify complete new ATT model on ESP32.

## Release gates
1. Verify physical stock discovery without stock writes and identify exact board/rollback image.
2. Compile guarded candidate for exact HW1 Genesis target, compare disabled build against stock. Confirm original pad/mouse/config/OTA.
3. Qualify trusted local approval, pairing identity/authorization, lease expiration, disconnect and native owner revocation with actual controller timing. Until then opt-in firmware not operational file receiver.
4. Read back RAM-only test payload with no persistent write; then qualify physical controller-port ownership and reverse transport.
5. Do not flash production adapter without exact recovery, safe rollback and explicit authorization.

## Independent checks
- Firmware candidate commit aff553c810a8341b9947dd0965e103e8244752d2, standalone host parser/dispatcher sanitized test: 4096 full transfers, 840910 chunks; 4128-byte context. Actual target build pending at this checkpoint; no local arm provider integrated.
- Browser client commit b81ab729ef9143b8badcbacbad36b82738aa3fff; client.js blob 8087a24fb8c7dbc14d5c3d922a26f0b901e72543. 39 tests in CI 52600150778.
- Stock preservation audit commit d1c2313376775952c8ddaaeba8ba3b7c634177e7: 30 pinned upstream blobs, 30 inserted lines in three files, no deleted lines, feature-off source equivalence after guard removal; 9 unit tests. Not binary equivalence. Stock handle-less EXEC_WRITE can save stock configuration (even if a private prepare request was rejected), so client uses only short write-with-response, no prepare/execute. No hardware recovery image yet.

## Verified checkpoint (29 December 2026)
- Combined master CI 52600782294, job 162765813285: success; logs confirm 15 cross-language cases, 11 reference handoffs, 8282 bytes each, original regressions passed. Code commit 03bca7346f7e31d820cc8cb078b1dda40e31429a.
- Firmware CI 52600636270: host job 162765308238 success, three ESP32 build jobs pending at report time; consult run for later completion. Source patch exact commit aff553c810a8341b9947dd0965e103e8244752d2.
- Independent audit head 362956087e05c0947914b3f9ecb8c3d1b8229df1, CI 52600773247 succeeded against exact firmware patch. 30 upstream blobs, 9 guard tests, 3 stock files / 30 additive lines, no deletions.
- No actual hardware connected, no install or data write. C test shim arm/READY readout is an artificial trusted interface, not exposed by target hook.

### Target build dependency recovery
Initial ESP32 build run 52600636270 failed before compilation on missing upstream darthcloud/liblfds7.1.1 repository. Historical successful Lab18K run 50837263523 used gitlink da3494fef10df4681e267d8b2b8cce2c90d5a9fa. Verified exact commit at both swift-nav/liblfds7.1.1 and topecongiro/liblfds7.1.1 via GitHub. Firmware CI retry commit af9456f4ce26e80529330b9b9bc7c60c75104d78 changes workflow/docs only, selects swift-nav mirror and verifies exact gitlink and checkout SHA; original firmware/parser source unchanged. Retry 52601149370 in progress. No target compile or flash claimed pending verified results.
