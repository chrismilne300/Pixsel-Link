# PLM07 application-payload efficiency audit (2027-01-01)

**Offline synthetic data measurement only.** No revised transport, wire format, decompressor, hardware access, firmware patch or configuration change. The existing PLF1 remains the only qualified format. Existing PLM03 `file_bridge.py` blob `36368a9a471b0e7798e401e213560af92875ea13` is reused unchanged.

## Existing overhead

The unchanged 282-byte binary block limit, 95-byte ASCII prefix and canonical Base64 produce the following actual PLF1 byte counts (measured with the existing `make` and round-tripped through `assemble`, not estimated). `fragments` counts the existing 10-byte application fragments, not radio packets. Seconds are a payload-only lower bound using the prior *modeled* 1,200 bit/s, 8N1 carrier assumption (10 bits/byte); there are no measured hardware speeds here. Carrier slots, request/response traffic, acknowledgments, retries and processing are excluded.

| Application bytes | PLF1 blocks | PLF1 bytes | Fragments | Modeled payload-only seconds |
|---:|---:|---:|---:|---:|
| 1 | 1 | 99 | 10 | 0.825 |
| 32 | 1 | 139 | 14 | 1.158 |
| 64 | 1 | 183 | 19 | 1.525 |
| 128 | 1 | 267 | 27 | 2.225 |
| 256 | 1 | 439 | 44 | 3.658 |
| 282 | 1 | 471 | 48 | 3.925 |
| 283 | 2 | 570 | 58 | 4.750 |
| 512 | 2 | 874 | 89 | 7.283 |
| 1024 | 4 | 1748 | 178 | 14.567 |
| 2048 | 8 | 3492 | 356 | 29.100 |
| 4096 | 15 | 6889 | 702 | 57.408 |

At 4096 bytes, 1425 bytes are repeated PLF1 prefix fields and 1368 are Base64/padding expansion: 2793 total extra bytes. Binary content is only 59.46% of the 6889 bytes. This confirms the earlier PLM06 57.4-second lower bound. Even a hypothetical overhead-free binary stream of 4096 bytes at that modeling assumption takes 34.13s; neither number determines real delivery timing.

## Application-only compression size study

A host zlib level-6 measurement is a proxy for possible compression savings, with 48 bytes of *hypothetical* metadata allowance added before the unchanged PLF1 wrapping. The allowance is represented by zero bytes solely for size testing; it is not a designed or implemented manifest. Host zlib round trips verify exact test data, and PLF1 `assemble` verifies each tested blob. The raw fallback is always measured. Twelve sizes (1, 32, 64, 128, 256, 281, 282, 283, 512, 1024, 2048, 4096) times five synthetic patterns = 60 cases; the test does not assume real games compress similarly.

| 4096-byte synthetic data | zlib bytes | Trial app bytes incl. allowance | Trial PLF1 bytes | Reduction vs raw | Payload-only seconds |
|---|---:|---:|---:|---:|---:|
| Zeros | 26 | 74 | 195 | 97.17% | 1.625 |
| Repeating tile pattern | 73 | 121 | 259 | 96.24% | 2.158 |
| Repeating synthetic game notes | 102 | 150 | 295 | 95.72% | 2.458 |
| Sparse bytes | 531 | 579 | 1057 | 84.66% | 8.808 |
| Pseudorandom bytes | 4107 | 4155 | Over 4096 app cap | N/A | N/A |

37/60 cases shrink, 22/60 tie or expand and 1/60 exceeds the unchanged app cap at default allowance. Compression cannot guarantee improvement. The first measured sizes where trial wrapping saves bytes are 64 for zeros, 128 for tiles/text/sparse, and none for random (not universal break-even points). The zero-allowance test is an optimistic bound, not a usable format. Metadata sensitivity totals:

| Allowance (bytes) | Smaller cases | Tie/expand cases | Over-cap cases |
|---:|---:|---:|---:|
| 0 | 41 | 18 | 1 |
| 48 | 37 | 22 | 1 |
| 96 | 33 | 26 | 1 |
| 128 | 32 | 27 | 1 |

Local runtime reports `zlib.ZLIB_RUNTIME_VERSION = 1.4`. Other runtimes may emit different compressed lengths. The direct raw PLF1 measurements and integrity checks are version-independent; exact compression byte figures are local observations only.

## Reproduce

From the repository root using the existing bridge and Python standard library:

```
python3 plm07/efficiency/payload_budget.py plm03 --csv /tmp/plm07_payload_budget.csv
python3 plm07/efficiency/payload_budget.py plm03 --metadata-allowance 96
```

Both use only deterministic synthetic inputs. No native console binary, decompressor, new format or network API is produced.

## Recommendation

Keep the existing raw PLF1 path unchanged for compatibility; start with tiny synthetic game-owned data in future *qualified* measurement rather than a full 4 KiB. The compression study suggests that application data such as repetitive notes or tile maps may offer savings, but does not settle whether a new application container is worthwhile. It would require separate format/version consent, raw fallback, bounded output/decompression memory and CPU qualification on the 68000, original-data digest verification, explicit local approval, full acknowledgement lifecycle and measured physical timing. Do not assume current receiver decodes compressed game data. Do not loosen the 60-second lease or change wired modes based on these lower bounds. Existing adapter/firmware stay untouched.
