# CHOPPAH — Phase 2: MATHCORE Transitions

**Feature product requirements document** · v0.1 · 1 Dec 2026  
**Parent:** [CHOPPAH firmware PRD](PRD.md)  
**Phase 1 dependency:** [Fills & Section Transitions](PRD_FILLS.md)  
**Related:** [MATHCORE Queue & Layered Sample Engine](PRD_MATHCORE.md) · [MATHCORE Groove Fidelity](PRD_MATHCORE_GROOVE.md) · [Packs v2](PRD_PACKS.md)  
**Repository:** `profikid/fm1-break-choppah`  
**Status:** Proposed; this document defines the next product phase, not shipped behaviour.

---

## 1. Purpose

Phase 1 establishes **fills as reusable audio assets**: built-in and pack-provided samples that can be previewed, selected and played between sections.

Phase 2 makes transitions an intentional part of CHOPPAH's performance model. **MATHCORE Transitions** coordinate the outgoing groove, an optional fill, and the incoming groove or break. They make section changes musical and controllable rather than abrupt.

A transition is a timed handoff:

1. The current section continues.
2. At the configured point, MATHCORE prepares and launches a transition.
3. An optional fill sample plays in the transition window.
4. The destination section or break starts at the defined landing boundary.
5. The destination's groove / scene becomes active in sync with the new audio.

**Critical requirement:** when the performer selects a new break while playback is running, CHOPPAH must be able to play a selected fill between the currently playing break and the newly selected break. This must work even when the user is not explicitly changing a MATHCORE scene. The fill is the bridge; the new break is the landing.

Phase 2 builds on Phase 1's fill catalogue, metadata, playback and pack support. It must not duplicate the fill asset system.

## 2. Product principles

- **Fill assets remain first-class samples.** MATHCORE references fill IDs; it does not own copies of fill audio.
- **Transitions coordinate, not synthesize.** All audible transition material comes from sample playback and existing sample-processing capabilities.
- **Break changes are transitions too.** Selecting a different break while playing can queue a fill-assisted handoff.
- **One clock, one landing.** Outgoing audio, fill playback and destination start are scheduled against the existing master transport.
- **Performable, not a DAW arranger.** Common transitions need a small number of obvious controls and safe defaults.
- **Predictable by default.** No surprise random transitions; optional variation is bounded and repeatable.
- **Graceful degradation.** If a fill is unavailable or cannot be prepared in time, the user gets a clear fallback rather than a late or broken transition.

## 3. Scope and relationship to Phase 1

### Phase 1 — Fill assets (PRD_FILLS.md)

Owns:
- Built-in and pack-provided fill audio.
- Fill metadata, IDs, catalogue and browser.
- Preview, load, playback and quantised manual trigger.
- Basic fill-to-next-section handoff.
- Pack builder / Hub export and firmware installation.

### Phase 2 — MATHCORE Transitions (this PRD)

Owns:
- Transition requests and lifecycle.
- Coordinating current scene / break, optional fill and destination scene / break.
- Fill selection policies for scene changes and break changes.
- Transition timing, landing and cancellation/replacement behaviour.
- MATHCORE transition macros / profiles and visual feedback.
- Combined acceptance across Phase 1 fill playback and MATHCORE.

Phase 2 must reuse Phase 1 fill IDs and fill player interfaces. It must not introduce another fill format or a parallel fill browser.

## 4. Core model and terminology

| Concept | Meaning |
|---|---|
| Source | Currently playing break and/or MATHCORE scene |
| Destination | Break and/or MATHCORE scene requested next |
| Transition request | A queued source-to-destination handoff |
| Transition profile | Rules for timing, fill choice, source behaviour and landing |
| Fill asset | The Phase 1 audio sample used as transition material |
| Transition window | Musical interval in which the fill or other sample-based transition activity occurs |
| Landing | Exact musical boundary at which the destination becomes active |
| Break transition | A destination break change, optionally with a fill in between |
| Scene transition | A MATHCORE scene / groove change, optionally with a fill |
| Transition state | IDLE, QUEUED, PREPARING, FILLING, LANDING, COMPLETE or FAILED |

A transition may change:
- Only the break.
- Only the MATHCORE scene.
- Both the break and scene together.

