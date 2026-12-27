#!/bin/sh
set -eu
cd "$(dirname "$0")"
temp="$(mktemp -d)"; trap 'rm -rf "$temp"' EXIT
gcc -std=c11 -Wall -Wextra -Werror -fno-omit-frame-pointer -fsanitize=address,undefined -no-pie console/pl_client.c console/test_client.c historical_lab23/link.c historical_lab23/transport.c -o "$temp/test"
ASAN_OPTIONS=detect_leaks=0 "$temp/test"
