# CHOPPAH Page-by-Page Firmware Audit

**Audit date:** 8 December 2026  
**Branch:** `docs/choppah-design-system`  
**Scope:** UI input handlers, knob-name/value mapping, page renderers, and the current design-system requirements. Source was read from the audit branch. This is a source audit, not a hardware test.

## Audit rules

- A visible `OFF`, `NONE`, zero-depth, or bypass state should have a matching visual state on the affected control.
- Grey is a state cue, not an automatic input lock. Keep controls editable when turning them is how the user re-enables the feature.
- Only genuinely unavailable controls should be non-interactive.
- Do not infer universal knob meanings: mappings are contextual and sometimes change with modifiers, selected items, or modes.

## Page-by-page findings

### HOME — PERFORM

**Current controls:** K1 GATE; K2 DJ FILTER; K3 FX wet; K4 GENERATOR COMPLEXITY. The HOME strip shows the four-part accordion: PERFORM, SPLIT, GENERATOR, LOOP.

**State behavior:** GATE reports `OFF` at 0 / 100%; DJ FILTER reports `OFF` around its neutral point. Both controls remain adjustable, which is correct.

**Gap:** The foot renderer uses white for every knob value. OFF labels/values therefore look active even though the feature is off. Apply a dim state to both label and value without disabling the knob.

**Sources:** `app/ui/main.c: knob_turn, knob_value, foot_knob, draw_foot`; `app/ui/screen.c: home_chips, draw_home`.

### HOME — SPLIT

**Current controls:** K1 split mode (OFF, BAR, BEAT, ROLES, PHRASE, ROULETTE); K2 break B; K3 bar A; K4 bar B. On the B part or with SEL held: K1 mode option, K2 B tempo mode, K3 B pitch, K4 B level.

**State behavior:** SPLIT OFF does not make the configuration controls unavailable. They configure the mode and B side, so keep them editable. The separate MAIN/B context is real and the split view shows both halves.

**No confirmed handler mismatch** in the inspected knob map.

**Sources:** `app/ui/global.c: split_value, split_sel_value, split_turn, split_body`; `app/ui/main.c: home_walk, draw_tabs`.

### HOME — GENERATOR

**Current controls:** K1 COMPLEXITY, K2 ANCHOR, K3 ROLL, K4 FILL.

**State behavior:** ROLL and FILL can be zero, but their controls remain available to raise them again. Treat zero as an OFF visual state if the renderer confirms the corresponding behavior is inactive; do not lock the knobs.

**Source:** `app/ui/main.c: knob_turn, knob_value`.

### HOME — LOOP

**Current controls:** K1 LENGTH, K2 FROM, K3 PITCH, K4 GAIN. These edit the selected pack break's loop window and settings; SEL + a knob restores that value from the pack.

**Confirmed availability gap:** On a built-in break, `loop_turn` exits with `PACK BREAKS ONLY`; there is no editable pack-loop state. The foot still presents the four controls and keeps their values white. Dim both labels and values, and make these controls non-interactive in this context. On a pack break, keep them active.

**Sources:** `app/ui/global.c: loop_value, loop_turn, loop_body`; `app/ui/main.c: knob_turn, knob_value, draw_foot`.

### FX — CHAIN AND EFFECT SLOT

**Current controls:** CHAIN K1–K4 adjust the first four slot mixes; SEL + K1/K2 address slots 5/6. SELECT walks CHAIN, each slot, and the open slot's parts. A bypassed or empty slot is folded; SEL + FX toggles a populated slot.

**Existing visual behavior:** The chain picture distinguishes active, bypassed, and empty slots. The open effect view also displays MAIN / MORE / MOD chips; this is already a persistent part selector in the main FX view.

**Confirmed styling gap:** Bypassed slot knob labels dim, but values remain white. Dim both labels and values. Keep bypassed settings editable.

**Per-parameter OFF gap:** MORE parameters described by `XK.off` display the text `OFF`, but that state is not reflected in the foot control styling. These controls should be visually dimmed while remaining editable.

**MOD OFF gap:** MOD depth centred at 50% is rendered as `OFF` / `MOD OFF`, but the RATE / DEPTH / TARGET controls do not receive a matching dim state. Dim the modulator controls when depth is OFF; keep them editable so the user can turn modulation back on. K4 MIX remains separate.

**MB COMP:** It has six parts (AMOUNT, LOW, MID, HIGH, GAIN, X-OVER), and its graph already dims bypassed / non-solo bands. The shared foot still needs the label-and-value OFF treatment for bypass.

