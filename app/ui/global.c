/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the GLOBAL page: MIDI clock, Bluetooth MIDI, pitch, snap, RESET ALL, the channel; and HOME's second part,
 * the split. (Part of app.c's unity: included there in order.) */

static void reset_all(void);             /* (below, with the break's change) */
#define GPARTS 6u                        /* MIDI, PITCH, CHANNEL, LAYER, GROOVE, ARRANGEMENT */
static const char *const MO_NAME[3] = {"NOTES", "CC", "PC"};
/* the GLOBAL page's knobs: clock in, clock out, Bluetooth, where MIDI goes */
static const char *const MIDI_TO_NAME[3] = {"USB+BT", "USB", "BT"};
static void global_value(int i, char *t)
{
    t[0] = 0;
    if (ui.gpage == 5u) { text_cat(t, "STATUS"); return; }
    if (ui.gpage == 4u) {                /* GROOVE: global swing */
        if (i == 0) { int_text(set.swing, t); text_cat(t, "%"); }
        return;
    }
    if (ui.gpage == 3u) {                /* LAYER (docs/PRD_LAYER.md LY-053): the voices the layer may use, the hold */
        if (i == 0)
            int_text(set.ly_lv ? set.ly_lv : 1, t);
        else if (i == 1)
            int_text(set.ly_sv ? set.ly_sv : 3, t);
        else if (i == 2) {
            int_text((set.ly_hold ? set.ly_hold : 25) * 10, t);
            text_cat(t, " MS");
        }
        return;
    }
    if (ui.gpage == 2u) {                /* CHANNEL: in (and out), and what goes out */
        if (i == 0) {
            if (set.midi_ch)
                int_text(set.midi_ch, t);
            else
                text_cat(t, "OMNI");
        } else
            text_cat(t, set.midi_out >> (i - 1) & 1u ? "ON" : "OFF");
        return;
    }
    if (ui.gpage) {                      /* the pitch: speed or keep length, the grains */
        if (i == 0)
            text_cat(t, pitch_keeps() ? "KEEP LEN" : "SPEED");
        else if (i == 1) {
            int_text(set.grain_ms ? set.grain_ms : 30, t);
            text_cat(t, " MS");
        } else if (i == 2)
            text_cat(t, SNAP_SHORT[snap_index()]);
        else
            text_cat(t, ui.reset_t && plat_ms() - ui.reset_t < 3000u ? "AGAIN!" : "TURN 2X");
        return;
    }
    text_cat(t, i == 0 ? (set.clk_in ? "FOLLOW" : "OFF") : i == 1 ? (set.clk_out ? "ON" : "OFF")
                : i == 2 ? (set.ble_off ? "OFF" : "ON") : MIDI_TO_NAME[set.midi_to % 3u]);
}

static void global_turn(int i, int32_t d)
{
    static const char *const NAME[4] = {"CLOCK IN", "CLOCK OUT", "BLUETOOTH", "MIDI TO"};
    char t[16];
    if (ui.gpage == 5u) { app_say("MIDI ARR", "STATUS ONLY"); return; }
    if (ui.gpage == 4u) {                /* GROOVE: global swing, 50–75 % */
        if (i == 0) {
            set.swing = (uint8_t)clamp((int32_t)set.swing + d, 50, 75);
            global_value(i, t);
            app_say("SWING", t);
            ui.redraw |= RG_BLOCKS;
            changed();
        }
        return;
    }
    if (ui.gpage == 3u) {                /* LAYER: K1 loop voices 1..2, K2 shot voices 1..4, K3 a loop key's hold */
        if (i == 0)
            set.ly_lv = (uint8_t)clamp((int32_t)(set.ly_lv ? set.ly_lv : 1u) + (d > 0 ? 1 : -1), 1, BRK_LY_LV);
        else if (i == 1)
            set.ly_sv = (uint8_t)clamp((int32_t)(set.ly_sv ? set.ly_sv : 3u) + (d > 0 ? 1 : -1), 1, BRK_LY_SV);
        else if (i == 2)
            set.ly_hold = (uint8_t)clamp((int32_t)(set.ly_hold ? set.ly_hold : 25u) + d * 5, 10, 60);
        else
            return;
        brk_ly_voices(set.ly_lv, set.ly_sv);
        global_value(i, t);
        app_say(i == 0 ? "LOOP VOICES" : i == 1 ? "SHOT VOICES" : "HOLD", t);
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (ui.gpage == 2u) {                /* K1 the channel (OMNI, 1..16), K2..K4 notes, CC, program changes out */
        if (i == 0)
            set.midi_ch = (uint8_t)clamp((int32_t)set.midi_ch + d, 0, 16);
        else if (d > 0)
            set.midi_out |= (uint8_t)(1u << (i - 1));
        else
            set.midi_out &= (uint8_t)~(1u << (i - 1));
        global_value(i, t);
        app_say(i ? MO_NAME[i - 1] : "CHANNEL", t);
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (ui.gpage) {
        if (i == 0)
            set.pitch_keep = d > 0 ? 1u : 2u;   /* right KEEP LENGTH, left SPEED */
        else if (i == 1)
            set.grain_ms = (uint8_t)clamp((int32_t)(set.grain_ms ? set.grain_ms : 30u) + d * 5, 10, 80);
        else if (i == 2)
            set.snap = (uint8_t)(clamp((int32_t)snap_index() + (d > 0 ? 1 : -1), 0, SNAPS - 1) + 1);
        else {                           /* RESET ALL: a turn asks, a second within 3 s clears */
            if (ui.reset_t && plat_ms() - ui.reset_t < 3000u) {
                ui.reset_t = 0u;
                reset_all();
            } else {
                ui.reset_t = plat_ms() | 1u;
                app_warn("RESET ALL?", "TURN K4 AGAIN");
            }
            foot_dirty = 1u;
            return;
        }
        global_value(i, t);
        app_say(i == 0 ? "PITCH" : i == 1 ? "GRAIN" : "SNAP", i == 0 && pitch_keeps() ? "KEEP LENGTH"
                : i == 2 ? SNAP_NAME[snap_index()] : t);
        changed();
        return;
    }
    if (i == 0) {
        set.clk_in = d > 0;
        if (!set.clk_in) {               /* the tempo is the knob's again */
            ext.i = ext.n = 0u;
            ext.run = 0u;
            ext.bpm = 0.0f;
        }
    } else if (i == 1)
        set.clk_out = d > 0;
    else if (i == 2) {
        uint8_t off = d < 0;
        if (off != set.ble_off) {
            set.ble_off = off;
            plat_ble_enable(!off);       /* off ends the link and stops advertising */
        }
    } else
        set.midi_to = (uint8_t)clamp((int32_t)set.midi_to + (d > 0 ? 1 : -1), 0, 2);
    global_value(i, t);
    app_say(NAME[i], t);
    changed();
}

/* Arrangement times use the same millisecond clock as the flash-backed scheduler. */
static void midi_time_text(uint32_t ms, char *t)
{
    uint32_t sec = ms / 1000u;
    int_text((int32_t)(sec / 60u), t);
    text_cat(t, ":");
    if (sec % 60u < 10u) text_cat(t, "0");
    int_text((int32_t)(sec % 60u), t + text_len(t));
}

/* the GLOBAL page's panel: Bluetooth, the clock coming in, the clock going out, MIDI through each port */
static void draw_global(const brk_status_t *st)
{
    static const char *const PORT_NAME[NPORTS] = {"USB", "BT", "TRS"};
    char t[32], v[16];
    uint32_t p;
    int bs = plat_ble_state();
    if (ui.gpage == 5u) {                /* ARRANGEMENT: status, route, progress and honest timing diagnostics */
        static const char *const STATE[8] = {"NO MIDI", "READY", "PLAYING", "LOOP", "DONE", "NOTES OFF", "INVALID MIDI", "STOP TO REARM"};
        char state[16], route[16], bt[16], elapsed[16], total[16], stats[40], tempo[40], line[48];
        uint32_t now = plat_ms(), duration = pk_midi ? rd32le(pk_midi + 8u) : 0u;
        uint32_t passed = midi_run ? now - midi_start : midi_done ? duration : 0u;
        uint32_t status = (uint32_t)midi_arr_status(), progress = 0u, bpm = 0u;
        const char *route_name = set.midi_to == 1u ? "USB" : set.midi_to == 2u ? "BT" : "USB+BT";
        const char *bt_name = set.ble_off ? "BT OFF" : bs == BLE_STARTING ? "BT STARTING" : bs == BLE_FAILED ? "BT FAILED" : plat_ble_connected() ? "BT READY" : plat_ble_linked() ? "BT LINKING" : "PAIR BT";
        if (passed > duration) passed = duration;
        if (duration) {
            uint32_t scaled = passed, den = duration;
            while (scaled > 0xFFFFFFFFu / 228u) { scaled >>= 1; den >>= 1; }
            if (den) progress = scaled * 228u / den;
            if (progress > 228u) progress = 228u;
        }
        state[0] = route[0] = bt[0] = elapsed[0] = total[0] = 0;
        text_cat(state, STATE[status < 8u ? status : 6u]);
        text_cat(route, route_name);
        text_cat(bt, bt_name);
        midi_time_text(passed, elapsed);
        midi_time_text(duration, total);
        stats[0] = tempo[0] = line[0] = 0;
        if (pk_midi) {
            int_text((int32_t)pk_midi_tracks, stats);
            text_cat(stats, " TRACKS  ");
            int_text((int32_t)rd32le(pk_midi + 4u), stats + text_len(stats));
            text_cat(stats, " EVENTS");
            bpm = rd32le(pk_midi + 12u) ? 60000000u / rd32le(pk_midi + 12u) : 0u;
            text_cat(tempo, "EVENTS FOLLOW FILE · START ");
            int_text((int32_t)bpm, tempo + text_len(tempo));
            text_cat(tempo, " BPM");
        } else if (status == 6u) {
            text_cat(stats, "MIDI CHUNK REJECTED");
            text_cat(tempo, "REIMPORT A VALID SMF IN THE HUB");
        } else {
            text_cat(stats, "NO ARRANGEMENT IN THIS PACK");
            text_cat(tempo, "ADD A MIDI FILE IN THE HUB");
        }
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_T, "MIDI ARRANGEMENT", C_GRAY);
        cv_text(234 - text_w(&FONT_T, state), 2, &FONT_T, state, status == 0u || status == 6u ? C_DIM : C_HI);
        cv_text(6, 18, &FONT_T, "OUTPUT", C_GRAY);
        cv_text(74, 18, &FONT_T, route, C_WHITE);
        if (set.midi_to != 1u)
            cv_text(146, 18, &FONT_XS, bt, set.ble_off || !plat_ble_connected() ? C_DIM : C_HI);
        cv_text(6, 32, &FONT_XS, "TIME", C_GRAY);
        text_cat(line, elapsed);
        text_cat(line, " / ");
        text_cat(line, total);
        cv_text(74, 32, &FONT_T, line, C_WHITE);
        cv_rect(6, 44, 228, 4, C_BLOCK);
        if (progress) cv_rect(6, 44, (int32_t)progress, 4, C_HI);
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_T, stats, pk_midi ? C_WHITE : C_DIM);
        cv_text(6, 16, &FONT_XS, tempo, C_HI);
        if (status == 5u)
            cv_text(6, 29, &FONT_XS, "STOP / PACK SWAP: ALL NOTES OFF SENT", C_HI);
        else if (status == 4u)
            cv_text(6, 29, &FONT_XS, "MIDI ENDED; AUDIO TRANSPORT KEEPS RUNNING", C_WHITE);
        else if (status == 0u || status == 6u)
            cv_text(6, 29, &FONT_XS, "LOAD / REIMPORT A PACK WITH VALID MIDI", C_DIM);
        else if (status == 7u)
            cv_text(6, 29, &FONT_XS, "STOP PLAY, THEN PLAY AGAIN TO REARM MIDI", C_HI);
        else
            cv_text(6, 29, &FONT_XS, "PLAY / STOP SHARED WITH AUDIO TRANSPORT", C_WHITE);
        cv_text(6, 42, &FONT_XS, "CLOCK = MASTER TEMPO · MASKS DO NOT APPLY", C_DIM);
        cv_blit(0, 140);
        (void)st; (void)v; (void)p; (void)bs;
        return;
    }
    if (ui.gpage == 4u) {                /* GROOVE: swing is a clock-wide performance setting */
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_T, "SWING", C_GRAY);
        global_value(0, t);
        cv_text(96, 2, &FONT_T, t, C_HI);
        cv_text(6, 22, &FONT_XS, "50% STRAIGHT", C_DIM);
        cv_text(150, 22, &FONT_XS, "75% SWUNG", C_DIM);
        cv_rect(6, 38, 228, 5, C_BLOCK);
        cv_rect(6, 38, (int32_t)(228u * (set.swing - 50u) / 25u), 5, C_HI);
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_XS, "GLOBAL TIMING FEEL", C_WHITE);
        cv_text(6, 18, &FONT_XS, "K1: 50–75%. 50% IS STRAIGHT TIME.", C_DIM);
        cv_blit(0, 140);
        (void)st; (void)v; (void)p; (void)bs;
        return;
    }
    if (ui.gpage == 3u) {                /* LAYER: the voices, and what they cost */
        static const char *const L[3] = {"LOOP VOICES", "SHOT VOICES", "HOLD"};
        uint32_t k;
        cv_begin(240, 52, C_BLACK);
        for (k = 0; k < 3u; k++) {
            cv_text(6, (int32_t)k * 16 + 2, &FONT_T, L[k], C_GRAY);
            global_value((int)k, t);
            cv_text(120, (int32_t)k * 16 + 2, &FONT_T, t, C_HI);
        }
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_XS, "MORE VOICES COST MORE OF THE CPU:", C_DIM);
        cv_text(6, 16, &FONT_XS, "OVERLOAD IN THE HEADER: FEWER", C_DIM);
        cv_text(6, 30, &FONT_XS, "A LOOP KEY HELD THIS LONG PLAYS WHILE HELD", C_DIM);
        cv_blit(0, 140);
        (void)st;
        (void)v;
        (void)p;
        (void)bs;
        return;
    }
    if (ui.gpage == 2u) {                /* CHANNEL: the channel, what goes out, the map */
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_T, "CHANNEL", C_GRAY);
        global_value(0, t);
        cv_text(96, 2, &FONT_T, t, C_HI);
        cv_text(96, 14, &FONT_XS, set.midi_ch ? "IN AND OUT ON IT" : "IN: ANY. OUT: 1", C_DIM);
        cv_text(6, 30, &FONT_T, "OUT", C_GRAY);
        for (p = 0; p < 3u; p++) {
            int32_t x = 96 + (int32_t)p * 48;
            int on = set.midi_out >> p & 1u;
            cv_rect(x, 28, 44, 18, on ? C_HI : C_BLOCK);
            cv_text(x + 4, 30, &FONT_T, MO_NAME[p], on ? C_BLACK : C_DIM);
        }
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);      /* the map, in short */
        cv_text(6, 2, &FONT_XS, "NOTES 48-63 SLICES  64-74 PADS", C_WHITE);
        cv_text(6, 14, &FONT_XS, "24-35 BREAKS  36 K 38 S 42 H 39 P SLICES", C_WHITE);
        cv_text(6, 26, &FONT_XS, "CC 20-23 K1-K4  24-39 FX SLOTS 1-4", C_WHITE);
        cv_text(6, 38, &FONT_XS, "PC 0-15 PATTERN  16-31 BREAK", C_WHITE);
        cv_blit(0, 140);
        return;
    }
    if (ui.gpage) {                      /* the pitch: what the mode does, the pitch now */
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_T, "PITCH", C_GRAY);
        cv_text(96, 2, &FONT_T, pitch_keeps() ? "KEEP LENGTH" : "SPEED", C_HI);
        cv_text(96, 16, &FONT_XS, pitch_keeps() ? "SLICES KEEP LENGTH" : "PITCH CHANGES LENGTH", C_DIM);
        cv_text(6, 30, &FONT_T, "NOW", C_GRAY);
        t[0] = set.pitch > 0 ? '+' : 0;
        t[1] = 0;
        int_text(set.pitch, t + (set.pitch > 0));
        text_cat(t, " ST  (OCT- / OCT+)");
        cv_text(96, 30, &FONT_T, t, C_WHITE);
        cv_blit(0, 88);
        cv_begin(240, 52, C_BLACK);
        cv_text(6, 2, &FONT_T, "GRAIN", C_GRAY);
        int_text(set.grain_ms ? set.grain_ms : 30, t);
        text_cat(t, " MS");
        cv_text(96, 2, &FONT_T, t, pitch_keeps() ? C_WHITE : C_DIM);
        cv_text(96, 14, &FONT_XS, "LOWER: TIGHTER HITS", C_DIM);
        cv_text(6, 30, &FONT_T, "SNAP", C_GRAY);   /* where a key lands, and what that is in this break */
        t[0] = 0;
        text_cat(t, SNAP_NAME[snap_index()]);
        if (snap_index()) {
            const brk_break_t *b = brk_get_break();
            text_cat(t, " = ");
            sixteenths_text(SNAP_SL[snap_index()] * key_sps(b), v);
            text_cat(t, v);
        }
        cv_text(96, 30, &FONT_T, t, C_HI);
        cv_blit(0, 140);
        return;
    }
    cv_begin(240, 52, C_BLACK);          /* Bluetooth, and the clock in */
    cv_text(6, 2, &FONT_T, "BLUETOOTH", C_GRAY);
    t[0] = 0;
    text_cat(t, set.ble_off ? "OFF" : bs == BLE_STARTING ? "STARTING" : bs == BLE_FAILED ? "FAILED"
                : plat_ble_connected() ? "CONNECTED" : plat_ble_linked() ? "LINKING" : bs == BLE_READY
                ? "READY TO PAIR" : "OFF");
    cv_text(96, 2, &FONT_T, t, plat_ble_connected() ? C_HI : set.ble_off ? C_DIM : C_WHITE);
    if (!set.ble_off && !plat_ble_connected())
        cv_text(96, 14, &FONT_XS, "NAME: CHOPPAH ....", C_DIM);
    cv_text(6, 30, &FONT_T, "CLOCK IN", C_GRAY);
    t[0] = 0;
    if (!set.clk_in)
        text_cat(t, "OFF");
    else if (!ext_active())
        text_cat(t, "WAITING FOR CLOCK");
    else {
        tenths_text((int32_t)(ext.bpm * 10.0f + 0.5f), v);
        text_cat(t, v);
        text_cat(t, " BPM ");
        text_cat(t, PORT_NAME[ext.port % NPORTS]);
        text_cat(t, ext.run ? "  RUNNING" : "  STOPPED");
    }
    cv_text(96, 30, &FONT_T, t, ext_active() ? C_HI : set.clk_in ? C_WHITE : C_DIM);
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);          /* the clock out, and MIDI through each port (lit: in the last 0.3 s) */
    cv_text(6, 2, &FONT_T, "CLOCK OUT", C_GRAY);
    t[0] = 0;
    if (!set.clk_out)
        text_cat(t, "OFF");
    else {
        text_cat(t, "TO ");
        text_cat(t, MIDI_TO_NAME[set.midi_to % 3u]);
        text_cat(t, st->playing ? "  SENDING" : "  (WHILE PLAYING)");
    }
    cv_text(96, 2, &FONT_T, t, set.clk_out && st->playing ? C_HI : set.clk_out ? C_WHITE : C_DIM);
    cv_text(6, 30, &FONT_T, "MIDI", C_GRAY);
    for (p = 0; p < NPORTS; p++) {
        int32_t x = 96 + (int32_t)p * 48;
        int in = plat_midi_ago((int)p, 0) < 300u, out = p != PORT_TRS && plat_midi_ago((int)p, 1) < 300u;
        cv_rect(x, 28, 44, 18, C_BLOCK);
        cv_text(x + 4, 30, &FONT_T, PORT_NAME[p], in || out ? C_WHITE : C_DIM);
        cv_rect(x + 34, 31, 4, 4, in ? C_HI : C_LINE);       /* in */
        cv_rect(x + 34, 38, 4, 4, out ? C_HI : C_LINE);      /* out */
    }
    cv_blit(0, 140);
}

