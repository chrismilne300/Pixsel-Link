# Pixsel Link Lab23 — session discovery extension
Experimental, not a production or frozen protocol. All Lab22 message and HID formats remain unchanged. See PROTOCOL_LAB22.md.

Console sends type 0x13, empty payload, query sequence chosen by caller (does not consume a command sequence). Adapter replies type 0x7f, same query sequence, 10-byte payload:

| Offset | Content |
|---|---|
| 0 | echoed type 0x13 |
| 1 | status 0 (success) |
| 2–5 | current configured session ID, big endian |
| 6–7 | next command sequence (1 if fresh; 0 if exhausted) |
| 8 | extension revision 1 |
| 9 | 1 if sequence exhausted, 0 otherwise |

Read-only query does not enqueue, reset, acknowledge, or alter a session. Malformed payload rejected. Not authentication, discovery of endpoint availability, or automatic negotiation. Diagnostic checks CRC16, session 1 (matching Lab22 Java endpoint), revision, exhaustion flag and sequence budget before sending. The adapter retains legacy first-sequence behavior for older clients. Concurrent clients are not supported.

## Console diagnostic behavior
Reads raw UTF-8 fixture from cartridge at 0x8000 (u16 big-endian byte count then bytes; 1–500). Computes CRC32 and generates each 32-byte fragment/commit at runtime; game ID 7 and event ID 12345 are fixed diagnostic IDs. No frame fixture replay. Waits for acceptance and polls terminal delivery for every fragment/commit. Bounded retries: up to four BUSY acceptance attempts and 16 pending-status queries; immediate failure on malformed response, timeout, unknown/failed status. Not a general game library yet, no full resend after terminal failure, no automatic allocation/persistence of event IDs, no asynchronous game-loop integration. RAM scratch 0xff0010–0xff0015 and 0xff0100–0xff0213, stack at top of RAM; requires allocation review before integration into games. Dedicated virtual peripheral mode only.
