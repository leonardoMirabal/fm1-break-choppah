# CHOPPAH — status snapshot of the feature PRDs

**Snapshot 2026-12-01** · firmware source audited at `369f00c` (the fills' work follows it; the hub is not audited
here) · hub `profikid/choppah-hub` main at
`aace3c1` · hardware: the M-VAVE FM-1 (JieLi AC791N, the package's product `FM-1_8600`), CHOPPAH 1.9 as on
choppah.app/beta (the fills are the 2.0). Issue #12. This file is the one place each requirement's state is read from; the PRDs' own status
lines point here and say nothing that disagrees with it. When something changes, change it here, with a date.

| State | Means |
| --- | --- |
| **HW** | Passed on a physical FM-1, with the record (firmware SHA, the device, the log or recording) in `docs/HARDWARE_CHECK.md` |
| **HOST** | In the source and held by an automated test that runs in CI (engine tests, host scenarios, node tests) |
| **SRC** | In the source; no automated test holds it |
| **HUB** | The hub's side (choppah-hub), held by the hub's own tests; listed here so the PRD reads whole |
| **OPEN** | Not built, or built and not passing |
| **DEF** | Deferred, or changed / superseded by a later decision (the row says by what) |

**No requirement is HW yet.** Nothing in either repository records a physical FM-1 acceptance run; every P0 that
needs the device (timing, CPU, memory, no-pop flash writes, long soaks) is HOST at best and stays release-blocking
until `docs/HARDWARE_CHECK.md` (issues #7, #9, #10) is run and recorded.

**Last recorded build budget** (1 Dec 2026, GLITCH, DOUBLE in HALF SPEED, SCRATCH, `a64ac7b`): image 561,720 of 581,564 B (19,844 left);
`.data+.bss` 97,020 of 98,304 B (1,284 left: the waveform caches moved to the pool); `.ram_text` 17,288 of 32,768 B; pool 315,176 of 344,064 B. The host bench (`tests/engine/bench.c`): the break's
voice 5.4 µs a 256-sample block on the host, the four groove lanes about +1 %, the groove's own work about +10 %; the
device's factor is unknown (#9).

## The pads: GLITCH, DOUBLE and SCRATCH (PRD.md 8.1a)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| PD-001 | P1 | DOUBLE (HALF SPEED's MODE): the loop x2 x3 x4 on the grid, CHOP or SPEED, back in phase | HOST | engine `test_double_scratch` (2X and 4X slices a step, the slice at twice the step, in phase let go, SPEED twice the speed, HALF still half); 1 Dec 2026 |
| PD-002 | P1 | DOUBLE's picture | HOST | `tests/scenarios/pads.txt` (`p_dbl`, `p_dbl3`); 1 Dec 2026 |
| PD-003 | P1 | SCRATCH: the hand stops it, ALGORITHM moves it either way, the other black keys cut, let go it spins back on the beat | HOST | engine `test_double_scratch` (silent stopped, forward and back, behind where it was, a black key cuts and is no pad, back at speed and on the beat); on the device (the feel of the knob, the level against its speed): OPEN, `docs/HARDWARE_CHECK.md`; 1 Dec 2026 |
| PD-004 | P1 | SCRATCH's picture | HOST | `tests/scenarios/pads.txt` (`p_scratch`, `p_scratch_back`, `p_scratch_cut`); 1 Dec 2026 |
| PD-005 | P1 | GLITCH: the parts on the grid, each its treatment, quantised, back in phase | HOST | engine `test_glitch` (AMOUNT 0 and 100, another pattern, quantised to the next part, a STUT stays on its 1/32, a REV runs backwards, in phase let go); the sound on the device: OPEN; 1 Dec 2026 |
| PD-006 | P1 | GLITCH's picture | HOST | `tests/scenarios/pads.txt` (`p_glt_wait`, `p_glt`, `p_glt16`); 1 Dec 2026 |
| PD-007 | P2 | DUB's feedback to 116 % | HOST | engine `test_dub` (after 30 bars of silence: 95 % keeps ~3 % of its echoes' level, 116 % ~21 %, never past full scale); 1 Dec 2026 |
| PD-008 | P1 | RANDOM's MODE: SHUFFLE, DRIFT (within RANGE), TWIST (REV, RPT, X2) | HOST | engine `test_random_modes` (DRIFT +-2 never out of range, the status's slice the one sounding, TWIST 100 % twists); the sound on the device: OPEN; 2 Dec 2026 |
| PD-009 | P1 | RANDOM's three pictures (roulette, jumps, reels) | HOST | `tests/scenarios/pads.txt` (`p_rnd`, `p_rnd_drift`, `p_rnd_twist`); 2 Dec 2026 |

