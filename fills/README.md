# Fills

The fills built into CHOPPAH: the small starter library the FM-1 ships with (docs/PRD_FILLS.md FILL-002). They are
recorded audio — a drum fill or a turnaround — not a pattern and not something the firmware makes up.

[`fills.txt`](fills.txt) lists every WAV here with its id, its tempo, its length in beats and its name, and marks
with `*` the ones in the firmware. `./build.sh` turns the marked lines into the bank's FILL chunk (`tools/prep_breaks.py
--fills fills/fills.txt`), the same way `breaks/breaks.txt` makes the breaks: mono, 22.05 kHz, IMA ADPCM, levelled to
−16 dBFS RMS like a break so a fill sits with the breaks around it.

A fill is a *bounded* sample: the audio is trimmed to its musical length (the fill's beats at its own tempo) and the
firmware fits it to the transport's tempo when it plays (repitching, PRD_FILLS FILL-008), so a fill reaches its end
exactly on the boundary it was queued for.

## The two fills

SNARE TURN is built into the firmware; BREAK TURN came out on 2 Dec 2026 to make room for ROUTE (docs/PRD.md 8.5) and
is here for a pack to carry (`fills.txt` marks it `-`).

Both are **Creative Commons 0 1.0** (CC0) — public domain dedication, no attribution required (the authors are
credited here anyway). They come from Freesound, whose lossless originals need an account, so the audio here is the
public preview render (MP3) of the sound: the firmware stores IMA ADPCM (4 bits a sample) in any case, so the
difference is inaudible in the result.

### SNARE TURN — `snare_turn.wav`

| | |
| --- | --- |
| Sound | *Techno Snare Roll* by ani_music (Freesound [165330](https://freesound.org/s/165330/)) |
| Licence | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) — public domain dedication |
| Source | `https://cdn.freesound.org/previews/165/165330_3008343-hq.mp3` |
| Cut | 0.000 s – 1.920 s (the roll: fifteen snare hits that accelerate from a sixteenth to a thirty-second) |
| Musical length | one bar (4 beats) at 125 BPM — the roll's own tempo |

### BREAK TURN — `break_turn.wav`

| | |
| --- | --- |
| Sound | *Drumloop Dance (amen break + fill) - 2 bar - 140 BPM (no swing)* by Bronxio (Freesound [240087](https://freesound.org/s/240087/)) |
| Licence | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) — public domain dedication |
| Source | `https://cdn.freesound.org/previews/240/240087_997039-hq.mp3` |
| Cut | 1.714 s – 3.430 s (the second bar: the amen groove that turns into the accelerating run at its end) |
| Musical length | one bar (4 beats) at 140 BPM — the loop's own tempo |

## Notes for anyone replacing them

- A fill must be a **recorded** turnaround: a drum fill or a rhythmic turn. The PRD rules out synthesis, generated
  patterns and event-based fills (PRD_FILLS §1, §3).
- Keep the licence clean. A CC0 or CC BY recording is fine for the firmware; check the licence on the sound's own
  page, not on an index that lists it — one index lists a CC BY 3.0 sound as CC0.
- Cut the audio to the fill's musical length, and write that length down as the beats and the tempo in
  [`fills.txt`](fills.txt): the firmware fits the audio to the transport's tempo, so a file much longer than its
  declared length is stretched (and sounds slow).
- The bank holds at most 16 fills (`FILL_MAX` in `app/dsp/brk_bank.h`), and every fill's audio counts against the
  flash: the firmware's breaks and its fills share the app slot.