The transition coordinator must treat these as one atomic musical handoff when both change together. Avoid a state where the new break is playing under the old scene unintentionally, or vice versa.

## 5. Primary user journeys

### 5.1 Select a new break with a fill between breaks (mandatory)

1. The user is playing break A.
2. The user browses/selects break B.
3. Instead of switching immediately, CHOPPAH queues break B as the destination.
4. The configured break-transition policy chooses a fill (specific, next, or none).
5. CHOPPAH plays break A until the transition start boundary.
6. The fill plays for its declared musical duration.
7. Break B starts exactly at the fill's end boundary.
8. The MATHCORE scene / groove continues, resets or changes according to the transition profile.

The user must be able to choose whether break changes use:
- **No fill:** switch at the next safe musical boundary.
- **Selected fill:** always use the chosen fill.
- **Per-pack / automatic selection:** choose a compatible fill from the active pack according to explicit deterministic rules (P1; never random by default).
- **Ask each time:** queue the break change and let the performer confirm a fill or no-fill option.

Default recommendation: use the currently selected fill if one is assigned to break transitions; otherwise no fill. Never silently choose an unrelated fill.

### 5.2 Change MATHCORE scene with a fill

1. A scene is playing.
2. The performer requests a different scene (preset, shortcut or chain action).
3. The transition policy decides whether a fill is used.
4. The source scene continues until the fill begins.
5. During the fill, the source groove may continue, simplify or stop according to the profile.
6. The destination scene starts at the fill's end / landing boundary.

Scene changes without a fill must remain possible and preserve existing MATHCORE behaviour.

### 5.3 Change break and scene together

1. The performer selects a new break and a destination scene.
2. CHOPPAH creates one transition request with both destinations.
3. The fill plays between the old and new break.
4. At landing, the new break and destination scene become active together.
5. Any scene references to roles/slices are resolved against the destination break's current automatic Slice Map; missing roles remain silent and visibly reported.

### 5.4 Live performance override

The performer can request:
- Immediate next-boundary transition.
- Next-bar transition.
- Next-phrase transition.
- Cancel a queued transition before it enters playback.
- Replace the pending destination while preserving the currently playing source.
- Skip the fill and land at the next valid boundary.

Exact hardware gestures are an interaction-design deliverable; do not invent key combinations that conflict with existing FM-1 controls.

## 6. Transition profiles

A transition profile is a reusable set of rules. The initial version should expose a compact set of factory profiles, with user editing only where the hardware UI permits.

Suggested profiles:

| Profile | Source behaviour | Fill | Landing |
|---|---|---|---|
| CLEAN CUT | Continue to boundary | None | Next bar |
| FILL BRIDGE | Source plays until fill starts, then is replaced | Selected fill | Fill end |
| BREAK ROLL | Source groove continues until fill | Selected roll / drum fill | Fill end |
| GROOVE CARRY | Keep MATHCORE groove running through break change | Optional fill | New break at fill end |
| SCENE DROP | Source groove runs until transition window | Optional fill | Destination scene at fill end |
| BREAK + SCENE | Source break and scene coordinated | Optional fill | New break and scene atomically |

Do not imply generated risers, sweeps or synthesized drum rolls. If a profile uses a riser or roll, it must reference an audio asset or use an existing sample-only event operation.

### 6.1 Source behaviour options

- **Continue:** source break / groove plays until the fill starts.
- **Mute on fill:** source break is muted while fill plays; default for FILL BRIDGE.
- **Carry groove:** MATHCORE groove events continue over the fill if their sample references and voice budget permit.
- **Stop groove:** stop source scene events at fill start; destination scene begins at landing.
- **Replace:** fill takes the main sample voice for the transition window.

The initial release should not promise arbitrary multi-deck overlap. Reuse the proven single-voice / sample playback model and explicitly define any allowed overlap based on measured hardware resources.

## 7. Fill selection and pack integration

The fill catalogue remains owned by PRD_FILLS.md and PRD_PACKS.md. MATHCORE adds selection policies:

- **FIXED:** a specific stable fill asset ID.
- **PACK NEXT:** next compatible fill in the selected pack's deterministic order.
- **TAG MATCH:** choose from fills whose tags match the transition intent (e.g. snare, kick, breakbeat, glitch).
- **NONE:** no fill.

