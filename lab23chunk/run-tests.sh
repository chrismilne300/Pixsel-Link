#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
(cd ../lab23bridge && sha256sum --check historical.sha256)
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
javac --release 8 -d "$out" ../lab23bridge/src/com/pixsel/phototransfer/*.java ../lab23bridge/tests/com/pixsel/phototransfer/*.java src/com/pixsel/phototransfer/*.java tests/com/pixsel/phototransfer/*.java
for t in GameEndpointTest LongMessagesTest ApprovedReportBridgeTest BleChunkBridgeTest; do
 java -cp "$out" com.pixsel.phototransfer."$t"
done
