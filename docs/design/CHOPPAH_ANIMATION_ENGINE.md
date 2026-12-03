# CHOPPAH Animation Engine (CAE)

**Status:** design proposal; this PR changes documentation and visual concepts only.  
**Target:** M-VAVE FM-1 / JieLi AC791N, 240 × 240 colour TFT.

## Executive decision

Build a small, deterministic, allocation-free animation layer on top of the existing UI drawing path. Do not add a second framebuffer, general-purpose image decoder, GIF decoder, or stored full-screen frame sequences.

The first implementation should improve existing motion and feedback (waveform playhead, slice focus, meters, tutorial progress, screen transitions) while reducing unnecessary redraws. It must not be treated as permission to spend the remaining firmware memory budget.

## Repository facts verified

- app/ui/screen.c already draws the splash/intro and tap-tempo metronome animation. The intro reveals 16 mark bars at INTRO_STEP intervals; tap tempo redraws its metronome at about 25 Hz.
- app/ui/common.c owns UI state, page state, redraw flags and shared waveform rendering. Its comments explicitly describe waveform cache pressure and use of the pool.
- app/ui/main.c owns input and frame/render orchestration. The recent tutorial work deliberately avoids continuously redrawing the page behind the static guide overlay.
- app/docs/MANUAL.md describes splash, waveform, slice blocks, playhead and meter behaviours.
- docs/STATUS.md records a tight firmware budget. Dated snapshots show the image approaching the 581,564-byte app slot and .data + .bss approaching the 98,304-byte limit. Pool usage is also constrained. These are historical snapshots, not a substitute for a fresh build of the PR head.

**Implication:** the earlier conversational suggestion of a 12 KB animation subsystem is not an approved budget. The project already has little headroom. This design makes no claim that a new engine can fit until a fresh build proves it.

## Goals

1. One shared timing/lifecycle model for UI animations.
2. Reuse existing drawing primitives, strip buffers, palette and dirty-region/redraw mechanism.
3. No heap allocation after UI initialization.
4. No animation work on audio callbacks or interrupt context.
5. Animation can be cancelled immediately on navigation, overlay dismissal, sleep or shutdown.
6. Bound work per UI frame; skip late visual frames rather than catch up in a burst.
7. Make flicker/tearing diagnosis measurable.
8. Keep static screens visually identical when animation is disabled.

## Non-goals

- GIF/PNG/JPEG decoding on the device.
- Video playback or full-screen sprite sheets.
- A second framebuffer or general compositor.
- Animating every pixel on every frame.
- Changing audio DSP, sample storage, flash layout, MIDI or hardware controls.
- Promising a frame rate before physical-device measurement.

## Architecture

    UI page / tutorial / overlay
             |
             v
    Animation requests (fixed-capacity, page-owned)
             |
             v
    Scheduler: elapsed-time clock, easing, cancellation, frame budget
             |
             v
    Existing UI drawing functions + palette + redraw flags
             |
             v
    Existing strip renderer / LCD transfer owner

The scheduler must not own pixels. It owns only compact animation parameters and asks the existing page to redraw the affected region. The existing display transfer path remains the sole owner of LCD writes and DMA buffers.

### Lifecycle

- Start when a page enters or a user action starts a visual response.
- Tick from the UI frame using monotonic now_ms; compute state from elapsed time.
- Draw only the changed region using existing primitives.
- Finish by marking inactive; do not retain callbacks or pointers into page-local storage.
- Cancel on page exit, overlay takeover, reset or explicit user cancellation.
- On overrun, render the current state once; never replay missed frames.

Use elapsed milliseconds, not a frame counter. Durations are visual hints, not audio-clock timing. Musical phase and playhead position must come from the audio engine's existing status/clock, not from the animation scheduler.

### Concurrency

- Scheduler runs only in the existing UI/main-loop context.
- No allocation, locks, logging bursts or blocking calls in the audio path.
- UI reads a stable snapshot of engine status using the repository's existing mechanism.
- LCD transfer buffers must not be modified while DMA owns them.
- Do not introduce a second display writer.

## Animation primitives

| Primitive | Initial use | Rendering rule |
|---|---|---|
| Playhead | Break waveform and slice blocks | Draw old/new playhead region; phase comes from engine status |
| Pulse | Active pad/key, selected FX slot | Small bounded region; no whole-screen flash |
| Meter decay | Output and effect meters | Existing meter data; redraw only changed bars |
| Progress | Tutorial and install/update feedback | Integer fill width; static labels; redraw only changed bar |
| Transition | Page changes | Optional, short, interruptible; may ship later |
| Sprite | Tiny status/icon marks | Static 1-bit or palette-indexed assets only if they replace existing drawing code |

Avoid glow/blur/particle effects in the first implementation. They create extra pixel work and are not necessary for the Choppah visual identity.

## Drawing and flicker policy

