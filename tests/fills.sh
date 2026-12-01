#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The fills (docs/PRD_FILLS.md): the built-in starter library is browsed, previewed and triggered, and a fill bridges
# a break change to the next break (tests/scenarios/fills.txt in the host simulator). Needs ./build.sh --host.
#   tests/fills.sh
set -e
cd "$(dirname "$0")/.."
mkdir -p app/build/scenarios
app/build/host/choppah_host tests/scenarios/fills.txt app/build/scenarios > app/build/scenarios/fills.log 2>&1 || true
if grep -q "EXPECTATIONS FAILED\|^FAIL" app/build/scenarios/fills.log; then grep FAIL app/build/scenarios/fills.log; exit 1; fi
echo "fills: the catalogue, the preview, the trigger and the bridge to the next break"
