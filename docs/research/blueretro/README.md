# Pixsel Link — BlueRetro transport research

This section records controlled investigations into communication between Android, BlueRetro and original Mega Drive hardware (including the Nomad external controller port).

## Checkpoints

| Checkpoint | Disposition |
|---|---|
| [Lab18 — 18 December 2026](Lab18_Investigation_2026-12-18.md) | Source and trace investigation complete; exact Android pairing failure remains unconfirmed. |
| Lab18A | Next: diagnostic-only Android build and synchronized Android/BlueRetro captures. Not implemented. |

## Development constraints

- Preserve the working Elves 2 wireless Mega Mouse configuration and Lab17 Nomad Port 2 receiver.
- Prioritize unrooted Android and existing firmware.
- No firmware flashing, device-class or address spoofing, pairing-file deletion or hardware changes under this research checkpoint.
- Keep raw Bluetooth logs and vendor firmware archives outside GitHub; logs can contain sensitive identifiers and keys.
- Confirm actual controller data reaches Port 2 before attempting picture transfer.
- Record verified evidence separately from hypotheses and untested proposals.

Read the Lab18 report before beginning Lab18A. Do not repeat completed investigations or assume the BLE configuration service is a photo transport.