1. Preserve the existing strip/region rendering strategy.
2. Do not clear the whole LCD for local state changes.
3. Restore the old playhead background correctly before drawing the new playhead.
4. Keep each LCD transfer serialized through the current display owner.
5. Track dirty rectangles/regions; merge adjacent regions only when cheaper than separate transfers.
6. Never write into a strip buffer while it is in flight.
7. Add diagnostics for draw duration, transfer duration, skipped frames and dirty area.
8. If display bandwidth is saturated, lower animation update frequency before touching audio scheduling.

A partial redraw is not automatically tear-free. Confirm the LCD driver's transfer and buffer lifecycle, then validate on a physical FM-1.

## Memory and flash budget policy

The current repository is already close to its limits. Do not set an absolute animation budget from an old snapshot.

Before implementation, record a fresh baseline from the exact PR head:
- firmware image bytes and remaining bytes in the app slot;
- .data + .bss and remaining static RAM;
- pool use and remaining pool;
- .ram_text use;
- existing strip/DMA buffer sizes and ownership;
- code-size delta per object/module.

**Acceptance rule:** animation code may consume only explicitly approved headroom after the fresh baseline and must preserve the project's existing safety reserve. Any increase in static RAM or pool must be justified by linker/map evidence. Zero additional full-screen buffers; zero runtime heap allocation. If no safe headroom exists, optimize existing drawing code instead of adding a subsystem.

## Proposed API (illustrative; adapt to current code conventions)

    typedef enum {
        CAE_NONE, CAE_PLAYHEAD, CAE_PULSE, CAE_METER_DECAY, CAE_PROGRESS
    } cae_kind_t;

    typedef struct {
        uint32_t started_ms;
        uint16_t duration_ms;
        int16_t from, to;
        uint8_t kind, easing, active;
    } cae_anim_t;

    /* UI initialization and existing UI frame loop only. */
    void cae_init(void);
    void cae_tick(uint32_t now_ms);
    void cae_cancel_page(uint8_t page);

This is not a request to add these exact symbols before inspecting the current page lifecycle and redraw flags. Prefer the smallest API that fits the existing unity-build and UI conventions.

## Rollout

### Phase 0 — Baseline and display audit (required first)
- [ ] Trace lcd_fill, cv_begin, cv_blit, strip buffers and DMA ownership.
- [ ] Trace app_frame redraw flags and page lifecycle.
- [ ] Identify every existing animated redraw and its frequency.
- [ ] Build release firmware and capture linker/map budget.
- [ ] Measure UI frame and LCD transfer time on a physical FM-1.
- [ ] Reproduce flicker/tearing with a repeatable scenario.
- [ ] Record audio underrun/dropout baseline during worst-case UI activity.

### Phase 1 — Minimal scheduler
- [ ] Add fixed-capacity, page-owned animation state only if Phase 0 proves headroom.
- [ ] Use monotonic time and bounded work; no catch-up loops.
- [ ] Add immediate cancellation and inactive-page suspension.
- [ ] Add host tests for duration, wrap-safe time arithmetic, completion and cancellation.

### Phase 2 — Integrate existing visuals
- [ ] Drive playhead visuals from engine status and redraw only the changed area.
- [ ] Standardize pulse and meter decay without whole-screen refreshes.
- [ ] Use the tutorial's existing counter/progress layout; do not animate the full overlay.
- [ ] Keep splash and tap-tempo behaviours compatible.

### Phase 3 — Flicker and device validation
- [ ] Verify serialized LCD transfers and DMA buffer ownership.
- [ ] Measure draw/transfer times and dropped visual frames.
- [ ] Run long playback while navigating and triggering pads/FX.
- [ ] Confirm no audio dropouts, UI corruption, stuck animation or exit regression.
- [ ] Update docs/STATUS.md and docs/HARDWARE_CHECK.md with evidence.

## Test matrix

| Test | Host | Physical FM-1 |
|---|---:|---:|
| Scheduler timing and cancellation | Required | — |
| Page exit cancels all page animations | Required | Required |
| Dirty-region bounds and clipping | Required | Required |
| No display writes from audio callback | Source/test audit | — |
| DMA buffer ownership / no concurrent LCD writer | Source audit | Required |
| Long playback with waveform + meters + FX | Where simulator supports | Required |
| No audible glitches or dropouts | Limited | Required |
| Flash, .data + .bss, pool, .ram_text budget | Build/map | Confirm installed build |
| Flicker/tearing and perceived smoothness | Not authoritative | Required |

## Screenshot and animation concepts

Assets in docs/design/animation/ are **design mockups**, not captures from the device and not proof of implementation. They show the intended restraint: stable waveform, a single playhead, Choppah palette and compact FX meters. The GIF is a visual timing concept only.

## Decision log

- D1: no second framebuffer.
- D2: no image decoder or embedded video.
- D3: scheduler is UI-only; audio engine remains authoritative for musical timing.
- D4: reuse existing renderer and transfer path.
- D5: memory budget is measured from the current build; no guessed allowance.
- D6: first deliverable is measurement and optimization of existing redraws, not an ornamental graphics framework.
