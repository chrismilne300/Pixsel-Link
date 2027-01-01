# PLM06 — receiver retry and preservation qualification (2027-01-01)

Parent: 7d2902d8c56f3e2ceb49dce47e91f2326c9bd120 (PLM05 protected).
This branch adds offline tests and planning only; no firmware changes, hardware access, or flash authorization.

## Recovered completed work

Console receiver 6868db7bbb1c2d1093ab98b3b27b63c0eee95477 (one commit after previous pin 7807f65). Host and original 68000 emulator CI 52603312732 both passed: 39 scenarios, 19 fixtures, 63 blocks, 14089 bytes; target context 4668 B, receiver object text 2178 B, SHA256 text 1060 B. Most recently accepted Offer survives repeated Commit until replacement/finalization. Post-finalization Commit is deliberately rejected; integration must retain acknowledgement/retry state separately, not equate RAM staging with persistence.

Existing firmware parser aff553c810a8341b9947dd0965e103e8244752d2, client b81ab729ef9143b8badcbacbad36b82738aa3fff, approval 8e8afd854332159cab184470f6641497c2c228cb and recovery eb33a22766de849925665380f4d7b7d1964e6520 unchanged. CI reuses prior PLM04/05 tests.

## Next verified tests (host only, synthetic)

- Exhaustive receiver_audit.py: every supported length 1..4096, 31830 PLF1 blocks, 1448694 fragments, 8390656 exact bytes, compared against existing PLM02 reference mailbox/receiver and PLM03 bridge. Reordered blocks/fragments, repeated commits/receipts, end-of-event range, no partial visibility, SHA256.
- Independent retry_matrix.py: 52 deterministic file/restart scenarios, 220 blocks, 53016 exact bytes; 660 repeated Commit, 220 incomplete Commit, 168 delayed previous Commit, 104 full erasures. Explicit cancellation and fresh local restart. These are application-level test cases, not measurements of physical radio or controller-port timing.
- Exact reused receiver blobs: receiver.c 8163f91ab0144614a5f5b09902c0ae4addc00196; receiver.h f90cffeb42f592c508e62b7beb08bebd0095162e; sha256.c 6ceced243d776900445fbc2ff2f737d0b19f9012; PLM03 file_bridge.py 36368a9a471b0e7798e401e213560af92875ea13. No copies committed.

## Port and recovery gates

Existing PLM02 wired gate b86c41f3e87952435c31ab0bb09e61228afd9968 and PLM03 UART model ee21ef4083e1f4be5c9e26152330c70ba860fae3 are reference reuse points, not verified reverse physical delivery. The existing carrier model is console-originated, 32-byte request/prior-slot response. Native Genesis worker shares registers; an idle other port does not prove isolation. No pin changes or transport-mode assumptions.

A 4096-byte file expands to 15 PLF1 messages (14 x 471 + 295 = 6889 bytes), requiring a theoretical 57.4 s just for the ASCII payload at 1200 bit/s 8N1, excluding framing/retries/request overhead. This is a model-based lower bound, not measured hardware timing. Existing 60-second test lease cannot be presumed suitable for full delivery. Separate acceptance by RAM mailbox and eventual game receipt; do not change lease or physical parameters until measured and reviewed.

Stock-preservation matrix (qualified spare first, explicit approval): unchanged baseline versus experimental-disabled versus enabled-unarmed versus authorized opt-in. Boot, Elves 2 reconnect, 3/6-button, Mega Mouse motion/buttons, existing mappings across restart, Team Player and dual-port modes where supported, read-only configuration, cancellation and stock fallback; OTA only with separately qualified recovery and consent. Compare latency and timing. No stock regression demonstrated on real hardware yet.

Exact adapter revision, installed binary, recovery package, flash capacity, secure boot/encryption remain unknown. Stock configuration link does not provide verified authenticated peer and independent local approval. No production authorization provider. Do not use existing BOOT gestures or assume port isolation. Keep current adapter unchanged. Request unpowered exterior photos of front/back, ports/labels and purchase listing; redact private identifiers. No opening, auxiliary connections, reset, update or writes needed.

Next: offline acknowledgement lifecycle and timing budget, then qualified spare physical test plan once hardware/recovery and authorization are proven. No installable download.
