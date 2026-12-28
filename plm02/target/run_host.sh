#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
cc -std=c11 -Wall -Wextra -Werror -Dmain=plm_test_main -c master-integration/console/test_client.c -o "$out/tests.o"
cc -std=c11 -Wall -Wextra -Werror plm02/target/probe.c master-integration/console/pl_client.c master-integration/historical_lab23/{link,transport}.c master-integration/photo/pl_photo.c "$out/tests.o" -o "$out/probe"
"$out/probe"
