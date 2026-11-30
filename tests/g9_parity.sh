#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# G9 (PRD_MATHCORE_GROOVE §17, issue #22): the scene's controls over groove events, the browser's and the firmware's the
# same. tests/engine/g9_shape.c prints brk.c's mc_ev_shape over a grid (seeds, lanes, records, steps, positions, the
# ghost / accent / articulation flags, DENSITY around its edges, CHAOS); mathcore.js evShapeCode must give every line.
#   tests/g9_parity.sh
set -e
cd "$(dirname "$0")/.."
O=build/g9_parity
mkdir -p "$O"
CC="${CC:-cc}"
"$CC" -std=c99 -O2 -Wall -Iapp/dsp tests/engine/g9_shape.c app/dsp/brk.c app/dsp/brk_fx.c app/dsp/adpcm.c \
    app/dsp/brk_math.c -lm -o "$O/g9_shape"
"$O/g9_shape" > "$O/c.txt"
node --input-type=module - "$O/c.txt" <<'N'
import { readFileSync } from "node:fs";
const M = await import(process.cwd() + "/app/site/mathcore.js");
const lines = readFileSync(process.argv[2], "utf8").trim().split("\n");
let bad = 0, kept = 0, gone = 0, rev = 0, sl = 0;
for (const ln of lines) {
  const [seed, l, i, e, pos, f, d, c, code] = ln.split(" ").map(Number);
  const js = M.evShapeCode({ seed }, l, i, e, pos, f, d, c);
  if (js !== code) { if (bad++ < 5) console.log(`FAIL ${ln}: mathcore.js ${js}`); }
  if (!code) gone++; else { kept++; if (code & 2) rev++; if (code & 4) sl++; }
}
if (bad) { console.log(`g9_parity: ${bad} of ${lines.length} differ`); process.exit(1); }
if (!gone || !rev || !sl) { console.log("g9_parity: the grid doesn't reach every outcome"); process.exit(1); }
console.log(`g9_parity: mc_ev_shape = mathcore.js evShape on ${lines.length} inputs (${gone} left out, ${kept} kept, ${rev} reversed, ${sl} another slice)`);
N