Requirements:
- Selection must be deterministic and visible before playback.
- If a referenced fill is missing, mark the transition unavailable or fall back only according to an explicitly configured fallback.
- Pack removal / update must not silently redirect a fixed fill reference to another asset.
- A pack may provide suggested transition tags or default fill assignments, but the user can override them.
- Pack metadata may define a default fill for break-to-break changes; it must reference a stable fill ID.
- Hub and firmware must resolve the same stable IDs and compatible metadata.

## 8. Functional requirements

| ID | Requirement | Priority | Acceptance |
|---|---|---:|---|
| MT-001 | Provide a transition coordinator shared by break and MATHCORE scene changes | P0 | Both request types use one lifecycle and scheduler |
| MT-002 | Queue a new break selection while transport is running | P0 | Active break remains unchanged until the scheduled handoff |
| MT-003 | Allow a fill between current and newly selected break | P0 | Break A → fill → break B, with B starting exactly at fill end |
| MT-004 | Allow break change without fill | P0 | A → B at the selected safe boundary |
| MT-005 | Support a fixed selected fill for break transitions | P0 | The selected stable fill ID is used, not a slot index |
| MT-006 | Allow fill policy NONE / FIXED; PACK NEXT and TAG MATCH may be P1 | P0/P1 | Policy is deterministic and visible |
| MT-007 | Queue MATHCORE scene changes through the transition coordinator | P0 | Existing scene switch behaviour remains available with no fill |
| MT-008 | Use one transition request for simultaneous break + scene change | P0 | Break and scene become active atomically at landing |
| MT-009 | Support transition profiles | P1 | At least CLEAN CUT, FILL BRIDGE and BREAK + SCENE profiles work |
| MT-010 | Configure source behaviour during transition | P1 | Selected continue/mute/carry/stop behaviour is deterministic |
| MT-011 | Support quantisation to next beat, bar or phrase | P0 | Requested quantisation is respected against internal and external clock |
| MT-012 | Land destination exactly at fill end | P0 | No drift, late start, gap or unintended overlap |
| MT-013 | Queue, cancel or replace a pending transition | P0 | Current playback is not interrupted; state changes are visible |
| MT-014 | Handle requests received during a fill | P1 | Latest-request policy is deterministic; default is queue/replace only at safe landing |
| MT-015 | Display transition state and destination | P0 | Performer can see queued fill, source, destination and landing |
| MT-016 | Provide a manual fill trigger independent of section change | P0 dependency | Phase 1 manual trigger remains functional |
| MT-017 | Persist transition defaults and stable fill references | P1 | Save/reboot restores configuration; stale references are reported |
| MT-018 | Rebind role-based scene data to destination break's Slice Map | P0 | No stale slice indices leak across break changes |
| MT-019 | Respect sample voice, CPU, RAM and flash limits | P0 | Worst-case tests pass on real FM-1 |
| MT-020 | Preserve MIDI clock phase and transport continuity | P0 | No clock reset during a break or scene transition |
| MT-021 | Allow pack-level default fill assignment for break changes | P1 | Pack default is used only when user policy allows it |
| MT-022 | Expose a no-fill fallback for missing/unloadable fill | P0 | Safe clean-cut handoff occurs only if configured; otherwise request is rejected visibly |

## 9. Timing and transition state machine

### 9.1 State flow

`IDLE → QUEUED → PREPARING → FILLING → LANDING → COMPLETE`

For a no-fill transition:

`IDLE → QUEUED → PREPARING → LANDING → COMPLETE`

Failure may occur during PREPARING. A failed transition must not partially apply its destination.

### 9.2 Scheduling rules

- All transition timing derives from the existing MATHCORE / break master clock and MIDI sync.
- A transition request records source identity, destination break ID (if any), destination scene ID (if any), fill ID / policy, quantisation, and source behaviour.
- Prepare and validate the destination break, fill sample and scene data before the transition window. Do not start a fill if the destination cannot be loaded and verified.
- A break selection made during playback is a queued request, not an immediate destructive load.
- For a fill bridge, compute fill start as landing boundary minus declared fill duration. If the performer requests the change too late to prepare the fill, move the whole transition to the next valid boundary or reject it with feedback; never play a shortened fill unexpectedly.
- At landing, apply destination break and scene in one scheduler transaction.
- Preserve master clock and MIDI phase. A break / scene transition must not issue transport stop/start.
- If the destination sample's BPM differs, apply the supported repitch / rate matching and align its first downbeat to landing.
- If the selected fill's tempo or duration cannot be reconciled within supported playback limits, report incompatibility before committing the request.
- Quantisation defaults should be conservative: next bar for break changes, next scene boundary for scene-only changes, with user override.

