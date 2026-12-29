#!/usr/bin/env bash
set -euo pipefail
firmware="$(realpath "$1")"
client="$(realpath "$2")"
console="$(realpath "$3")"
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
common=(-std=c11 -Wall -Wextra -Werror -I"$firmware" -Iplm05/readback)
cc "${common[@]}" plm05/readback/{readback,pipe}.c "$firmware"/{wire,mailbox,att_dispatch}.c -o "$tmp/pipe"
cc "${common[@]}" -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie plm05/readback/{readback,test_bounds}.c "$firmware"/{wire,mailbox,att_dispatch}.c -o "$tmp/bounds"
"$tmp/bounds"
node plm05/readback/test.cjs "$client" "$tmp/pipe" "$tmp/ready.json"
python3 plm05/console-cross/handoff.py "$console" plm03/file_bridge.py "$tmp/ready.json"
