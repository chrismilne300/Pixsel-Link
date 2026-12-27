#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sha256sum --check historical.sha256
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
javac --release 8 -d "$out" src/com/pixsel/phototransfer/*.java tests/com/pixsel/phototransfer/*.java
for t in GameEndpointTest LongMessagesTest ApprovedReportBridgeTest; do
 java -cp "$out" com.pixsel.phototransfer."$t"
done
