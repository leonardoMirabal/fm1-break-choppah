# CHOPPAH — Fills & Section Transitions

**Feature product requirements document** · v0.1 · 1 Dec 2026  
**Parent:** [CHOPPAH Sample Break Chopper PRD](PRD.md)  
**Related:** [Packs v2](PRD_PACKS.md) · [MATHCORE](PRD_MATHCORE.md) · [Phase 2 — MATHCORE Transitions](PRD_MATHCORE_TRANSITIONS.md)  
**Repository:** `profikid/fm1-break-choppah`  
**Status (1 Dec 2026): each requirement's state is in [STATUS.md](STATUS.md) (issue #12).** The fills are built: a
first-class asset type in the firmware, the pack format and the builder, with two built-in fills (the flash's room set
that number; a wider starter library belongs in an official pack, §6). The hub's own library and pack maker for fills
are issue #129 in the private `choppah-hub`; the shared half (`app/site/chpk.js`, the builder's fill authoring) is here.

---

## 1. Product definition

A **fill** is a pre-recorded sample containing a drum fill or rhythmic turnaround, intended to bridge two musical sections. It is not a generated drum pattern, synthesised voice, effect preset, or ordinary full-length break.

CHOPPAH must make fills first-class sample assets. A performer can select a fill, associate it with a section change, and have it play at the musically correct point so the next section starts cleanly.

Fills must be available as:
- A small built-in starter library supplied with CHOPPAH.
- User-provided fill samples included in installable/shareable packs.
- Fill assets selectable independently of the break currently being played.

**Product boundary:** this PRD specifies fill assets, pack representation, playback and straightforward section-change triggering. It does not specify MATHCORE-generated transitions or algorithmic manipulation of fills. Those belong to a later MATHCORE transitions PRD.

## 2. Goals

1. Make a real audio fill easy to use between two sections.
2. Provide reliable, tempo-synchronised playback with predictable start and end points.
3. Include a useful built-in collection without compromising the FM-1's flash, RAM, audio or sample-bank constraints.
4. Let pack creators distribute fills alongside breaks and other sample assets.
5. Keep the fill asset independent from the section/transition that uses it, so the same fill can be reused.
6. Preserve the sample-only product direction.

## 3. Non-goals

- Synthesising snare rolls, kick rolls, risers, sweeps or other transition sounds.
- Replacing the fill sample with a sequence of MATHCORE events.
- AI-generated fills or automatic audio composition.
- Full song arrangement / DAW-style timeline.
- Complex transition automation, probability systems or generative transformations.
- Requiring simultaneous playback of multiple full-length breaks.
- Requiring time-stretch in the first version; repitching is the baseline where tempo adaptation is needed.

## 4. Core concepts

### 4.1 Fill asset

A fill asset is a bounded audio sample with metadata describing its intended musical duration and playback characteristics. Examples include:
- One-bar snare or breakbeat turnaround.
- Half-bar kick/snare pickup.
- Two-bar percussion phrase.
- Tom or cymbal-led transition.
- Glitch, chopped-break or reverse-drum fill.

A fill may be dry or processed in its source audio. CHOPPAH plays the supplied audio; it does not reconstruct the fill from individual drum hits.

### 4.2 Section

A section is the current or next musical part represented by the active break/pattern arrangement. The initial implementation only needs a simple current-section → next-section handoff; it must not require a complete song arranger.

### 4.3 Fill assignment and trigger

A fill can be selected independently and assigned to a transition. A trigger requests that the fill play at the next valid musical transition point. The transition policy determines how the outgoing break behaves while the fill plays and when the next section begins.

## 5. Functional requirements

| ID | Requirement | Priority | Acceptance |
|---|---|---:|---|
| FILL-001 | Provide a dedicated fill asset type in the firmware/pack model | P0 | A fill is distinguishable from a break and a one-shot in metadata and UI |
| FILL-002 | Ship a built-in starter set of fills | P0 | Built-in fills can be browsed, previewed, selected and played without user upload |
| FILL-003 | Select a fill independently of the active break | P0 | Changing the active break does not silently change the selected fill |
| FILL-004 | Trigger a fill manually | P0 | Trigger can be quantised to a defined musical boundary while transport is running |
| FILL-005 | Trigger a fill as part of a section change | P0 | The selected fill bridges the outgoing section and the next section |
| FILL-006 | Support musical fill lengths of 1/2, 1 and 2 bars | P0 | Fill start/end are aligned to the master transport; actual sample duration is validated against metadata |
| FILL-007 | Support beat/sub-bar lengths where metadata permits | P1 | At minimum 1/4, 1/2 and 1 bar can be represented without rounding drift |
| FILL-008 | Tempo-match fill playback using repitch/rate adjustment | P0 | Fill reaches its musical end at the intended transition boundary across the supported BPM range |
| FILL-009 | Define outgoing-break behaviour during a fill | P0 | At minimum support: continue until fill starts, then mute/replace; or continue underneath only when explicitly selected and resource-safe |
| FILL-010 | Start the next section on the fill's intended end boundary | P0 | No unintended gap, overlap or late section start in deterministic transport tests |
| FILL-011 | Provide fill preview without changing the live transport or current section | P1 | Preview is clearly distinct from live triggering |
| FILL-012 | Allow a fill to be triggered without changing section | P1 | A fill can be used as a live embellishment and the current section resumes/continues according to its configured policy |
| FILL-013 | Persist selected fill and transition settings | P0 | Save/reboot/recall restores the same assignment and behaviour |
| FILL-014 | Handle missing or invalid fill assets safely | P0 | No crash or silent substitution; show a useful missing/invalid asset state |
| FILL-015 | Bound voice, decode and memory usage | P0 | Fill playback does not cause audio underruns at supported maximum configuration |

