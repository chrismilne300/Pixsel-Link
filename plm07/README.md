# PLM07 — application receipts and payload budget (2027-01-01)

Protected parent: 97e7b6fef7fcec8894d0504019db0736892d4f3b (PLM06). Its branch was unchanged and CI 53101866717 was green before this checkpoint. This stage is offline only; no adapter, phone app, console ROM, firmware access, pairing, controller behavior, or original transport changes.

## Exact reused components

- PLM05 receiver 6868db7bbb1c2d1093ab98b3b27b63c0eee95477: actual host C receiver, already verified in original M68000 CI 52603312732; context 4668 B. Exact receiver.c 8163f91ab0144614a5f5b09902c0ae4addc00196, receiver.h f90cffeb42f592c508e62b7beb08bebd0095162e, sha256.c 6ceced243d776900445fbc2ff2f737d0b19f9012.
- PLM02 reverse reference blob 155069fc2d93d24e49d018a9ebbce2ecf5167d0a and PLM03 file bridge blob 36368a9a471b0e7798e401e213560af92875ea13. Hashes matched recovered local sources.
- PLM04 firmware aff553c810a8341b9947dd0965e103e8244752d2, client b81ab729ef9143b8badcbacbad36b82738aa3fff, approval 8e8afd854332159cab184470f6641497c2c228cb and recovery eb33a22766de849925665380f4d7b7d1964e6520 unchanged. CI carries forward PLM04/05/06 tests.

## New offline application receipt model

Existing block staging and final receipt are distinct; no "delivered" status just because every block was acknowledged. Trusted local, serialized test owner creates an Attempt object. Its identity binds the current local lifecycle, not a device identity or wire authorization. The sender accepts only expected block acknowledgments for the exact attempt and a matching final RAM_VERIFIED receipt after all blocks have staged. Source consumes actual finalized readout, verifies full size and SHA-256, caches one metadata-only receipt, and allows idempotent repeat if a response is lost. Cancel clears model state; caller must independently erase actual receiver RAM. New attempt rejects old object even when file/offer identifiers match. Already-emitted receipts are historical verified RAM, not revocable proof of current availability, game consumption, persistence or authentication. No wire encoding or real transport is implemented. Production provider remains absent.

Local test: 52 files, 220 blocks, 53016 exact bytes with unchanged Python PLM02/03 reference, 220 duplicate stage acknowledgments, 156 duplicate final receipts, 104 stale stage rejects, 156 stale final rejects, 56 cancellations, 52 premature receipt rejects. Three unittest groups. Pure host model.

Independent application_receipts.py integration: existing C receiver via temporary local library, PLM02 mailbox and PLM03 bridge, receipt model, deterministic synthetic message (33 bytes), bitmap (512), sample game data (1024), and binary (4096). 4 confirmed files / 22 blocks / 5665 exact bytes, 8 cancelled attempts, 12 total attempts. Each completed attempt withholds the last stage response, rejects final confirmation until that response arrives, verifies the actual C readout, recovers a lost final response, rejects stale attempt responses and clears RAM on cancellation. No partial data exposure; all success means RAM only. Python host orchestration is not an installed game, device or 68000 receipt-lifecycle implementation.

## Transfer efficiency study, not a protocol change

60 synthetic size/content combinations round-trip via unchanged PLF1. 4096 bytes raw become 6889 bytes / 15 blocks / 702 fragments: about 57.4 seconds payload-only at **modeled** 1200 bit/s 8N1, before overhead. Trial host zlib compressibility with a hypothetical 48-byte metadata budget: repetitive examples 195–295 wrapped bytes, sparse 1057; pseudorandom 4 KB exceeds unchanged limit. 37/60 smaller, 22 same/expanded, 1 over cap in local runtime. Actual speeds not measured and no decompressor or new format implemented. No lease/mode changes or claims about true physical timing. See efficiency/README.md and recorded CSV.

## Hardware

See hardware/readiness.md. User's local Android GATT/advertise passes and stock OTA metadata read do not establish file delivery. Exact adapter/recovery and trustworthy production local approval remain unverified. Shortest next hardware input: exterior photos of disconnected adapter and original listing/model, no identifiers. Don't ask for another OTA screenshot, opening, resetting or flashing. After qualification on matching spare, first actual test should be a tiny synthetic payload; don't start at 4 KB. Original controller/mouse/mapping/config behavior must be measured separately. No installable download.

## Reproduction

In repo root after checking out exact console pin to console/:
- python3 plm07/receipt/test_receipt_lifecycle.py console
- python3 plm07/tests/application_receipts.py console plm07/receipt
- python3 plm07/efficiency/payload_budget.py plm03 --metadata-allowance 48

The PLM07 workflow keeps all prior immutable input pins and regression steps. 