/* HOME's second part (1.9; the third before), the SPLIT (PRD S-030, S-035..S-040): K1 the MODE (OFF, BAR as 1.5,
 * BEAT, ROLES, PHRASE, ROULETTE), K2 break B, K3 A's bar, K4 B's bar; SEL + K1 the mode's option, SEL + K2 B's
 * TEMPO, SEL + K3 its PITCH, SEL + K4 its LEVEL. The panel shows both breaks, B's settings and how the mode plays */
static const char *const SPM_NAME[SPM_N] = {"BAR", "BEAT", "ROLES", "PHRASE", "ROULETTE"};
static const char *const SPT_NAME[SPT_N] = {"FIT", "KEEP PITCH", "MIDDLE", "B LEADS"};
static const char *split_opt_name(uint32_t m, uint32_t o)
{
    static const char *const BEAT[3] = {"1/4", "1/2", "1/8"};
    static const char *const ROLE[4] = {"SNARES", "KICKS", "HATS", "KICKS + SNARES"};
    static const char *const PHR[4] = {"A A A B", "A A B B", "A B A A", "7 + 1"};
    static const char *const EVERY[3] = {"8 BARS", "4 BARS", "16 BARS"};
    return m == SPM_BEAT ? BEAT[o % 3u] : m == SPM_ROLES ? ROLE[o % 4u] : m == SPM_PHRASE ? PHR[o % 4u]
         : m == SPM_ROULETTE ? EVERY[o % 3u] : "";
}
static void split_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, set.split ? SPM_NAME[split_mode_now()] : "OFF");
    else if (i == 1)
        text_cat(t, break_name(split_b_of(set.brk)));
    else
        text_cat(t, set.split_bars >> (i - 2) & 1u ? "BAR 2" : "BAR 1");
}
/* SEL + K1..K4's values: the mode's option, B's tempo, pitch and level */
static void split_sel_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, set.split && split_mode_now() != SPM_BAR ? split_opt_name(split_mode_now(), split_opt_now())
                    : "NONE");
    else if (i == 1)
        text_cat(t, SPT_NAME[set.split_tempo < SPT_N ? set.split_tempo : 0u]);
    else {
        int32_t v = i == 2 ? set.split_pitch : set.split_gain;
        if (i == 3 && v == SPG_AUTO) {
            text_cat(t, "AUTO");
            return;
        }
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0));
        text_cat(t, i == 2 ? " ST" : " DB");
    }
}