**Sources:** `app/ui/fx.c: x_value, x_knob_turn, fx_open, draw_mbcomp, draw_xview, st_slot, draw_stack`; `app/ui/main.c: draw_tabs, foot_knob, draw_foot`.

### ARP — PACK, PADS, LOOPS, SHOTS, SLICES

**Current behavior:** With a pack loaded, ARP opens the PACK accordion. SELECT walks the pack's available sections/items; ARP advances the selected item's parts. The black-key map can assign an effect pad, loop, shot, or nothing. White keys remain slices.

**Effect pads:** The effect view displays MAIN / MORE / MOD chips. Empty pads expose no parameter knobs. Populated pads use the effect's own contextual mapping.

**Pack editor:** PACK exposes ACTIVE / THEME / AUTO; loop and shot items expose MAIN / MORE; effect pads expose the effect's parts; slice items expose MAIN / FX. The pack's unavailable sections are omitted when it is off or does not contain them.

**Confirmed tab gap:** When a loop or shot is selected directly from the black-key map (outside the PACK editor), the screen shows the selected item and its settings but does not show MAIN and MORE together. The header crumb only names the currently selected part. The user must cycle ARP to discover the other part. Add persistent MAIN + MORE tabs to this direct loop/shot view.

**OFF-state gaps:** Loop AUTO OFF; shot DECAY OFF; CHOKE OFF; CHROMA OFF; and any other explicit OFF value currently remain white in the shared foot. Dim the corresponding label and value, but keep the knob editable when it is the control that re-enables the feature. Chromatic mode correctly changes shot MAIN to ATTACK / DECAY / SUSTAIN / RELEASE.

**Empty key:** AK_OFF exposes no knobs, which is correct.

**Sources:** `app/ui/arp.c: arp_select, arp_next_part, ly_knob_name, ly_value, ly_turn, pk_has, pk_parts, pk_body, pk_open, draw_pack, draw_layer`; `app/ui/fx.c: draw_xview`.

### Held BLACK-KEY PADS

**Current controls:** Pad-specific maps are implemented for rolls, reverse, glitch, half-speed, tape stop, gate, random, filter, and dub. The mapping changes for HALF/DOUBLE, RANDOM mode, and whether DUB can reuse a chain DELAY. Unused knob positions return no name and are not drawn.

**OFF-state gap:** Values such as roll DECAY `OFF` are still drawn white while the pad is held. Apply the same state cue to the corresponding label/value. Do not grey or lock unrelated controls.

**Sources:** `app/ui/pads.c: PAD_KNOB, pad_knob_name, pad_knob_value, pad_knob_turn`; `app/ui/main.c: foot_knob, draw_foot`.

### GLOBAL

**Current sections:** CONNECT (MIDI, CHANNEL, LINK), PLAY (PITCH, VOICES), SYSTEM. SELECT walks parts in that order; GLO advances sections.

**Current controls:** MIDI K1–K4 = CLOCK IN, CLOCK OUT, BLUETOOTH, MIDI TO. CHANNEL = CHANNEL, NOTES OUT, CC OUT, PC OUT. LINK = DEVICE, LINK, ROLE, AUTO. PITCH = PITCH mode, GRAIN, SNAP. VOICES = LOOPS, SHOTS, HOLD. SYSTEM K4 = RESET ALL.

**State behavior:** The content view already dims several OFF states (Bluetooth, clocks, disabled MIDI output types, no SNAP). Those controls remain editable where appropriate.

**Gap:** The shared foot still draws values white regardless of state. Extend OFF styling to the corresponding labels and values. Do not dim the unrelated controls on the same page. K4 is genuinely unused on PITCH and VOICES; the foot correctly leaves it blank.

**Sources:** `app/ui/global.c: global_value, global_turn, glo_midi, glo_chan, glo_link, glo_pitch, glo_voices, glo_system`; `app/ui/main.c: foot_knob, draw_foot`.

### EDIT — SESSION / PATTERN / BAR / EVENT

**Current controls:** REC settings are SOURCE, MODE, LANES, COUNT-IN. SESSION has K1 QUANT, K2 NEXT, K3 unused, K4 TOOLS. PATTERN has BARS, NEXT, QUANT, TOOLS. BAR has K1 SHIFT and SEL + K3 clear/copy. Event controls vary by event lane.

**Confirmed no-op:** EVENT MOVE displays K1 as `MOVE`, but `ed_turn` has no K1 handler for EF_MOVES. It returns without changing anything. Either implement the intended move operation or remove/rename the control; do not leave a labelled no-op.