## The FX page's accordion (PRD.md 8.2a)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| A-49c | P1 | One list: CHAIN, each slot and its parts; FX the next slot | HOST | `tests/scenarios/fxchain.txt` (the parts, on to slot 3, FX to slot 4, back to CHAIN), `fxviews.txt`, `mbcomp.txt`, `pages.txt`; 2 Dec 2026 |
| A-49d | P1 | Open is on: SEL + FX opens and folds; the open slot's picture, levels and parts; MB COMP's view | HOST | `tests/scenarios/fxchain.txt`, `fxviews.txt`, `mbcomp.txt` (screens); 2 Dec 2026 |
| A-49e | P1 | A mix ring for every slot; K4 the mix; CHAIN's K1–K4 the slots' mixes | HOST | `tests/scenarios/fxchain.txt` (CHAIN's K1 to 50 %: `fx1_mix`); 2 Dec 2026 |
| A-49f | P1 | MOD: RATE DEPTH TARGET, the mix on K4, SHAPE on PRESETS | HOST | `tests/scenarios/fxviews.txt` (the FILTER's MOD); `fx_shape`; 2 Dec 2026 |
| A-49h | P2 | MB COMP in the theme's three colours; the reduction's heat | SRC | the screens of `mbcomp.txt` (`app/docs/img/screen-mbcomp*.png`); 2 Dec 2026 |
| A-49g | P2 | The tab bar's chain at a glance; no waveform on FX | SRC | the screens of `fxchain.txt`; 2 Dec 2026 |
| A-49i | P1 | Six chain slots: 5 and 6 appended to the settings, all slots' state in the pool, slim lines, SEL + K1 / K2 on CHAIN, CC 102–109 | HOST | `tests/scenarios/bandgate.txt` (slot 5 and 6, CHAIN's SEL mixes: `fx5_mix`, `fx6_mix`, the MB COMP view, the MIXER), engine `test_band_gate` (slots 5 and 6 sound); the build (with the recorder): image 577,064 B, RAM 97,196 B, pool 333,032 B (8 KB spare kept). On the FM-1: the load with six heavy slots, #9; 2 Dec 2026 |
| A-49j | P1 | BAND GATE: keyed on an octave band; LEVEL, DUCK, STEP, SLICE; ALL, BAND, BELOW, ABOVE | HOST | engine `test_band_gate` (LEVEL shut and open, DUCK, BAND leaves 8 kHz, ABOVE shuts it, STEP only on its 16ths, SLICE on a snare), `tests/scenarios/bandgate.txt` (`bg_trig`, the screens); host cost as PUNCH's. Ears on the FM-1: OPEN; 2 Dec 2026 |

The accordion's cost (2 Dec 2026, on `8068c7a`): image 564,224 B (+2,344; 17,340 left), `.data+.bss` unchanged
(97,020), `.ram_text` unchanged. Its pictures are drawn in the main loop (about 500 points of `x_plot` a frame, ~15
frames a second while a slot is open): the device's frame time is not measured yet (#9).

## ROUTE (PRD.md 8.5)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| A-50 | P1 | Four sources on buses of their own | HOST | engine `test_route` (FILLS, LOOPS, SHOTS, the BREAK, each alone); `route.txt` (`meter_fl`, `meter_sh`); 2 Dec 2026 |
| A-51 | P1 | IN AT: in at a slot, through every slot after it | HOST | `test_route`: LOOPS in at 1 through its low-pass, in at 2 past it; the BREAK in at 2; `route.txt`; 2 Dec 2026 |
| A-52 | P1 | WET: the share through, the rest around; OVL ROUTE's saves | HOST | `test_route`: WET 0 around, 50 % half; `route.txt` (SAVE, reboot); 2 Dec 2026 |
| A-53 | P1 | SEND into DELAY and REVERB | SRC | `app_render`; by ear on a device: OPEN |
| A-54 | P1 | DJ per source | HOST | `test_route`: FILLS through the DJ filter when asked; `route.txt`; 2 Dec 2026 |
| A-55 | P1 | MASTER: PADS, OUT, FX, CLICK | HOST | `test_route`: OUT −6 dB halves it; `route.txt`; 2 Dec 2026 |
| A-56 | P1 | The ROUTE page | HOST | `tests/scenarios/route.txt` (screens), `mixer.txt`; `tools/sr_audit.sh` 0 / 0; 2 Dec 2026 |
| H-001 | P1 | HOME's parts under the waveform (a row of parts, the open one full size) | HOST | `tests/scenarios/ui.txt`, `split.txt`, `home.txt` (screens); `tools/sr_audit.sh` 0 errors; 6 Dec 2026 |
| H-002 | P1 | SELECT walks HOME's parts and their items | HOST | `tests/scenarios/split.txt`, `home.txt`; 6 Dec 2026 (the fills out) |
| H-007 | P1 | SELECT the menu, ALGORITHM the tempo, on every page (SCRATCH: the jog) | HOST | `controls.txt` (tempo, GLOBAL's parts), every scenario's menu turns; 6 Dec 2026 |
| H-008 | P1 | PRESETS the break on HOME, ARP, ENV, EDIT, GLO; their old jobs on SEL + PRESETS | HOST | `controls.txt` (EDIT), `arp.txt`, `mathcore.txt`, `tests/layer_controls.sh`; 6 Dec 2026 |
| H-003 | P1 | PRESETS changes the break on HOME (SEL + ALGORITHM freed) | HOST | `controls.txt`, `split.txt`, `midimap.txt`, `ux_quick_start.txt`, `tests/pack*.sh`, `tests/layer.sh`; 6 Dec 2026 |
| H-004 | P1 | A split on PERFORM: the two halves full size, no top waveform, A / B labels, the latched half lit | HOST | `tests/scenarios/home.txt` (`home_perform_split.png`), `split.txt`; 6 Dec 2026 |
| H-005 | P1 | A held key's view first; full screen with no waveform | HOST | `tests/scenarios/home.txt` (`home_split_key.png`), `keys.txt`, `keylen.txt`, `slicefx.txt`; 6 Dec 2026 |
| H-006 | P1 | A held pad's picture full screen with no waveform | HOST | `tests/scenarios/home.txt` (`home_split_pad.png`), `pads.txt` (unchanged under the waveform: `doc_shots --check`); 6 Dec 2026 |
| A-57 | P1 | LEVELS' five channels, FX's B F L S | HOST | `mixer.txt`, `route.txt` (screens); 2 Dec 2026 |

ROUTE's cost (2 Dec 2026, on `4386271`): image 565,812 B with BREAK TURN out of the built-in fills (main: 581,516 B,
48 B left; without the fill 562,572), `.ram_text` 18,336 B (+732), `.data+.bss` 97,468 (+96), pool 335,100 (+2,064: the
fills' and the shots' buses; 8,964 spare). The chain on the host: about +15 % with two sources, more with four and the
DJ filter on them all; the FM-1's own time: #9.

## The split's modes (PRD.md S-035..S-040)

Added 30 Nov 2026 (HOME's SPLIT K1 MODE; SEL + K1..K4). HOST 6. The sample work is `app/dsp/brk_split.c`, done once
as a split loads; the PHRASE is the render's (`brk_phrase`). On the device: the load's time at the bar line (two bars
decoded, as before, plus BEAT's swaps or ROLES' Slice Map, a few ms) is unmeasured.

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| S-035 | P1 | K1 MODE: OFF, BAR (first, the split as before), BEAT, ROLES, PHRASE, ROULETTE; saved | HOST | `tests/scenarios/split_modes.txt`; older saves load as BAR |
| S-036 | P1 | BEAT 1/4 · 1/2 · 1/8: the parts take turns, markers with their audio | HOST | engine `test_split_layouts`; split_modes.txt |
| S-037 | P1 | ROLES: A's groove with B's hits of the roles, bar 2 the mirror | HOST | engine `test_split_layouts` |
| S-038 | P1 | PHRASE A A A B · A A B B · A B A A · 7 + 1; a latch wins | HOST | engine `test_split`; split_modes.txt (bar 4 is B) |
| S-039 | P2 | ROULETTE: a new B every 8 · 4 · 16 bars | HOST | split_modes.txt (said, in on the bar) |
| S-040 | P1 | B TEMPO FIT · KEEP PITCH · MIDDLE · B LEADS; B PITCH; B LEVEL AUTO / dB; the seams faded | HOST | engine `test_split_layouts`; split_modes.txt (lengths, tempos) |

## Break changes without a gap (PRD.md S-002)

Added 6 Dec 2026 (Laurens: "every time I switch a sample I hear a gap"; the 2.0 fills' bridge, gone with them, had
covered it). Before: the break muted at the bar's last 16th and the new one was decoded over `pcm_a` in the quiet
(70-80 ms on the host, a 16th). Now (`chg_*` in app.c, `brk_guard` / `read_span` / `brk_change_lead` in brk.c): the
next break's Slice Map is heard from the flash first; at the last 16th it is decoded into `pcm_a` around what the
playing break still reads (the render's read span), placed so that part lands where the new break won't play for a
while, and swaps in on the bar; that part follows at once (silence until then, never the old audio). A split, a pack
loop's window, or no room (a key holding both breaks' fronts) go quiet just before the bar instead, for the load's
time as learnt; since the evening of 6 Dec 2026 those too go without a gap where the canvas holds the playing break's
read span (S-002e: the screen not drawn for that 16th). Budget: image 559,272 B (+1,784), `.data+.bss` 97,964 (+32: the change's state is in the pool), pool
334,384. On the device: how long the decode takes in the last 16th, and the fallback's learnt lead, are unmeasured.

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| S-002a | P0 | A break change while playing comes in on the bar line with no quiet in front of it (the loop's end and its middle) | HOST | `tests/break_change.sh` (no 4 ms of quiet over four changes); the ears on an FM-1: OPEN |
| S-002b | P1 | A split / a pack loop's window / no room: quiet only just before the bar (`brk_change_lead`, learnt) | HOST | engine `test_change`; `tests/break_change.sh` (held key: under 45 ms); since 6 Dec 2026 (evening) only when S-002e can't |
| S-002e | P0 | The split's changes (break A or B, MODE, ROULETTE) and a pack loop's window without a gap: the playing break's read span moved to the canvas for the last 16th (`evac`, `brk_rebase`, `brk_window`, its head beside for the loop's round), the pool built in full | HOST | `tests/break_change.sh` (three of the split's: no quiet; was 30-38 ms each), engine `test_change` (a rebased window = the break in place, sample for sample); image 559,916 B; the ears on an FM-1, and the split's build time inside the last 16th: OPEN |
| S-002f | P0 | The change needs the bar's last 16th: while one is due (its last two 16ths) the main loop doesn't draw and `break_poll` runs from `app_input_only` too, so it starts that 16th on time (Laurens, 6 Dec 2026: a split with bar 2 latched, PRESETS turning B, still gapped on the FM-1: a frame drawing longer than half a 16th missed it, and the break went quiet before the bar) | HOST | host with 70 ms frames (as a heavy screen): latched B turned twice, 172-174 ms of quiet on main, none now; `tests/break_change.sh` covers the latched turn at the host's frames; the FM-1: OPEN |
| S-002g | P0 | A split's change (A or B) plays the old break's last slice in full, and the screen doesn't freeze for the bar's last 16ths (Laurens, 6 Dec 2026, evening: the last slice was missing and the freeze bothered him). The lead's quiet is no longer armed beside evac (on the FM-1 its learnt length, a slow split build and a frame, reached into the last slice); evac lends the canvas as late as its learnt build time and poll gap allow (`status.to_next`); S-002f's no-drawing is gone (`break_poll` still runs between frames) | HOST | host with a 90 ms lead forced and 40 ms frames: 4 ms dips on main, none now; the screen holds ~build + a frame (host ~50 ms); the FM-1: OPEN |
| S-002h | P1 | A break come in redraws only what it changes: the waveform and the slices (HOME's split halves, their A / B labels), `RG_BREAK`; the header and HOME's tab with the name at the turn (Laurens, 6 Dec 2026: a full screen refresh at each change bothered him) | HOST | host, the first frame after a split change: 99 % of the screen drawn on main, 62 % now (the header and the foot left as they are); doc_shots: no picture changed (the two that differ, differ on main too) |
| S-002c | P1 | A key held across a change plays on in the new break at once (was quiet until its next repeat, ~180 ms) | HOST | `tests/break_change.sh` |
| S-002d | P1 | The next break's Slice Map heard in a stream = `mc_auto_roles` | HOST | engine `test_change` |

## The recorder (PRD.md 8.4)

Patterns as recordings (2 Dec 2026). HOST 8, HW 0: what the device's own block timing and flash do is to check on an
FM-1 (`docs/HARDWARE_CHECK.md`).

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| R-01 | P0 | Everything that plays recorded (keys, pads, jog, layer, effect keys, MATHCORE, half, MIDI, the sound's settings) | HOST | `tests/scenarios/recorder.txt`, `tests/layer_seq.sh`; 2 Dec 2026 |
| R-02 | P0 | Played back on the audio block it was played on | HOST | `tests/recorder.sh`: take.wav against replay.wav 0.9997, every quarter second over 0.99; 2 Dec 2026 |
| R-03 | P0 | Pattern to pattern; REC / STOP end it; it plays round | HOST | `tests/scenarios/recorder.txt` (pattern 1 into 2, NEXT back to 1) |
| R-04 | P0 | A take's STATE; your settings back at STOP; SAVE saves yours | HOST | `tests/recorder.sh` (the filter moved before the replay: the take still sounds as played) |
| R-05 | P1 | QUANT as it plays | SRC | `rc_eff`; `tests/scenarios/seq.txt` sets it |
| R-06 | P1 | SEQ: HITS, TAKE, the lanes; SEL + REC | HOST | `tests/scenarios/seq.txt`, `ux_edit_safety.txt` (the lanes' A/B and undo) |
| R-07 | P0 | Kept in OBJ_PAT (PAT2) and XDATA0 (A/B, CRC); PAT1's lanes kept | HOST | `tests/scenarios/recorder.txt`, `seq.txt` (SAVE, reboot) |
| R-08 | P1 | GETREC / PUTREC / RECDONE (INFO 9); snapshots carry them | HOST | `tests/recorder.sh` (onto a fresh FM-1: the same sound), `tests/snapshot.test.mjs` |
| R-09 | P0 | The RAM budget | SRC | PR #66's device build: image 574,104 B of 581,564; RAM .data+.bss 95,772 of 98,304; pool 328,360 of 344,064 (15.7 KB spare) |

## A pack's sound and patterns (PRD_PACKS.md 3.5)

FXCH, SLCE, PATN (2 Dec 2026, CHOPPAH 1.11, INFO 10).

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| PS-101 | P0 | A new pack's chain, slices and patterns become the FM-1's, checked; without them its own stay | HOST | `tests/pack_sound.sh` (as it comes in, after a reboot, PLAY plays the take; a bare pack changes nothing) |
| PS-102 | P0 | GETSND (15): the sound as the player has it | HOST | `tests/pack_sound.sh`, `tests/fm1link.test.mjs` |
| PS-103 | P0 | chpk.js and fm1link.js: read, write, check, install to INFO 10 only; take from an FM-1 | HOST | `tests/chpk.test.mjs`, `tests/fm1link.test.mjs` |
| PS-104 | P1 | The hub: shows them, takes them from the FM-1 into a version, removes them; MCP | HUB | choppah-hub |

## MATHCORE (PRD_MATHCORE.md)

Core sample-only MATHCORE is released (1.5.5 on); the requirements as first written (MM-SM, MM-LE, MM-Q) were
reshaped by the revisions §15–§20 (MM-P, MM-V, MM-N, MM-F, MM-L, MM-T) and by the groove layer. HOST 47, HUB 1, DEF 5.

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| MM-SM-001 | P0 | Assign or clear one or more role tags per slice | DEF | Changed: the Slice Map is heard (`mc_auto_roles`, §4.2a); roles set by hand travel in the pack (PS-004) and are set on the hub, not on the FM-1 |
| MM-SM-002 | P0 | Show role tags clearly in the slice map | HOST | K S H P on the slice blocks; host screenshots |
| MM-SM-003 | P0 | Save role map per break / sample identity | HOST | heard per break as it loads; a pack's roles by its id |
| MM-SM-004 | P0 | Allow multiple slices per role | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-SM-005 | P1 | Allow one slice to belong to multiple roles | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-SM-006 | P0 | Provide a deterministic fallback for unassigned roles | HOST | silence and `mc_missing`; engine test |
| MM-SM-007 | P0 | Preserve slice map across firmware restart | HOST | heard again at load (the same map every time); a pack's own in its SSET |
| MM-SM-008 | P2 | Optional browser-side transient suggestions | HUB | the hub's analysis (Audio Intelligence) suggests, the pack carries |
| MM-LE-001 | P0 | Run KICK, SNARE, HAT and PERC lanes simultaneously | HOST | two voices a lane since the groove layer (supersedes MM-V-001's one voice); engine test |
| MM-LE-002 | P0 | Independent event count per lane | HOST | engine test 5/7/11/13 for 64 bars |
| MM-LE-003 | P0 | Independent phase and rotation | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-LE-004 | P0 | Shared master clock and MIDI sync | HOST | host: one integer timeline, external clock in the engine test; HW: the long sync run (#7) |
| MM-LE-005 | P0 | Per-lane mute and solo | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-LE-006 | P0 | Role-aware slice selection | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-LE-007 | P1 | Per-event accent, probability and ratchet | HOST | seeded; engine test |
| MM-LE-008 | P0 | Lane visual phase and next-event feedback | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-LE-009 | P0 | Bounded polyphony and event density | HOST | bounded (two voices a lane, four waiting hits); host bench `tests/engine/bench.c`; HW worst case: #9 |
| MM-LE-010 | P0 | No allocations in audio render callback | HOST | no allocation in `brk_render` (static pools); engine tests |
| MM-Q-001 | P0 | Append a scene to the queue | DEF | Changed by MM-P-002 / MM-P-006: a black key launches, SEL + it appends to the chain |
| MM-Q-002 | P0 | Play queue sequentially | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-003 | P0 | Loop a single queued scene | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-004 | P0 | Allow duplicate queue entries | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-005 | P0 | Configure phrase duration per scene | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-006 | P1 | Queue edits while playing | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-007 | P1 | Remove, reorder and clear entries | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-008 | P1 | Save / recall queue and scene definitions | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-009 | P0 | Queue status on screen | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-Q-010 | P0 | Empty queue protection | DEF | Changed by MM-P-006: an empty chain plays the groove |
| MM-P-001 | – | Scenes come filled | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-P-002 | – | Black keys launch (replacing append-to-queue) | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-P-003 | – | Four macros on LIVE's K1–K4, over every lane | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-P-004 | – | Risers | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-P-005 | – | The wheel | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-P-006 | – | The queue becomes the chain | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-P-007 | – | SCENE K4 is PLAYS (LOOP / ONCE); LANE MORE K3 is RISE (RESET / FREE left the panel, … | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-V-001 | – | A scene re-cuts the break on its own voice. The lanes no longer have voices of their … | HOST | Back (6 Dec 2026, Laurens: the lanes stacked sounded like many breaks at once): one voice, as an Elektron track's slices; a main hit cuts every lane's voice and the loop's, a ghost plays beside it, dry. Engine test "one voice: four lanes are not four breaks" (was superseded 28 Nov 2026 by the groove layer's lanes sounding together) |
| MM-V-002 | – | RUN ON (was BREAK, MCS_BREAK) | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-V-003 | – | The sequencer integrated | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-V-004 | – | MIDI drum notes cut the break's voice to the role's slice | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-V-005 | – | The MIXER's LANES fader and the lanes' route are gone (nothing to mix | DEF | The LANES fader stays gone; the lanes mix on their own voices |
| MM-N-001 | – | VARY per lane (0–100, mc_lane_t.vary, LANE FEEL K4) | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-N-002 | – | The presets | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-N-003 | – | LANE MORE: ROLE, RISE, REVERSE, LANE (SEED left the panel; VARY's seed is the lane's … | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-F-001 | – | The scenes reworked (MC_PRESET, one per scene, store magic MCS5). On the keys | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-F-002 | – | Triplet rolls | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-F-003 | – | A roll owns the voice until its event ends (mr_hold) | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-F-004 | – | SWELL (MCL_SWELL) | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-L-001 | – | MAP removed | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-L-002 | – | The black keys' scenes only in the foot's pads row (mc_draw_pad) | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-L-003 | – | The right side | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-L-004 | – | The macros on the wheel | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-T-001 | – | While playing, EDIT (from any page, MATHCORE not playing) brings the scenes in on … | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |
| MM-T-002 | – | HOME's GATE (p_gate) applies to a scene's hits as to the loop's slices, times the … | HOST | engine tests (`test_mc_*`), `tests/scenarios/mathcore.txt` |

## The groove-event layer (PRD_MATHCORE_GROOVE.md)

Partial, and now consistent with the device: GRUV / EVNT v1 is validated whole on both sides, the firmware plays every
record (velocity, slice, gate, micro-timing early and late, pitch, timbre) and, since issue #8, the ghost and accent
bits and the GHOST / GRACE articulation (`MC_CAPS_ARTICULATION`). Open: the Hub's provenance round trip, a distinct
Hybrid export, swing editing, scene transformations, event choke groups, and everything that needs the device (#9).

### Roadmap (§17)

| Milestone | Pri | Scope | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| G0 | P0 | Audit the render path, the format, the budgets | HOST | source and format audited; the host budget measured (bench, the build's RAM / image line). HW budget: #9 |
| G1 | P0 | Canonical Hub schema and the compact device schema | HOST | GRUV / EVNT v1, validated whole on both sides (issue #11): chpk.js and `brk_mc_groove_ok`, `tests/groove_fixtures.sh`. Canonical ids / provenance: Hub side, open |
| G2 | P0 | Browser event model, scheduler, deterministic fixtures | HOST | `mathcore.js` Player; `tests/mathcore.test.mjs`; the hub's golden fixtures |
| G3 | P0 | Full / Scene / Hybrid export with the loss report | SRC | Full and Scene in `mathcore.js` (`exportLoss`); a distinct Hybrid profile: open (Hub) |
| G4 | P0 | Firmware event scheduler at high resolution | HOST | the sample (22.7 µs) countdown, early and late; same-position records (PR #14); engine tests |
| G5 | P0 | Bounded polyphonic voice pool | HOST | two voices a lane, four waiting hits a lane; since 6 Dec 2026 one sounds at a time (a main hit chokes every lane and the loop, MM-V-001); ghosts never cut a main hit (issue #8). HW saturation: #9 |
| G6 | P0 | Per-event velocity, ghost notes and articulations | HOST | velocity; ACCENT x1.25, GHOST x0.7, ghosts / grace notes low priority; `MC_CAPS_ARTICULATION` (issue #8). Flam / drag are separate events (bits 2-3 undefined). Choke groups and open / closed hats: deferred |
| G7 | P1 | Swing editing and timing transformations | SRC | swing measured and stored as context; editing it: open |
| G8 | P1 | Per-event timbre and source replacement | HOST | timbre low-pass: engine test; source replacement: open |
| G9 | P1 | Scene transformations over groove data | HOST | `mc_ev_shape` (brk.c) = mathcore.js `evShape`: DENSITY under 50 thins a lane's events (ghosts first, gone by 25; never an accent or position 0; over 50 adds nothing), CHAOS another of the role's slices and a reverse (each round its own), MATH leaves a lane of events its length; time, velocity, gate and the records never change; mute / solo and LEVEL as before. Engine test (17 events: ghosts, accents, early, late, two at one position), `tests/mathcore.test.mjs` (the player), `tests/g9_parity.sh` (1.8 M inputs, C = JS); an early event is counted as it sounds (a scene begun drops what waited), 1 Dec 2026. The hub's editor showing the shape: HUB |
| G10 | P1 | Hub <-> device round trip and hardening | HOST | chunks round-trip byte for byte (hub fixtures); validation complete and fuzzed (issue #11). HW stress: #7 / #9 |

### Acceptance (§16)

| Criterion | Status | Evidence / what is left |
| --- | --- | --- |
| Import a multi-bar break with kick, snare, hat and perc events | HUB | the hub's Audio Intelligence |
| Preserve every event's source boundaries and absolute time | OPEN | provenance round trip: Hub side |
| Preserve events at the same nominal grid position | HOST | PR #14; engine test; fixture `valid-groove.chpk` |
| Preserve positive and negative micro-timing | HOST | engine tests; fixtures at ±32767 µs |
| Preserve per-event velocity and accent strength | HOST | velocity and the accent bit (strength: the velocity) |
| Preserve ghost notes and multi-event flam / drag | HOST | ghost flag rendered; flam / drag as several events |
| Preserve phrase / bar boundaries and fill positions | HOST | scenes' phrases; ONCE fills |
| Preserve swing metadata without applying it twice | HOST | GRUV context; the slot's SSET swing plays (PRD 6.1) |
| Browser player reproduces event timing without quantization | HOST | `tests/mathcore.test.mjs` |
| Firmware triggers events at their sample offsets | HOST | engine test (early / late on the sample) |
| Simultaneous kick / snare / hat events play independently | DEF | 6 Dec 2026: one voice (MM-V-001), the lanes take turns on the break; a ghost still plays beside a main hit |
| Main kick / snare events protected by deterministic voice stealing | HOST | issue #8: a ghost never cuts a main hit; engine test |
| Per-event velocity changes audible gain consistently | HOST | engine test |
| Ghost notes independently editable and audible | HOST | the hub's event editor; engine test (softer, heard) |
| Choke groups behave deterministically | DEF | event choke groups deferred (one-shots have theirs, LY-012) |
| Scene transitions, jumps and loop wrap neither duplicate nor lose events | HOST | event identity by record (PR #14); engine tests |
| Source audio addressable, not replaced by descriptors | HOST | events reference the break's slices |
| Supported per-event timbre overrides applied | HOST | engine test |
| Unsupported timbre controls reported on export | HOST | `exportLoss` |
| Role mute / solo leaves the other roles' timing alone | HOST | engine test |
| Event edits survive save / load | HUB | the hub's scene sets and packs |
| Scene-only projects load and play unchanged | HOST | no GRUV / EVNT: the scene as before; `tests/pack_v2.sh` |
| New projects round-trip through browser serialization | HOST | hub fixtures byte for byte |
| Unsupported firmware gets a safe failure or an explicit lossy path | HOST | a malformed or unknown groove: the scene plays (issue #11); caps negotiated |
| Export reports all known losses | HOST | `exportLoss` |
| Firmware tests establish maximum event count and polyphony | HOST | bounds in source (2 voices, 4 waiting, 32 positions); HW: #9 |
| Worst-case render time within the measured audio deadline | OPEN | HW: #9 |
| Memory and flash measured on the target hardware | OPEN | the build's numbers are known (below); on the device: #9 |
| No dynamic allocation or blocking work in the audio interrupt | HOST | static pools; engine tests |

## Packs (PRD_PACKS.md): the firmware's rows

The FM-1 side has been built since 1.7 (pack v2, slot settings, scenes per pack, the theme, the overlay, GETSET) and
grown in 1.8 / 1.9 (the layer, the PACK tab, a pack on everywhere, the key map). The builder's (PB-*) and the hub's
(PH-*) rows are the hub's: held by choppah-hub's tests and its release checklist (`docs/release` there). HOST 29, OPEN 2, DEF 2, HUB 1 (2 Dec 2026: snapshots, SN-*).

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| PK-001 | P0 | Firmware reads bank v2 and v1; v1 gets factory theme, scenes and slot settings | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PK-002 | P0 | Firmware before packs v2 refuses a v2 bank instead of misreading it (check pk_scan … | DEF | 1.6 checks the version byte; nothing to build |
| PK-003 | P0 | INFO answers version 3: pack support, chunk tags known, bytes free per bank | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PK-004 | P0 | The built-in bank is the factory pack (amber, factory scenes, default slot settings) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PK-010 | P0 | Export / import .chpk; import .chb as a pack with factory settings | HOST | `tests/page_pack.sh`, `tests/chpk.test.mjs` |
| PK-011 | P1 | One parser shared by the builder and the hub's Worker (a JS module) | HOST | the hub vendors chpk.js (`npm run vendor`); one parser, the same golden fixtures (issue #11) |
| PS-001 | P0 | Loading a break applies its slot settings at the bar swap | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PS-002 | P0 | Loop window in the engine (brk_break_t) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PS-003 | P1 | EDIT shows and edits the slot's settings (BREAK part) | HOST | HOME's LOOP part |
| PS-004 | P1 | Roles set by hand override the heard Slice Map for that slice only | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PT-001 | P0 | A runtime palette | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PT-002 | P0 | The theme changes with the break, at its bar swap (see Q1) | HOST | since 1.9 the theme follows the pack, not the break (PRD_LAYER D9) |
| PT-003 | P1 | The builder warns on low contrast (text on bg < 4.5 : 1) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PT-004 | P1 | The builder previews the theme in the browser emulator | HOST | SysEx THEME (11, INFO version 6): a THEM record into RAM, the screen in it at once over the built-in look or a pack's; THEME {} / a pack sent / a reboot end it. The builder sends it as the colours change to every emulator of the site open in the browser (emu/parts/port_client.js) and to a connected FM-1 (fm1link.js `previewTheme`, chpk.js `themeBytes`). `tests/theme_preview.sh` (host: the colours where the firmware keeps them, shots), `tests/page_theme.sh` (the page in Chrome: emulator and FM-1 follow a preset and a colour, untick, a 1.9 told nothing, the pack file unmoved), `tests/fm1link.test.mjs`, 1 Dec 2026. The hub's pack editor: HUB |
| PM-001 | P0 | A pack may carry its 16 scenes, its chain and its black keys; without them, the … | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PM-002 | P0 | OBJ_MC holds the active pack's id and its edited scenes; OBJ_MQ its chain and keys. … | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PM-003 | P1 | A scene format change (MCS5 → MCS6) converts old packs in the builder, not on the device | DEF | standing rule: none needed (MCS5) |
| PO-001 | P0 | Streaming overlay voice in app/dsp/ (platform-free) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-002 | P0 | Render cost measured on the device against the last release (flash-cache misses | OPEN | host cost measured; on the device against the last release: #9 |
| PO-003 | P0 | MIXER: an OVERLAY fader and mute (the old LANES fader's reserved bytes) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-004 | P1 | Which performance actions reach the overlay (Q2) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-005 | P1 | Through the FX chain or around it (like the old drums' route) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-006 | P0 | While a flash write stalls reads (SAVE, a pack being sent), the overlay fades out … | HOST | and the layer: LY-054 |
| PE-001 | P0 | Store edits keyed by pack id | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PE-002 | P0 | SysEx GETSET: the edits of the pack on the FM-1, as chunks (SSET, SCNE) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PE-003 | P0 | The builder's Pull edits merges them into the pack in IndexedDB (a new updated; … | HOST | the builder |
| PE-004 | P0 | Before Send replaces a pack with edits on the FM-1, the builder pulls them and asks: … | HOST | the builder |
| PE-005 | P2 | On the FM-1, SEL + SAVE on EDIT's BREAK part: revert the slot to the pack's defaults | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| SN-001 | P1 | Snapshot: the saved objects over fm1-base's backup protocol (settings, patterns, MATHCORE), never the calibration or the pairings; INFO version 8 | HOST | `tests/snapshot.sh` (host: backup, the unsaved saved first), 2 Dec 2026. The device build's flash and pool cost: the PR's CI; on a device: OPEN |
| SN-002 | P1 | Snapshot restore: checked whole, asked on the FM-1, refused while playing, everything reloaded | HOST | `tests/snapshot.sh` (host: refused playing, restored, a damaged file changes nothing), 2 Dec 2026 |
| SN-003 | P1 | Snapshot: the pack's banks read and written back byte for byte before the rest | HOST | `tests/snapshot.test.mjs` (stand-in FM-1), 2 Dec 2026 |
| SN-004 | P1 | Snapshot: the firmware's identity recorded; a restore onto other firmware refused before anything is written | HOST | `tests/snapshot.test.mjs`; the hub pins and installs the package: HUB |
| SN-005 | P1 | Snapshot file: the backup image with CHSM / BNK1 / BNK2 sections, every part checked | HOST | `tests/snapshot.test.mjs` |
| SN-006 | P1 | The hub's snapshots: page, restore, download, public / private, MCP | HUB | choppah-hub |

## The layer (PRD_LAYER.md)

L1 (types and format), L2 (ARP plays the layer, 1.8) and the 1.9 additions (the PACK tab LY-110–116, the key map
LY-100–104) are built and held by host tests; LY-054's fade before a flash write is in (PR #16) and needs its
no-pop check on the device; LY-053 (the render's cost on the device) is open. HOST 44, HUB 14, OPEN 4, DEF 4 (1 Dec 2026: LY-003, 004, 021, 022, 035, 039, 063 built; then LY-040, 041, 042: the layer in the pattern).

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| LY-001 | P0 | Tap (pressed < 250 ms) latches a loop | HOST | `tests/layer.sh` |
| LY-002 | P0 | Hold (≥ 250 ms) plays it while held | HOST | `tests/layer.sh` |
| LY-003 | P1 | SEL + a loop key: the loop restarts from its bar 1 at the next bar (a drop) and latches | HOST | engine `test_layer` (restart, latched); `tests/layer_controls.sh` (SEL + key latched), 1 Dec 2026 |
| LY-004 | P1 | Groups | HOST | engine `test_layer` (a loop of group A replaces the other at the bar); ARP loop MORE K3 GROUP A–D, LOOP's byte 31 (chpk.js `group`); `tests/layer_controls.sh` (two of a group never together, apart both sound), 1 Dec 2026 |
| LY-005 | P0 | At most 2 loops at once (two streaming voices; GLOBAL LAYER K1, 1 by default, D6). A … | HOST | D6's limits (1 loop, 3 shots by default); engine test |
| LY-006 | P0 | AUTO start (per loop, default on for L1 when the pack came from a 1.7 overlay, off … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-007 | P0 | PLAY's stop and HOME + PLAY stop every loop; TAPE STOP, HALF and STOP reach the … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-010 | P0 | A white key The black key the map gives it (§3.7, 1.9) fires its shot. Quantise per … | HOST | on the black key the map gives it (LY-101) |
| LY-011 | P0 | Modes per shot | HOST | `tests/layer.sh` (GATE) |
| LY-012 | P1 | Choke groups (0 none, 1–4) | HOST | engine test |
| LY-013 | P0 | 4 voices (GLOBAL LAYER K2; 3 by default, D6); one more hit takes the oldest. The … | HOST | engine test |
| LY-014 | P1 | SEL + a white key plays the slice instead Superseded by D12 (1.9) | DEF | superseded by D12: the white keys are the slices |
| LY-015 | P2 | Velocity sets the level (APP_TOUCH, when it works on the device) | OPEN | not built |
| LY-020 | P0 | SELECT walks the shown key through all of them (L1–L4, the pads, S1–S16) without … | DEF | superseded by LY-103 (PACK, then keys 1-11) |
| LY-021 | P1 | PRESETS on a pad | HOST | PRESETS on a black key showing a loop or a shot: which of the pack's loops / shots it plays (`mq.ly_key`, kept with the pack, GETSET's); changed by D12/D13: the settings stay each sample's own, not each key's; `tests/layer_controls.sh`, 1 Dec 2026 |
| LY-022 | P1 | SEL + a knob: back to the pack's value (as LOOP's settings, PE-005) | HOST | every loop and shot knob, MAIN and MORE (`ly_lset_of` / `ly_sset_of`); `tests/layer_controls.sh`, 1 Dec 2026 |
| LY-023 | P0 | SEL + ARP stays randomize (B-42's undo with it) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-024 | P0 | Hold ARP on any page and the keys are ARP's keys while it is held | HOST | `tests/layer.sh` |
| LY-025 | P1 | MIDI | DEF | notes 64-74 press the black keys, which play the key map on ARP |
| LY-030 | P0 | The page as drawn above; the screen reader speaks the shown key (L1 BASS LATCHED, S3 … | HOST | speech prefixes; `tools/sr_audit.sh` clean in CI; the device's reader: #7 |
| LY-110 | – | ARP opens on PACK when a pack is in; SELECT walks PACK, then the black keys 1–11 … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-111 | – | When a new pack comes in, the FM-1 shows ARP's PACK tab once PACK LOADED goes (a key … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-112 | – | The tab | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-113 | – | K1 ACTIVE, the pack on / off | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-114 | – | K2 THEME: one of the pack's themes (mq.ly_rsv[1]), the screen recoloured at once, kept | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-115 | – | K3 AUTO: L1 from PLAY by itself (on when the pack came in) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-116 | – | The pack's theme, pads and overlay under a built-in break too, while the pack is on | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-117 | – | The PACK tab as an accordion (FX page's layout): sections folded / open, SELECT through every item, ARP the parts (6 Dec 2026) | HOST | `tests/pack_tab.sh`, `tests/layer_controls.sh` |
| LY-100 | – | The white keys play the slices on ARP (and with ARP held on another page) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-101 | – | Each black key plays its map's kind; a key mapped to something the pack hasn't got … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-102 | – | ARP shows the map | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-103 | – | SELECT walks PACK, then black keys 1–11 in order, each shown as its kind; a key … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-104 | – | The hub's builder sets the map by dragging a loop, a one-shot or a fill onto a key … | HUB | choppah-hub tests |
| LY-035 | P1 | Each effect pad gets a TARGET | HOST | MIX / LAYER / BREAK (slot `rsv[0]`, PADS' byte 2, chpk.js `target`); SEL + FX on ARP's pad; engine `test_pad_fx` (a LAYER low-pass leaves the break, a BREAK one the layer); `tests/layer_controls.sh`, 1 Dec 2026 |
| LY-036 | P0 | The MIXER's K2 OVERLAY fader becomes the loops' level (LOOPS); K3 the shots' level … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-037 | P0 | When the pack changes, ARP's pads become the pack's (PADS chunk, §6). A pack without … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-038 | P0 | Pads edited on the FM-1 (PRESETS, K1–K4, MORE, MOD) while a pack with pads is on are … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-039 | P1 | GETSET / PUTSET carry the pads, so Pull edits (PE-003) takes the FM-1's pad edits … | HOST | GETSET reads `mq_t` to its end, PUTSET writes the layer (checked, `ly_sane`); chpk.js `layerFromSet` / `layerToSet` / `applyLayer`, fm1link.js `layer` / `putLayer`; `tests/fm1link.test.mjs` (1.7: none; 1.9: round trip, into a pack), `tests/layer_controls.sh`; the hub builder's Pull edits: HUB, 1 Dec 2026 |
| LY-03A | P2 | With loops in the pack (black keys 1–4 are L1–L4), the pack's pads 1–4 are kept, … | DEF | superseded by the key map: a key plays its pad or what the map puts there |
| LY-040 | P1 | The looper (REC) records shot hits and loop taps like slice hits, and plays them back | HOST | a step's layer event (`pat_t.st[k][3]` → `brk_step_t.rsv[0]`, BRK_EV_*; `ly_step` plays it); REC writes a shot hit at the step it lands on (its quantise's point; a step still to come plays it there, so never twice) and a loop tap's on or off at its point (`rec_layer`, seq.c); held loops aren't recorded; `tests/layer_seq.sh`, 1 Dec 2026 |
| LY-041 | P1 | A SHOTS lane in SEQ: a step holds a shot (1–16) or none; its hits quantised to the step | HOST | SEQ's sixth lane SHOTS: K1 PUT (S1–S16, L1–L4 ON, L1–L4 OFF), K2 HALF, K3 left CLEAR, K4 COPY; a white key puts it on the step or takes it off; one event a step; a GATE or LOOP shot plays a step long; SEL + REC clears the lane; `tests/layer_seq.sh` (the pattern's shots each pass, SAVE and a reboot), 1 Dec 2026 |
| LY-042 | P2 | Loop launches in a pattern: a pattern may latch loops at its start (pattern settings) | HOST | as LY-041's events: LOOP n ON (its group's others off) or OFF on any step, step 1 its start; a pattern without them leaves the loops as they are; `tests/layer_seq.sh`, 1 Dec 2026 |
| LY-043 | P2 | MATHCORE lanes may pick shots (a SHOT role beside K S H P) | OPEN | not built (P2: needs the role in brk.c `mc_tick` and mathcore.js's `Player` together, the hub's editor with them) |
| LY-050 | P0 | brk_overlay grows to 2 loop voices reading the pack's loop table; each keeps its own … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-051 | P0 | In-phase entry | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-052 | P0 | Shot voices (brk_shot, platform-free, in app/dsp/) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-053 | P0 | Render cost | OPEN | host bench; on the device: #9 / #10 |
| LY-054 | P0 | A flash write (SAVE, a pack arriving) fades loops and shots out first (PO-006) | HOST | render-synchronised fade (PR #16), `tests/layer.sh`; no pop on the device: #10 |
| LY-055 | P0 | Code | HOST | the image line in CI: 538,340 of 581,564 B (1104825) |
| LY-060 | P0 | chpk.js writes and reads LOOP, SHOT and PADS; packLayout places them over both banks … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-061 | P0 | The firmware reads them (pk_chunks, brk_bank.h bank_loop_t, bank_shot_t, … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-062 | P0 | INFO version 5 says the FM-1 plays the layer; installImages sends LOOP, SHOT and … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-063 | P1 | The FM-1's own edits to loops and shots (their settings, LY-022) are kept by pack id … | HOST | kept in `OBJ_MQ` with the pack (another pack: its own, `tests/layer_controls.sh`), SAVE and a reboot keep them, GETSET / PUTSET carry them (LY-039), 1 Dec 2026 |
| LY-070 | P0 | The room bar (builder, hub pack page, PH-044) splits the 344 KB into breaks / loops … | HUB | the builder's and the hub's room bar |
| LY-071 | P1 | What doesn't fit is refused before anything is made, with what would make it fit: … | OPEN | refused with the reason; the suggestion: open |
| LY-080 | P0 | On upload each file gets a type | HUB | choppah-hub tests |
| LY-081 | P0 | The guess (beats.js, as the file is heard) | HUB | `guessType`; the DOA folder check: open |
| LY-082 | P0 | The type can change later (library, sample_update); the sample's edit for its new … | HUB | choppah-hub tests |
| LY-083 | P1 | The library filters and sorts by type; each sample shows its type's badge and its … | HUB | choppah-hub tests |
| LY-090 | P0 | New pack / Add to puts each sample where its type says | HUB | choppah-hub tests |
| LY-091 | P1 | The pack page shows three sections (breaks, loops, shots) | HUB | choppah-hub tests |
| LY-092 | P0 | Today's overlay (pack_overlay, makeOverlay) becomes L1 of the pack | HUB | choppah-hub tests |
| LY-093 | P0 | MCP parity (PRD_PACKS §10.11) | HUB | choppah-hub tests |
| LY-095 | P0 | The pack's effect pads on the hub | HUB | choppah-hub tests |
| LY-097 | P1 | The pads look as the FM-1 shows them (26 Nov 2026) | HUB | choppah-hub tests |
| LY-096 | P1 | Packs made by the pack maker get the factory pads unless asked otherwise (pads_from: … | HUB | choppah-hub tests |
| LY-094 | P1 | Turn a pack's breaks into shots | HUB | the pack page and `pack_break_to_shot` |

## Fills (removed 6 Dec 2026)

The 2.0 fills (FILL-001 to FILL-021, and PRD_MATHCORE_TRANSITIONS) are **removed** (6 Dec 2026, Laurens: it didn't
work out): HOME's FILLS part, the built-in fills (`fills/`), the bridge on a break change, the fill voice, the MIXER's
FILLS fader and ROUTE's FILLS line, the pack's FILL chunk (chpk.js drops it from an older pack), the builder's fills
and the hub's Fills box. Their settings bytes are reserved (`rsv_fill_id`, `rsv_fills`, `rsv_fill_level`). Kept: the
black keys' FILL kind (a MATHCORE scene once), a CUT shot as a break fill, the GENERATOR's FILL and SEQ's lane FILL.

