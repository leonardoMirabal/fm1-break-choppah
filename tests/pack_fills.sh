#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# A pack's fills (docs/PRD_FILLS.md): a v2 bank with a FILL chunk (app/site/chpk.js, as the builder sends it) written
# into the data area, the FM-1 reads it: the pack's fills join the built-in ones in the catalogue, the one shown is the
# pack's, and it plays. Needs ./build.sh --host first.
#   tests/pack_fills.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/pack_fills
mkdir -p "$O"
H=app/build/host/choppah_host
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { writeFileSync } from "node:fs";
const o = process.argv[2];
/* a break (a bar of silence as ADPCM) and a fill: one bar, 120 BPM */
const brk = { name: "PACK BRK", bpm: 120, rate: 22050, len: 22050, slices: [0, 22050], data: new Uint8Array(11025) };
const fill = { id: 0x5041434B, name: "PACK FILL", rate: 22050, len: 22050, bpm: 120, beats: 4, level: 100, pitch: 0,
  data: new Uint8Array(11025) };
const meta = { id: P.uuid(), name: "FILLS", author: "CI" };
const bank = P.buildBankV2([brk], [{ tag: "FILL", data: P.fillChunk([fill]) }]);
writeFileSync(`${o}/bank.bin`, bank);
console.log(`pack_fills: the bank ${bank.length} B, its FILL chunk ${P.fillChunk([fill]).length} B`);
N
{ printf 'wait 2600\ndata %s/bank.bin 0x97000\nreboot\nwait 4000\n' "$PWD/$O"
  printf 'expect fill_n 2\n'   # one built in (SNARE TURN), the pack's

  printf 'expect page 9\n'      /* a pack is in: ARP opens on its PACK tab */
  printf 'tap HOME\nwait 250\n'  /* HOME leaves ARP for PERFORM, then the parts: SPLIT, GENERATOR, LOOP, FILLS */
  printf 'tap HOME\nwait 250\ntap HOME\nwait 250\ntap HOME\nwait 250\ntap HOME\nwait 300\n'
  printf 'expect page 11\nturn ALGO 1\nwait 250\n'
  printf 'expect fill_sel 1\nexpect fill_id 17227\n'   # the pack's fill: id 0x5041434B
  printf 'turn K1 1\nwait 120\nexpect fill_state 2\nwait 1500\nexpect fill_state 3\n'; } > "$O/s.txt"
$H "$O/s.txt" app/build/scenarios > "$O/run.log" 2>&1 || { grep -E "FAIL|host:" "$O/run.log"; exit 1; }
grep -E "FAIL" "$O/run.log" && exit 1 || true
echo "pack_fills: a pack's fill joins the built-in ones and plays"