**Confirmed no-op / spec mismatch:** SESSION K3 is intentionally blank in the handler and foot map. The PRD's MIDI OUT claim is not implemented. Keep it documented as unused until implemented or remove the claim from the PRD.

**Modifier-label gaps:** EVENT PAD/LAYER show K4 `DEL COPY`, but the action only runs with SEL held; without SEL it does nothing. EVENT HIT shows K4 `VELOCITY`, while SEL + K4 performs delete/copy. BAR K3 similarly only acts with SEL held. The display should make the modifier-dependent action clear, rather than suggesting the same knob action in both states.

**Sources:** `app/ui/edit.c: ed_knob, ed_value, ed_turn, ed_bar_tool`; `app/ui/main.c: foot_knob, draw_foot`.

### SEQ

**Current behavior:** The reachable lanes are HITS 1–16, HITS 17–32, KICK, SNARE, HAT. HITS K1 SLICE, K2 NUDGE, K3 QUANT, K4 DELETE. Drum lanes K1 FILL, K2 ROTATE, K3 CLEAR / 4X4, K4 COPY.

**Stale TAKE residue:** Both `SEQL` and `SEQ_LANE_NAME` still contain a TAKE entry, but the page cycles only through the five lanes above (`SL_SHOTS` is the upper bound). The TAKE entry is unreachable UI residue. The main PRD still describes TAKE as a current SEQ lane; that documentation is stale. Remove the dead label/constant where safe and correct the PRD. Do not reintroduce TAKE into the control map.

**Directional behavior:** HITS K4 only deletes when turned left; turning right does nothing. K1 on an empty step adds a hit only when turned right. This is implemented, but the generic labels do not explain the directional contract.

**Sources:** `app/ui/seq.c: lane_knob, SEQ_LANE_NAME`; `app/ui/rec.c: seq_value, seq_turn, seq_clear, draw_seq`; `app/ui/main.c: SEQL, page_say`; `docs/PRD.md: R-06`.

### LFO — MIXER

**Current sections:** LEVELS, ROUTE, GROOVE. ROUTE walks BREAK, LOOPS, SHOTS, MASTER. Without SEL, K1–K3 remain source-level controls; SEL + K1–K4 edit the selected route row. PRESETS selects IN AT for source rows. GROOVE uses K1 SWING.

**Existing visual behavior:** LEVELS dims absent loop/shot sources in the full-screen mixer body.

**Gap:** The foot's LOOPS / SHOTS values say `NONE` when the pack has no such source, but remain white. Dim the label and value in this state. Keep route settings editable if they configure a future/next pack source; do not treat every zero send/wet value as an unavailable feature.

**Sources:** `app/ui/mixer.c: rt_value, rt_turn, mix_value, draw_levels, draw_mixer_view`; `app/ui/main.c: knob_turn, foot_knob, draw_foot`.

### TAP TEMPO

**Current controls:** K1 TEMPO, K2 FINE, K3 HALF / X2, K4 CLICK. White keys and ENV tap. K1–K3 are unavailable while an external clock is active; K4 remains usable.

**Gap:** The external-clock body communicates the source, but the foot does not dim K1–K3 to show that they are unavailable. Dim only K1–K3 while external clock is active; leave K4 active.

**Source:** `app/ui/main.c: tap_knob, knob_value, draw_foot`; `app/ui/screen.c: draw_tap`.

## Prioritized implementation list

1. **Correctness:** EDIT EVENT MOVE K1 is labelled but has no handler.
2. **Availability:** LOOP controls on built-in breaks are presented as active although they cannot edit anything.
3. **State styling foundation:** foot values are always white. Introduce a per-control state result so OFF / BYPASS / NONE / unavailable states dim both label and value, without locking editable controls.
4. **Navigation:** add persistent MAIN + MORE tabs to direct ARP loop/shot views. The main FX effect view and PACK editor already show their part chips together.
5. **EDIT clarity:** reflect SEL-dependent actions in the displayed knob labels.
6. **SEQ cleanup:** remove unreachable TAKE residue and correct the stale PRD R-06 description.
7. **Conditional availability:** dim absent LOOPS / SHOTS mixer controls and TAP K1–K3 under external clock.

## Not changed by this audit

No firmware behavior was changed, no audio/render path was modified, and no physical-device test was run. The findings above are source-verified and should be implemented in small, independently testable changes after this audit is accepted.
