#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# External MIDI clock: fitted USB timestamps, no-Start transport pickup and long-run tempo stability.
# Needs ./build.sh --host.
set -e
cd "$(dirname "$0")/.."
mkdir -p app/build/scenarios
status=0
app/build/host/choppah_host tests/scenarios/midi.txt app/build/scenarios > app/build/scenarios/midi_clock.log 2>&1 || status=$?
if [ "$status" -ne 0 ] || grep -Eq "EXPECTATIONS FAILED|^FAIL" app/build/scenarios/midi_clock.log; then
    grep FAIL app/build/scenarios/midi_clock.log
    cat app/build/scenarios/midi_clock.log
    exit 1
fi
echo "midi_clock: clock in/out, no-Start pickup, long-run tempo and BLE route"