### 5.1 Transition playback policies

The initial user-facing model should remain small and understandable:

- **Replace:** the fill takes over from the outgoing break for its duration; the next section starts at the fill end.
- **Overlay (optional / resource-gated):** the fill plays over the outgoing break. Only expose this if voice and mixing budgets support it reliably.
- **Fill only:** the fill plays as a standalone live accent without requesting a section change.

The default section-change behaviour should be **Replace**. Do not silently layer two full-length break streams.

## 6. Built-in fill library

The built-in library should provide variety rather than a large collection of near-duplicates. The initial target is 8–16 fills, subject to measured flash/storage budget.

Suggested starter coverage:
- Short half-bar pickup.
- One-bar snare roll / turnaround.
- One-bar breakbeat turnaround.
- Kick-led fill.
- Tom/percussion fill.
- Cymbal/reverse-led fill.
- Syncopated or displaced fill.
- More aggressive chopped/glitch fill.

Requirements:
- Every built-in fill has a stable ID and human-readable name.
- Metadata includes duration, source/native BPM where known, and tags.
- Built-in assets must use the same playback and validation path as pack-provided fills.
- If the built-in collection cannot fit safely in firmware storage, keep the starter fills in a separately installable official pack; do not exceed the firmware flash budget to force them into the binary.

## 7. Pack integration

Fills are pack assets and must be distributable with breaks. A pack may contain zero or more fills.

### 7.1 Pack authoring

The pack builder / Hub workflow should allow a creator to:
- Add WAV fill files.
- Name and tag each fill.
- Set or detect native BPM.
- Set musical duration (beats/bars) and inspect the detected duration.
- Preview the fill at native tempo and at the target pack tempo.
- Trim leading/trailing silence and define the musical start/end.
- Normalise with headroom and resample/encode to a supported device format.
- Validate duration, sample rate, encoded size and device compatibility before export.

### 7.2 Fill metadata

Minimum logical metadata:

| Field | Required | Notes |
|---|---|---|
| Stable asset ID | Yes | Unique within pack; stable across pack revisions where the asset is unchanged |
| Name | Yes | Display name |
| Audio payload reference | Yes | Points to encoded sample data |
| Native BPM | Recommended | Unknown may be represented explicitly |
| Musical duration | Yes | Beats or bars; do not infer solely from rounded milliseconds |
| Time signature / beat basis | Recommended | Initial playback remains compatible with CHOPPAH's master transport |
| Tags | Optional | e.g. snare, kick, breakbeat, tom, reverse, glitch |
| Source sample rate | Yes | Used for validation and decoding |
| Version / checksum | Yes | Integrity and migration |

The exact on-disk encoding is an implementation decision. Prefer extending the existing versioned pack format compatibly; do not silently reinterpret existing break slots as fills.

### 7.3 Pack behaviour

- A pack can contain breaks and fills together.
- Installing a pack makes its fills available in the fill browser.
- Removing a pack must not leave dangling references in saved patterns/settings.
- If a selected fill is removed, report it as unavailable and require reassignment; never substitute another fill by array position.
- Existing packs without fill entries remain valid and load exactly as before.
- Pack upload retains the existing safe write/verify/commit order.
- Hub export and firmware install must agree on IDs, duration metadata and checksums.

## 8. Firmware interaction requirements

The fill workflow should be reachable during performance without deep menu navigation.

Minimum workflow:
1. Open the fill browser.
2. Preview and select a fill.
3. Choose or confirm its musical length and transition policy.
4. Request a fill / section change.
5. Receive clear feedback that the fill is queued and the target section will start at its end.

UI should communicate:
- Selected fill name and length.
- Whether it is built-in or from a named pack.
- Native BPM and current playback rate/tempo match where useful.
- Queued / playing / completed state.
- Next section or break, when a section change is pending.
- Missing asset / unsupported duration warnings.

