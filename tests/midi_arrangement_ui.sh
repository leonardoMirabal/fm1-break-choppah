#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# MIDI arrangement status/transport acceptance for issue #82. Needs ./build.sh --host first.
set -e
cd "$(dirname "$0")/.."
H=app/build/host/choppah_host
O=app/build/midi_arrangement_ui
mkdir -p "$O" app/build/scenarios
"$H" tests/scenarios/midi_arrangement.txt app/build/scenarios > "$O/run.log" 2>&1 || { cat "$O/run.log"; exit 1; }
if grep -Eq "EXPECTATIONS FAILED|FAIL" "$O/run.log"; then
    cat "$O/run.log"
    exit 1
fi
echo "midi_arrangement_ui: status, route, progress, loop, done/audio independence, stop recovery, pack replacement and invalid/empty states passed"