static void split_turn(int i, int32_t d)
{
    char t[24];
    static const char *const SN[4] = {"SPLIT", "BREAK B", "BAR OF A", "BAR OF B"};
    static const char *const SS[4] = {"OPTION", "B TEMPO", "B PITCH", "B LEVEL"};
    uint32_t was = set.split | (uint32_t)set.split_b << 8 | (uint32_t)set.split_bars << 16 |
                   (uint32_t)set.split_mode << 24, was2 = set.split_opt | (uint32_t)set.split_tempo << 8 |
                   (uint32_t)(uint8_t)set.split_pitch << 16 | (uint32_t)(uint8_t)set.split_gain << 24;
    int32_t s = d > 0 ? 1 : -1;
    int sel = (ui.btn & 1u << B_SEL) != 0u;
    if (sel) {                           /* SEL + a knob: B's own settings, the mode's option */
        if (i == 0) {
            uint32_t n = SPM_OPTS[split_mode_now()];
            set.split_opt = (uint8_t)clamp((int32_t)split_opt_now() + s, 0, (int32_t)n - 1);
        } else if (i == 1)
            set.split_tempo = (uint8_t)clamp((int32_t)(set.split_tempo < SPT_N ? set.split_tempo : 0u) + s, 0,
                                             SPT_N - 1);
        else if (i == 2)
            set.split_pitch = (int8_t)clamp((int32_t)set.split_pitch + d, -12, 12);
        else                             /* AUTO below -12 dB */
            set.split_gain = (int8_t)(set.split_gain == SPG_AUTO ? (s > 0 ? -12 : SPG_AUTO)
                                      : set.split_gain <= -12 && s < 0 ? SPG_AUTO
                                      : clamp((int32_t)set.split_gain + d, -12, 6));
    } else if (i == 0) {                 /* OFF, then the modes */
        int32_t v = clamp((set.split ? 1 + (int32_t)split_mode_now() : 0) + s, 0, SPM_N);
        set.split = v > 0;
        if (v > 0 && (uint32_t)(v - 1) != set.split_mode) {
            set.split_mode = (uint8_t)(v - 1);
            set.split_opt = 0u;
        }
    } else if (i == 1)
        set.split_b = split_b_step(d);
    else if (d > 0)
        set.split_bars |= (uint8_t)(1u << (i - 2));
    else
        set.split_bars &= (uint8_t)~(1u << (i - 2));
    if (was != (set.split | (uint32_t)set.split_b << 8 | (uint32_t)set.split_bars << 16 |
                (uint32_t)set.split_mode << 24) ||
        was2 != (set.split_opt | (uint32_t)set.split_tempo << 8 | (uint32_t)(uint8_t)set.split_pitch << 16 |
                 (uint32_t)(uint8_t)set.split_gain << 24)) {
        if (!set.split)
            brk_half(-1);
        split_phrase_apply();            /* (PHRASE's bars at once) */
        if ((set.split || i == 0) && !(sel && i == 0 && split_mode_now() >= SPM_PHRASE))
            break_ask(set.brk);          /* the break again, at the next bar (break_poll); PHRASE's and ROULETTE's
                                          * options need none */
    }
    if (sel) {                           /* (said after the break's own words: the knob's are the news) */
        split_sel_value(i, t);
        app_say(SS[i], t);
    } else {
        split_value(i, t);
        app_say(SN[i], t);
    }
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* ROULETTE (S-039): while playing, a new break B every n bars (not A, not the one playing), asked in the n-th bar
 * so it comes in on the bar line after it */
static void split_roulette(void)
{
    static int8_t was = -1;
    static uint32_t bars;
    brk_status_t st;
    if (!set.split || split_mode_now() != SPM_ROULETTE || n_breaks < 3u) {
        bars = 0u;
        return;
    }
    brk_status(&st);
    if (!st.playing) {
        bars = 0u;
        was = -1;
        return;
    }
    if (st.bar16 == 0 && was != 0 && ++bars % SP_EVERY[split_opt_now()] == 0u && brk_next < 0) {
        uint32_t now = split_b_of(set.brk), b = now, k;
        for (k = 0; k < 8u && (b == now || b == set.brk); k++)
            b = fx_hash(plat_ms() + k * 7919u + bars) % n_breaks;
        if (b != now && b != set.brk) {
            set.split_b = (uint8_t)(b + 1u);
            break_ask(set.brk);
            app_say("ROULETTE", break_name(b));
        }
    }
    was = st.bar16;
}

static void draw_split(void)
{
    char t[40], v[16];
    const brk_break_t *b = brk_get_break();
    uint32_t k, m = split_mode_now();
    int on = set.split != 0u;
    cv_begin(240, 52, C_BLACK);
    for (k = 0; k < 2u; k++) {
        int32_t y = 1 + (int32_t)k * 13;
        t[0] = 0;
        text_cat(t, break_name(k ? split_b_of(set.brk) : set.brk));
        cv_text(6, y, &FONT_T, k ? "BREAK B" : "BREAK A", C_GRAY);
        cv_text(80, y, &FONT_T, t, on ? C_HI : C_DIM);
        cv_text(186, y + 1, &FONT_XS, set.split_bars >> k & 1u ? "ITS BAR 2" : "ITS BAR 1", C_DIM);
    }
    t[0] = 0;                            /* B's TEMPO, PITCH, LEVEL (SEL + K2..K4) */
    for (k = 1; k < 4u; k++) {
        split_sel_value((int)k, v);
        if (k > 1u)
            text_cat(t, "  ");
        text_cat(t, v);
    }
    cv_text(6, 26, &FONT_XS, "B PLAYS", C_GRAY);
    cv_text(80, 26, &FONT_XS, t, on ? C_WHITE : C_DIM);
    cv_text(6, 38, &FONT_XS, "SEL + K1-K4: OPTION, B TEMPO, PITCH, LEVEL", C_DIM);
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);
    cv_text(6, 1, &FONT_T, "MODE", C_GRAY);
    t[0] = 0;
    text_cat(t, on ? SPM_NAME[m] : "OFF");
    if (on && m != SPM_BAR) {
        text_cat(t, " ");
        text_cat(t, split_opt_name(m, split_opt_now()));
    }
    cv_text(80, 1, &FONT_T, t, on ? C_HI : C_DIM);
    cv_text(196, 2, &FONT_XS, !on ? "" : b && b->split ? "ON" : "WAITING", C_HI);
    {
        static const char *const H[SPM_N][2] = {
            {"BAR 1 A, BAR 2 B. A KEY: LOOP ITS BAR", "SEL + KEY: BOTH. ONE OF EACH: LAYERED"},
            {"THE BEATS TAKE TURNS: A B A B, B A B A", "A KEY: LOOP ITS BAR. SEL + KEY: BOTH"},
            {"BAR 1: A'S GROOVE WITH B'S HITS", "BAR 2: B'S GROOVE WITH A'S HITS"},
            {"THE BARS IN THE PHRASE'S ORDER", "A KEY LATCHES. SEL + KEY: THE PHRASE"},
            {"A NEW BREAK B FROM THE BANK, ON THE BAR", "A KEY: LOOP ITS BAR. SEL + KEY: BOTH"}};
        cv_text(6, 16, &FONT_XS, H[m][0], on ? C_WHITE : C_DIM);
        cv_text(6, 27, &FONT_XS, H[m][1], on ? C_WHITE : C_DIM);
    }
    cv_blit(0, 140);
}