The exact FM-1 key/encoder mapping is intentionally left for a hardware-aware interaction design pass. Do not overload the existing performance controls without documenting conflicts with slice triggering, split-break controls and MATHCORE.

## 9. Timing and audio-engine constraints

- Use the existing master transport clock; do not create an independent fill timer.
- Schedule fill start/end against musical ticks or fixed-point phase, not accumulated floating-point milliseconds.
- Quantised triggers must behave consistently with internal and external MIDI clock.
- Define whether a queued request targets the next beat, bar or phrase boundary; the selected mode must be visible to the performer.
- A fill's declared musical duration is authoritative. Validate the decoded sample length against it within a documented tolerance.
- Repitch/rate matching must preserve exact musical end alignment; handle small source-duration discrepancies without accumulating drift.
- Define deterministic behaviour if a new fill is requested while another fill is queued or playing (latest request replaces queued request; do not abruptly interrupt an already-playing fill unless an explicit cancel action exists).
- Avoid decoding or buffering multiple large samples if the FM-1 memory budget cannot sustain it.
- Voice stealing, fades and end-of-sample handling must be click-free.
- If a fill cannot be loaded in time for the requested boundary, do not start it late; report the missed trigger and continue safely.

## 10. Architecture guidance

Adapt to existing modules rather than introducing duplicate playback engines.

Logical responsibilities:
- **Fill catalogue:** stable IDs, source pack, metadata and availability.
- **Fill asset loader:** validation, decode/preload and safe error reporting.
- **Fill player:** sample voice playback, rate matching and boundary-safe stop.
- **Transition coordinator:** queues fill trigger and next-section handoff against the master clock.
- **Pack integration:** parse, validate, install and remove fill assets.

The fill player should reuse the existing sample voice, clock, interpolation, fade and sample-bank infrastructure wherever possible. Do not add a synthesizer or a second independent transport.

### 10.1 Persistence and compatibility

- Version any new pack and saved-setting fields.
- Old packs with no fill catalogue remain valid.
- Old settings/patterns load with no selected fill and no pending transition.
- A failed migration must not overwrite the previous valid pack or saved state.
- Asset references use stable IDs, not slot indices alone.

## 11. Acceptance scenarios

### A. Built-in fill between sections
1. Start playback of section A.
2. Select a built-in one-bar fill.
3. Queue section B with the fill transition.
4. Confirm the fill begins at the configured musical boundary.
5. Confirm section A is replaced according to policy.
6. Confirm section B starts exactly at the fill end.

**Pass:** no late trigger, gap, unintended overlap, click or transport reset.

### B. Pack-provided fill
1. Create a pack containing at least one break and two fills of different lengths.
2. Install the pack.
3. Select and preview each fill.
4. Use one fill for a section transition.
5. Remove the pack and reload saved state.

**Pass:** pack fills are discoverable and playable; removal produces a clear unavailable-asset state without corrupting settings.

### C. External clock
1. Synchronise CHOPPAH to MIDI clock.
2. Queue a fill and section change.
3. Vary tempo within the supported range.
4. Repeat with a half-bar and one-bar fill.

**Pass:** fill and section boundaries remain locked to the external master clock.

### D. Regression and resource limits
1. Run existing break playback, slicing, split-break, sample-lane and MATHCORE scenarios.
2. Trigger fills at the maximum supported voice/FX load.
3. Run a sustained playback soak.

**Pass:** existing features remain unchanged; no scheduler overflow, memory corruption or audio underrun.

## 12. Delivery milestones

| Milestone | Scope | Exit criteria |
|---|---|---|
| F0 — Asset and format design | Finalise fill metadata, pack compatibility and storage budget | Format reviewed; old packs pass regression fixtures |
| F1 — Playback foundation | Catalogue, load, preview and manual quantised trigger | Built-in and test fill samples play reliably |
| F2 — Section handoff | Replace policy and deterministic next-section start | Acceptance scenario A passes |
| F3 — Pack support | Hub/builder authoring, export, install, removal and validation | Acceptance scenario B passes end-to-end |
| F4 — Release readiness | UI polish, manual, external clock, soak and regression | All P0 requirements and acceptance scenarios pass |

## 13. Relationship to existing requirements

- Parent PRD §5 defines sample playback and voice constraints.
- Parent PRD §6.4 R-043 currently describes generated phrase-ending event variations. That is **not** the same feature as a fill sample. Keep the distinction explicit: R-043 is a sample-event pattern variation; this PRD defines a discrete audio asset used as a transition.
- Parent PRD §8 covers sample FX; fills are source audio, not an FX preset.
- Parent PRD §10 and PRD_PACKS.md define the existing pack workflow to extend.
- MATHCORE transition generation and manipulation are explicitly deferred. Future MATHCORE work may consume fill assets, but must not be a prerequisite for this feature.