### 9.3 Request collision policy

- Before PREPARING: a new request replaces the pending destination by default; source playback is untouched.
- During PREPARING: allow replacement only if all assets can be revalidated before the transition start; otherwise defer to the next boundary.
- During FILLING: do not cut the fill or retarget its landing unexpectedly. Queue the latest request for after the current landing, unless the performer explicitly cancels.
- During LANDING: ignore new requests until the atomic handoff completes.
- Manual stop remains immediate and follows existing transport safety rules.

## 10. MATHCORE integration

MATHCORE remains responsible for scene rhythm, phrase length, lane variation, density, math, speed and chaos. The transition coordinator is responsible for handoff timing and fill playback.

### 10.1 Scene transition behaviour

- A scene's existing LOOP / ONCE behaviour remains intact.
- A transition may request the destination scene at the next beat, bar, phrase or fill end.
- For a fill-assisted transition, source-scene events follow the selected source behaviour; destination-scene events begin at landing.
- ONCE scenes must finish or be intentionally superseded according to the selected profile; do not accidentally leave an ONCE scene half-played.
- Existing queue / chain controls must continue to work when no transition profile is active.

### 10.2 Break change behaviour under MATHCORE

When the break changes:
- The destination break is loaded and its automatic role map is computed before landing.
- The active scene can be carried across the break change if its role-based definition is valid.
- Since scene lanes refer to roles, resolve their slices against the new break's role map at landing; do not persist old break slice indices as if they were valid in the new break.
- If a role is missing in the destination break, that lane is silent and the existing missing-role indicator is shown.
- If a selected scene is explicitly break-specific in a future version, validate its compatibility before queueing.

### 10.3 Transition macros (future within Phase 2)

Provide a small set of bounded macros only after the deterministic handoff works:
- **BUILD:** increases activity in the source groove or selects a prepared fill variation.
- **SPACE:** reduces source density / removes selected events before the fill.
- **FILL:** selects fill asset / variation and its duration.
- **LAND:** controls how the destination groove enters (e.g. immediate at boundary or staged on the first beat).

Macros may alter sample-event scheduling or select sample assets. They must not synthesize audio, create unbounded event density or compromise the exact landing.

## 11. UI / performance feedback

The live interface should answer four questions immediately:
1. What is playing now?
2. What is queued next?
3. Which fill will bridge the change?
4. When does the new break / scene land?

Minimum feedback:
- Source break / scene.
- Destination break / scene.
- Fill name and duration, or explicit NO FILL.
- Quantisation target / landing countdown.
- Transition state: queued, preparing, filling, landing.
- Warning when the selected fill is missing, too long, incompatible or unavailable.
- Clear indication when a break change is queued rather than already active.

The exact FM-1 button/encoder mapping must be designed against the current panel and existing MATHCORE LIVE / HOME / EDIT navigation. Do not take away existing black-key scene shortcuts, white-key slice triggering or pad behaviour without an explicit product decision.

## 12. Acceptance scenarios

### A. Break A → fill → break B (P0)
1. Start break A and let it loop.
2. Select break B while playback is running.
3. Choose FILL BRIDGE and a one-bar fill from the built-in library.
4. Confirm the UI shows A → fill → B and the landing boundary.
5. Let playback reach the fill start.
6. Confirm the fill plays for its complete declared duration.
7. Confirm break B starts exactly at the fill end.
8. Confirm the transport and external MIDI clock phase never reset.

**Pass:** no abrupt break switch, no truncated fill, no late destination, no click or audio underrun.

### B. Break change without fill (P0)
1. Play break A.
2. Select break B and choose NO FILL.
3. Confirm B starts at the next configured safe boundary.

**Pass:** existing clean break-switch behaviour is preserved as a selectable policy.

