#!/usr/bin/env bash
set -euo pipefail
base="$(cd "$(dirname "$0")" && pwd)"
firmware="$(realpath "$1")"
temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT
cc -std=c11 -O1 -g -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
  -I"$firmware" "$base/approval.c" "$base/test_approval.c" "$firmware"/{att_dispatch,wire,mailbox}.c -o "$temp/test_approval"
"$temp/test_approval"
