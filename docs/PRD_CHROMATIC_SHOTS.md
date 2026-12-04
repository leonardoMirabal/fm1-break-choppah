# CHOPPAH — Chromatic one-shot instruments

**Feature PRD · 4 Dec 2026 · Coordinated with choppah-hub**

## Purpose

Let a pack's one-shot sample become a small playable, pitched instrument. This remains sample playback: no oscillator, synth voice, or new sample asset type. The feature is opt-in per shot and must not change the behaviour of existing packs.

## User experience

- In the firmware PACK tab / packer controls, each shot has a CHROMATIC on/off setting, exposed as a black-key action where the current PACK interaction model permits it.
- OFF preserves the current black-key shot trigger and the white-key slice keyboard.
- ON makes the white keys a chromatic keyboard for that selected/mapped shot. The sample's configured root note is the reference pitch; adjacent white keys advance by semitones. The key-to-note mapping must be deterministic and shown on-screen.
- The black key remains the shot's selection/configuration gesture. Holding it opens the shot's knob view; the keys are not fired while the configuration gesture is held.
- The keyboard override is contextual and temporary: leaving the shot, disabling CHROMATIC, changing pack, or losing the selected shot restores normal slice behaviour immediately.
- Do not steal or silently remap the white keys on packs/shots that have not opted in.

## Sound and controls

- Reuse the existing streamed ADPCM shot voice and resampler. Pitch is a semitone ratio applied to the voice's playback increment; do not decode the entire shot into RAM.
- Add a small per-voice envelope with attack, decay, sustain and release. Defaults should be fast/short and musical; release must be click-free (minimum 5 ms ramp). Note-off releases the voice; a new note-on retriggers from the sample start.
- Knobs while the chromatic shot's black key is held:
  - K1 Attack
  - K2 Decay
  - K3 Sustain
  - K4 Release
- Root note and keyboard octave/range are pack-level shot settings with safe defaults. Keep existing one-shot pitch as the base transpose.
- Existing ONE / GATE / LOOP modes, CUT/OVER, choke, quantise and voice limits remain unchanged outside chromatic mode. Chromatic notes use gate semantics so note-off releases the envelope.

## Pack format and compatibility

- Extend the existing SHOT record using currently reserved bytes only; keep the record at 32 bytes and do not change the CHPK or bank version for this additive extension.
- Define explicit flag bits for CHROMATIC and any future envelope behaviour. Define bounded integer fields for root note and ADSR values; document units and clamp invalid values on read.
- A zeroed/absent extension means legacy one-shot behaviour. Older firmware ignores reserved bytes and continues playing the shot as before.
- Hub and firmware must share constants, ranges, defaults, and byte offsets. The hub's pack writer, reader, validator and firmware parser must round-trip values byte-for-byte.

## Acceptance

1. A legacy pack with no extension plays exactly as before; no white-key remapping occurs.
2. CHROMATIC off: black-key one-shot trigger and white-key slice behaviour are unchanged.
3. CHROMATIC on: white keys play the same shot at distinct semitone pitches; no adjacent-key note collision.
4. Key release applies the release envelope; repeated notes retrigger cleanly; no click at note-off.
5. ADSR knob edits are audible, persist through save/reboot and survive pack export/import.
6. Changing pack, shot selection, or mode restores the normal key map without stuck notes.
7. CUT/OVER, choke, quantise, voice stealing and split playback remain correct.
8. Host tests cover pitch ratios, envelope stages, note-on/off, malformed/reserved values, old-pack compatibility and split-mode cleanup. Hardware validation checks CPU headroom and audio artefacts.

## Scope boundary

This PRD is the firmware contract. The companion hub PR must add the pack editor and serialization parity. Do not ship one side with a format the other side cannot read.