### C. Scene change with fill
1. Run MATHCORE scene A.
2. Request scene B with a selected fill.
3. Confirm source behaviour during the fill.
4. Confirm scene B starts at the fill end.

**Pass:** the fill and scene handoff are phase-locked; scene B's first event lands at the expected tick.

### D. Break and scene change together
1. Play break A with scene A.
2. Request break B and scene B as one transition.
3. Use a pack-provided fill.
4. Confirm break B and scene B become active together.
5. Confirm destination role mapping is resolved against break B.

**Pass:** no intermediate mismatch between break and scene; missing roles are reported.

### E. MIDI clock and request collisions
1. Follow external MIDI clock.
2. Queue a fill-assisted break change.
3. Replace the destination before preparation.
4. Issue another request while the fill is playing.
5. Confirm deterministic queue/replace behaviour.

**Pass:** no drift, no interrupted fill, and the latest request is handled at the documented safe boundary.

### F. Missing fill / destination failure
1. Queue a transition referencing a removed or corrupt fill, or a destination that fails validation.
2. Confirm the request is rejected or uses the explicitly configured no-fill fallback.
3. Confirm the current break and scene continue unchanged.

**Pass:** no partial transition and no silent substitution.

## 13. Dependencies and implementation order

1. **Phase 1 complete:** fill IDs, metadata, playback, pack support and basic section handoff from PRD_FILLS.md.
2. Add a platform-independent transition request model and deterministic state machine.
3. Add queued break selection and fill-bridged break switching first (the primary user requirement).
4. Integrate MATHCORE scene changes through the same coordinator.
5. Add atomic break + scene transitions and destination role-map rebinding.
6. Add transition profiles and optional macros.
7. Finish FM-1 UI, Hub / pack defaults, MIDI-clock scenarios and real-device resource validation.

Do not start by implementing transition macros or visual effects. The essential product value is the exact, reliable handoff: break A → fill → break B.

## 14. Non-functional requirements

- No allocations or unbounded work in the audio render callback.
- No independent transition clock or floating-point timing accumulation.
- No flash/RAM/CPU assumptions without measurement on the target firmware and FM-1.
- Preload/validate all required assets before the transition begins.
- Audio remains click-free at fill start/end and break/scene landing.
- A failed transition leaves the source state intact.
- Existing break playback, split modes, MATHCORE scenes, groove events, FX, white-key performance and MIDI sync remain regression-tested.
- Host engine tests must assert exact transition event ticks and sample offsets; real-device tests must measure resource headroom.

## 15. Delivery milestones

| Milestone | Scope | Exit criteria |
|---|---|---|
| T0 — Phase 1 contract | Confirm fill catalogue/player/pack APIs and metadata | Stable IDs and timing metadata available to transition coordinator |
| T1 — Transition engine | Request model, state machine, quantisation, cancellation/replacement | Host tests prove deterministic state flow and exact landing |
| T2 — Fill-assisted break switching | Queue break selection and play fill between old/new break | Acceptance A passes on host and FM-1 |
| T3 — MATHCORE scene integration | Route scene changes through coordinator; no-fill compatibility | Existing scene/chain scenarios pass |
| T4 — Atomic break + scene | Destination break and scene land together; role map rebound | Acceptance D passes |
| T5 — Profiles and UI | Factory profiles, controls, status feedback and persistence | Device workflow usable without computer |
| T6 — Hardening and release | MIDI clock, missing assets, collision handling, soak/resource tests, manual | All P0 acceptance scenarios pass on target hardware |

## 16. Explicitly deferred

- AI-generated fill composition.
- Automatic stem separation or drum transcription on the FM-1.
- Unbounded generative transition patterns.
- Arbitrary multi-deck audio overlap unless separately proven within resource budgets.
- Complex conditional song arrangement.
- MATHCORE creating new fill audio from scratch.

---

## 17. References

- [Phase 1 — Fills & Section Transitions](PRD_FILLS.md)
- [MATHCORE Queue & Layered Sample Engine](PRD_MATHCORE.md)
- [MATHCORE Groove Fidelity](PRD_MATHCORE_GROOVE.md)
- [Packs v2](PRD_PACKS.md)
- [Parent firmware PRD](PRD.md)
