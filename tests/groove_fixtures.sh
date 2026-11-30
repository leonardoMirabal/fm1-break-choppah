#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The golden CHPK groove fixtures (tests/fixtures/chpk, made and shared by choppah-hub: scripts/chpk-fixtures.mjs) through
# both parsers: chpk.js (the hub's and the builder's) and the firmware's (brk_mc_groove_ok, tests/engine/groove_check.c).
# Each must accept what the manifest accepts and refuse what it refuses (issue #11). One exception, by design: a slice
# past the pack's breaks is the file's mistake chpk.js refuses, the firmware can't know the breaks when the chunks come
# in, so it takes the chunks and leaves the event out when it comes (mc_lane_hit: a slice past the break playing).
#   tests/groove_fixtures.sh
set -e
cd "$(dirname "$0")/.."
O=build/groove_fixtures
mkdir -p "$O"
CC="${CC:-cc}"
"$CC" -std=c99 -O2 -Wall -Iapp/dsp tests/engine/groove_check.c app/dsp/brk.c app/dsp/brk_fx.c app/dsp/adpcm.c \
    app/dsp/brk_math.c -lm -o "$O/groove_check"
node --input-type=module - "$O" <<'N'
import { readFileSync, writeFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
const P = await import(process.cwd() + "/app/site/chpk.js");
const o = process.argv[2], dir = "tests/fixtures/chpk/";
const man = JSON.parse(readFileSync(dir + "manifest.json", "utf8"));
const RUNTIME = { "evnt-slice-16.chpk": "the firmware takes it: the slice is left out when it plays" };
let n = 0, bad = 0;
for (const f of man.files) {
  const b = new Uint8Array(readFileSync(dir + f.file));
  if (createHash("sha256").update(b).digest("hex") !== f.sha256) { console.log(`FAIL ${f.file}: its sha256`); bad++; continue; }
  /* the chunks as they are, unchecked (chpk.js's own reader refuses the bad ones) */
  const dv = new DataView(b.buffer, b.byteOffset), nch = dv.getUint16(6, true), ch = {};
  let at = 16;
  for (let i = 0; i < nch; i++) { const t = String.fromCharCode(...b.subarray(at, at + 4)), len = dv.getUint32(at + 4, true); ch[t] = b.subarray(at + 8, at + 8 + len); at += 8 + len + (-len & 3); }
  writeFileSync(`${o}/g.bin`, ch.GRUV || new Uint8Array(0)); writeFileSync(`${o}/e.bin`, ch.EVNT || new Uint8Array(0));
  const fw = execFileSync(`${o}/groove_check`, [`${o}/g.bin`, `${o}/e.bin`]).toString().trim();
  let js; try { P.parsePack(b); js = "accept"; } catch (e) { js = "reject"; }
  const want = RUNTIME[f.file] ? "accept" : f.expect;
  const ok = js === f.expect && fw === want;
  if (!ok) bad++;
  n++;
  console.log(`${ok ? "  ok" : "FAIL"} ${f.file}: chpk.js ${js}, firmware ${fw}${RUNTIME[f.file] ? ` (${RUNTIME[f.file]})` : ""}`);
}
if (bad) { console.log(`groove fixtures: ${bad} of ${n} wrong`); process.exit(1); }
console.log(`groove fixtures: ${n} files, both parsers as the manifest says`);
N