/* HOME's fourth part, LOOP (1.7, PRD_PACKS PS-003): a pack break's own loop, as its pack set it and as you change it
 * here (saved with SAVE, per pack): K1 LENGTH, the window (2 bars .. 1/4 bar), K2 its first step, K3 pitch, K4 gain. SEL + a
 * knob: back to the pack's. The break follows at the next bar. Built-in breaks: as they are */
static const char *const LOOP_LEN[4] = {"2 BARS", "1 BAR", "1/2 BAR", "1/4 BAR"};
static uint32_t loop_len_i(uint32_t steps) { return steps >= 32u ? 0u : steps >= 16u ? 1u : steps >= 8u ? 2u : 3u; }
static void loop_value(int i, char *t)
{
    const bank_sset_t *ss = sset_of(set.brk);
    t[0] = 0;
    if (!ss) {
        text_cat(t, i ? "" : "BUILT IN");
        return;
    }
    if (i == 0)
        text_cat(t, LOOP_LEN[loop_len_i(ss->loop_steps)]);
    else if (i == 1) {
        text_cat(t, "STEP ");
        int_text((int32_t)ss->loop_start + 1, t + 5);
    } else {
        int32_t v = i == 2 ? ss->pitch : ss->gain_db;
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0));
        if (i == 3)
            text_cat(t, " DB");
    }
}
static void loop_turn(int i, int32_t d)
{
    char t[16];
    static const char *const LN[4] = {"LENGTH", "FROM", "PITCH", "GAIN"};
    bank_sset_t *ss = set.brk < n_user && set.brk < BANK_SLOTS ? &mq.ss[set.brk] : 0;
    if (!ss) {
        app_say("LOOP", "PACK BREAKS ONLY");
        return;
    }
    if (ui.btn & 1u << B_SEL) {          /* SEL + a knob: the pack's own again */
        ss_from_pack(set.brk);
        app_say("LOOP", "AS THE PACK HAS IT");
    } else {
        if (i == 0)
            ss->loop_steps = (uint8_t)(32u >> clamp((int32_t)loop_len_i(ss->loop_steps) + (d > 0 ? 1 : -1), 0, 3));
        else if (i == 1)
            ss->loop_start = (uint8_t)clamp((int32_t)ss->loop_start + d, 0, 32 - (int32_t)ss->loop_steps);
        else if (i == 2)
            ss->pitch = (int8_t)clamp((int32_t)ss->pitch + d, -24, 24);
        else
            ss->gain_db = (int8_t)clamp((int32_t)ss->gain_db + d, -24, 12);
        if (ss->loop_start + ss->loop_steps > 32u)
            ss->loop_start = (uint8_t)(32u - ss->loop_steps);
        loop_value(i, t);
        app_say(LN[i], t);
    }
    break_ask(set.brk);                  /* the break again, at the next bar */
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void draw_loop(void)
{
    const bank_sset_t *ss = sset_of(set.brk);
    char t[24];
    uint32_t k;
    cv_begin(240, 52, C_BLACK);
    cv_text(6, 2, &FONT_T, "BREAK", C_GRAY);
    cv_text(96, 2, &FONT_T, break_name(set.brk), C_HI);
    for (k = 0; k < 32u; k++) {          /* the two bars' 16ths, the window lit */
        int in = ss && k >= ss->loop_start && k < (uint32_t)ss->loop_start + ss->loop_steps;
        cv_rect(6 + (int32_t)k * 7, 24, 6, 14, !ss || in ? C_BLOCK_HI : C_BLOCK);
        if (!(k & 3u))
            cv_rect(6 + (int32_t)k * 7, 40, 1, 4, k & 15u ? C_LINE : C_GRAY);
    }
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);
    if (!ss)
        cv_text(6, 4, &FONT_XS, "A PACK BREAK'S OWN LOOP, PITCH AND GAIN: LOAD A PACK", C_DIM);
    else {
        for (k = 0; k < 4u; k++) {
            static const char *const LN[4] = {"LENGTH", "FROM", "PITCH", "GAIN"};
            loop_value((int)k, t);
            cv_text(6 + (int32_t)k * 58, 2, &FONT_XS, LN[k], C_GRAY);
            cv_text(6 + (int32_t)k * 58, 14, &FONT_T, t, C_HI);
        }
        cv_text(6, 36, &FONT_XS, "SEL + A KNOB: AS THE PACK HAS IT", C_DIM);
    }
    cv_blit(0, 140);
}

static void global_part(uint32_t g)      /* GLO (again: the next part) and ALGORITHM on GLOBAL */
{
    ui.gpage = (uint8_t)g;
    ui.page = PG_GLOBAL;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    page_say();
}
