#!/bin/sh
set -eu
cd "$(dirname "$0")"
bin=$(mktemp)
trap 'rm -f "$bin"' EXIT HUP INT TERM
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
 wire_gate.c test_wire_gate.c ../historical_lab23/transport.c ../historical_lab23/link.c ../console/pl_client.c -o "$bin"
"$bin"
