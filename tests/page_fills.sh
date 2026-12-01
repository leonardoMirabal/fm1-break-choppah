#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The pack builder's fills (app/site/breaks.html, chpk.js) in Chrome: a sample in, cut as a fill, the pack's FILL
# chunk (docs/PRD_FILLS.md) out and back in. Needs node and Chrome (CHROME=path); puppeteer-core as
# tests/page_send.sh installs it.
#   tests/page_fills.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/page_fills
mkdir -p "$O"
[ -d "$O/node_modules/puppeteer-core" ] || (cd "$O" && npm init -y >/dev/null && npm i --silent puppeteer-core@23)
cp tests/page_fills/run.mjs "$O/page_fills.mjs"
python3 - "$O/turn.wav" <<'P'
import sys, math, struct
# two bars of clicks at 120 BPM: a fill's own little turn
rate = 44100
n = int(4 * 60 / 120 * rate)
y = [0.0] * n
for b in range(8):                        # eight hits, the last two a flam
    at = int(b * n / 8)
    for i in range(int(0.05 * rate)):
        y[at + i] += 0.6 * math.exp(-i / (0.01 * rate)) * math.sin(2 * math.pi * 180 * i / rate)
pcm = b"".join(struct.pack("<h", max(-32768, min(32767, int(v * 32767)))) for v in y)
with open(sys.argv[1], "wb") as f:
    f.write(b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, 2 * rate, 2, 16) + b"data" + struct.pack("<I", len(pcm)) + pcm)
P
PORT=8769
python3 -m http.server $PORT -d app/site >/dev/null 2>&1 &
SRV=$!
trap 'kill $SRV' EXIT
sleep 1
R=$(cd "$O" && node page_fills.mjs "http://localhost:$PORT/breaks.html" "$(pwd)/turn.wav" || true)
echo "$R"
echo "$R" | grep -q '"ok":true' && echo "page_fills: a fill cut, the pack's FILL chunk out and back in" || { echo "page_fills: FAILED"; exit 1; }
