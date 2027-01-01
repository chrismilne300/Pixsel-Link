# PLM07 offline final RAM receipt lifecycle

Additive reference model only, no physical transport, firmware, authorization
mechanism, persistent storage or wire encoding. It reuses PLM02 `Offer` and
PLM03 canonical frame parser/manifest. Local verified readout is an integration
precondition: the source can check byte count and SHA-256 but cannot establish
that arbitrary bytes originated in a finalized console receiver. A caller must
invoke `ReceiptSource.verified(actual_readout)` only after real local receiver
finalization and readout. The independent C receiver cross-check is separate.

## API and lifecycle

- `Attempt(game, first_event, manifest)` is a new process-local object identity
  for each fresh attempt, including restarts with identical metadata. It is not
  a secret, wire token, generation stored on hardware or authentication scheme.
- `Sender(attempt, frames)` validates canonical frames against the full
  manifest and accepts `staged(offer, attempt)` from the trusted local test
  orchestration context. The offer must match the existing PLM02 metadata.
  Block-stage receipts are idempotent; all blocks staged is not confirmed.
- `ReceiptSource(attempt).verified(data)` returns one immutable metadata-only
  `RAM_VERIFIED` receipt after exact length and digest verification.
  `retry(attempt)` returns that same receipt for the exact active local
  attempt, even though the existing C receiver rejects further Commit after
  its finalization. No payload retained in the receipt source.
- `Sender.accept(receipt)` only succeeds for all blocks staged and matching
  final receipt metadata/exact local attempt. Delayed duplicate final receipts
  can be consumed without altering payload or repeating finalization. A final
  receipt arriving before all stage acknowledgments is rejected until retry.
- `cancel()` on both contexts invalidates local retry and accepted state.
  Caller must cancel/clear actual receiver separately. Fresh attempts never
  accept old stage acknowledgments or final receipts because object identity
  differs. If an earlier receipt was already handed out, source cancellation
  alone cannot retract that observation; coordinating cancellation over a
  distributed link requires future transport design. A receipt means
  **verified RAM at the earlier finalization**, not current presence,
  authenticated delivery, flash, SD write or durable persistence.

## Verification

Input blobs recovered and checked with `git hash-object`:

- PLM02 reverse/model.py: 155069fc2d93d24e49d018a9ebbce2ecf5167d0a
- PLM03 file_bridge.py: 36368a9a471b0e7798e401e213560af92875ea13

Run using a pinned repository checkout containing PLM02 and PLM03:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 test_receipt_lifecycle.py /path/to/checkout
```

Three unittest groups, including 52 deterministic file cases with shuffled
blocks/fragments and legacy receiver/assembly, exact 53,016 bytes across 220
blocks, duplicate and late responses, and terminal-cancellation phases:

```
PASS receipt lifecycle: files=52, blocks=220, bytes=53016, duplicate_stage=220, duplicate_final=156, delayed_stage=104, delayed_final=156, cancellations=56, premature=52
```

The fresh-attempt cases explicitly reuse the same game/event/manifest
metadata; the test exercises synthetic local context identities, not replay
resistance or synchronization on physical hardware. Cancellation clears
the local stage/receipt metadata; Python object deletion does not constitute
RAM zeroization. The existing C receiver still owns its actual RAM clearing.

Do not infer a physical carrier, production approval, or flash readiness
from this model.
