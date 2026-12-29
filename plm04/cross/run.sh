#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
firmware="$(realpath "$1")"
client="$(realpath "$2")"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -Wall -Wextra -Werror -I"$firmware" \
    plm04/cross/pipe.c "$firmware"/{wire,mailbox,att_dispatch}.c -o "$tmp/wire-pipe"
node plm04/cross/test_client.cjs "$client" "$tmp/wire-pipe" "$tmp/ready.json"
python3 plm04/cross/test_handoff.py "$tmp/ready.json"
