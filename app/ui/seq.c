/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the pattern sequencer (SEQ), the drum lanes and REC. (Part of app.c's unity: included there in order.) */

/* ---- the pattern sequencer (SEQ) and the drum lanes (each hit a slice of its role: the Slice Map), REC */
enum { SL_BREAK1, SL_BREAK2, SL_KICK, SL_SNARE, SL_HAT, SL_SHOTS, NSEQL };
static const char *const SEQ_LANE_NAME[NSEQL] = {"STEPS 1-16", "STEPS 17-32", "KICK", "SNARE", "HAT", "SHOTS"};
static const char *const LANE_NAME[NLANES] = {"KICK", "SNARE", "HAT"};
static void seq_value(int i, char *t);
typedef struct {
    brk_fxslot_t slot;
    brk_mbc_t mbc;
    brk_fxx_t fxx;
} undo_fx_t;
typedef struct {
    uint8_t valid, kind, index, side, swapped;
    uint16_t size;
    uint32_t when, what;
    uint8_t bytes[sizeof(pat_t)];
} edit_snapshot_t;
_Static_assert(sizeof(undo_fx_t) <= sizeof(pat_t), "one edit snapshot holds an FX slot");
_Static_assert(sizeof(mc_scene_t) <= sizeof(pat_t), "one edit snapshot holds a MATHCORE scene");
/* Bounded snapshots: one target at a time, never sample buffers or the whole settings bank. */
static edit_snapshot_t undo_edit, ab_edit;
static uint32_t n_slices(void)
{
    const brk_break_t *b = brk_get_break();
    return b && b->nslices < 16u ? b->nslices : 16u;
}
static pat_t *pat_now(void) { return &pats.p[set.pattern % NPAT]; }
static int seq_drum(void) { return ui.seq_lane >= SL_KICK && ui.seq_lane <= SL_HAT; }
/* a layer event's name (BRK_EV_*): "SHOT 3", "LOOP 2 ON", "LOOP 2 OFF"; short ("3", "L2") for a step's block */
static void ev_name(uint32_t e, char *t, int sh)
{
    uint32_t n = e <= BRK_EV_ON0 ? e - BRK_EV_SHOT0 : e <= BRK_EV_OFF0 ? e - BRK_EV_ON0 : e - BRK_EV_OFF0;
    t[0] = 0;
    if (!e || e > BRK_EV_MAX) {
        text_cat(t, sh ? "-" : "NONE");
        return;
    }
    if (e > BRK_EV_ON0)
        text_cat(t, sh ? "L" : "LOOP ");
    else if (!sh)
        text_cat(t, "SHOT ");
    int_text((int32_t)n, t + text_len(t));
    if (!sh && e > BRK_EV_ON0)
        text_cat(t, e > BRK_EV_OFF0 ? " OFF" : " ON");
}

static int ab_matches(uint8_t kind, uint8_t index)
{
    if (!ab_edit.valid)
        return 0;
    if (ab_edit.kind == kind && ab_edit.index == index)
        return 1;
    return ab_edit.kind == SNAP_SCENE && kind == SNAP_LANE && index / MC_LANES == ab_edit.index;
}
static void snapshot_swap(edit_snapshot_t *snap, uint8_t kind, uint8_t index, void *target, uint32_t size)
{
    uint32_t i;
    for (i = 0; i < size; i++) {
        uint8_t tmp = ((uint8_t *)target)[i];
        ((uint8_t *)target)[i] = snap->bytes[i];
        snap->bytes[i] = tmp;
    }
    snap->kind = kind;
    snap->index = index;
    snap->size = (uint16_t)size;
}
static void undo_mark_target(uint32_t what, uint8_t kind, uint8_t index, const void *src, uint32_t size)
{
    uint32_t now = plat_ms(), i;
    if (size > sizeof undo_edit.bytes)
        return;
    if (!undo_edit.valid || undo_edit.kind != kind || undo_edit.index != index ||
        undo_edit.what != what || !undo_edit.when || now - undo_edit.when > 1500u) {
        for (i = 0; i < size; i++)
            undo_edit.bytes[i] = ((const uint8_t *)src)[i];
        undo_edit.valid = 1u;
        undo_edit.kind = kind;
        undo_edit.index = index;
        undo_edit.size = (uint16_t)size;
        undo_edit.what = what;
    }
    undo_edit.when = now;
    if (ab_matches(kind, index) && !ab_edit.swapped)
        ab_edit.side = 1u;              /* before the first swap, edits create B; later edits stay on their active side */
}
static void undo_mark_fx(uint32_t what, uint32_t slot)
{
    undo_fx_t x;
    uint8_t *p = (uint8_t *)&x;
    uint32_t i, now = plat_ms();
    if (!undo_edit.valid || undo_edit.kind != SNAP_FX || undo_edit.index != (slot % BRK_FX_SLOTS) ||
        undo_edit.what != what || !undo_edit.when || now - undo_edit.when > 1500u) {
        x.slot = (*chs(slot % BRK_FX_SLOTS));
        x.mbc = (*chm(slot % BRK_FX_SLOTS));
        x.fxx = (*chx(slot % BRK_FX_SLOTS));
        for (i = 0; i < sizeof x; i++)
            undo_edit.bytes[i] = p[i];
        undo_edit.valid = 1u;
        undo_edit.kind = SNAP_FX;
        undo_edit.index = (uint8_t)(slot % BRK_FX_SLOTS);
        undo_edit.size = (uint16_t)sizeof x;
        undo_edit.what = what;
    }
    undo_edit.when = plat_ms();
    if (ab_matches(SNAP_FX, (uint8_t)(slot % BRK_FX_SLOTS)) && !ab_edit.swapped)
        ab_edit.side = 1u;
}
static void undo_mark(uint32_t what)
{
    undo_mark_target(what, SNAP_PATTERN, (uint8_t)(set.pattern % NPAT), pat_now(), sizeof(pat_t));
}
static void undo_swap(void)
{
    uint32_t i;
    char detail[24];
    detail[0] = 0;
    if (!undo_edit.valid) {
        app_warn("UNDO", "NOTHING YET");
        return;
    }
    if (undo_edit.kind == SNAP_FX) {
        undo_fx_t x;
        x.slot = (*chs(undo_edit.index));
        x.mbc = (*chm(undo_edit.index));
        x.fxx = (*chx(undo_edit.index));
        for (i = 0; i < sizeof x; i++) {
            uint8_t t = ((uint8_t *)&x)[i];
            ((uint8_t *)&x)[i] = undo_edit.bytes[i];
            undo_edit.bytes[i] = t;
        }
        (*chs(undo_edit.index)) = x.slot;
        (*chm(undo_edit.index)) = x.mbc;
        (*chx(undo_edit.index)) = x.fxx;
        settings_apply();
        text_cat(detail, "FX SLOT ");
        int_text((int32_t)undo_edit.index + 1, detail + 8);
    } else {
        void *target = 0;
        uint32_t size = undo_edit.size;
        if (undo_edit.kind == SNAP_PATTERN && undo_edit.index < NPAT)
            target = &pats.p[undo_edit.index];
        else if (undo_edit.kind == SNAP_SCENE && undo_edit.index < MC_SCENES)
            target = &mcs.sc[undo_edit.index];
        else if (undo_edit.kind == SNAP_LANE && undo_edit.index < MC_SCENES * MC_LANES)
            target = &mcs.sc[undo_edit.index / MC_LANES].lane[undo_edit.index % MC_LANES];
        else if (undo_edit.kind == SNAP_MACRO && undo_edit.index < 4u)
            target = &set.mc_macro[undo_edit.index];
        else if (undo_edit.kind == SNAP_MAP && undo_edit.index < NPFX)
            target = &mq.key[undo_edit.index];
        if (!target || size > sizeof undo_edit.bytes) {
            app_warn("UNDO", "NOT AVAILABLE");
            return;
        }
        snapshot_swap(&undo_edit, undo_edit.kind, undo_edit.index, target, size);
        if (undo_edit.kind == SNAP_PATTERN) {
            if (undo_edit.index == set.pattern % NPAT)
                pat_apply();
            text_cat(detail, "PATTERN ");
            int_text((int32_t)undo_edit.index + 1, detail + 8);
        } else if (undo_edit.kind == SNAP_SCENE || undo_edit.kind == SNAP_LANE) {
            brk_mc_scenes(mcs.sc);
            text_cat(detail, "SCENE ");
            detail[6] = (char)('A' + (undo_edit.kind == SNAP_SCENE ? undo_edit.index : undo_edit.index / MC_LANES));
            detail[7] = 0;
            if (undo_edit.kind == SNAP_LANE) {
                text_cat(detail, " LANE ");
                int_text((int32_t)(undo_edit.index % MC_LANES) + 1, detail + 13);
            }
        } else if (undo_edit.kind == SNAP_MACRO) {
            settings_apply();
            text_cat(detail, "MACRO");
        } else {
            text_cat(detail, "BLACK KEY ");
            int_text((int32_t)undo_edit.index + 1, detail + 10);
        }
    }
    undo_edit.when = 0u;
    ab_invalidate();                     /* the compare snapshot may no longer describe the restored edit state */
    set_dirty = 1u;
    app_say("UNDO", detail);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int ab_swap_target(uint8_t kind, uint8_t index, void *target, uint32_t size)
{
    uint32_t i;
    if (size > sizeof ab_edit.bytes)
        return -1;
    if (!ab_edit.valid || ab_edit.kind != kind || ab_edit.index != index || ab_edit.size != size) {
        for (i = 0; i < size; i++)
            ab_edit.bytes[i] = ((uint8_t *)target)[i];
        ab_edit.valid = 1u;
        ab_edit.kind = kind;
        ab_edit.index = index;
        ab_edit.side = 0u;
        ab_edit.swapped = 0u;
        ab_edit.size = (uint16_t)size;
        undo_edit.when = 0u;
        return 0;
    }
    snapshot_swap(&ab_edit, kind, index, target, size);
    ab_edit.swapped = 1u;
    ab_edit.side ^= 1u;
    undo_edit.when = 0u;
    if (kind == SNAP_PATTERN)
        pat_apply();
    else if (kind == SNAP_SCENE || kind == SNAP_LANE)
        brk_mc_scenes(mcs.sc);
    else if (kind == SNAP_MACRO)
        settings_apply();
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return ab_edit.side ? 2 : 1;
}
static void ab_invalidate(void)
{
    ab_edit.valid = 0u;
}
static int ab_swap_fx(uint32_t slot)
{
    undo_fx_t x;
    uint8_t *p = (uint8_t *)&x;
    uint32_t i, k = slot % BRK_FX_SLOTS;
    x.slot = (*chs(k));
    x.mbc = (*chm(k));
    x.fxx = (*chx(k));
    if (!ab_edit.valid || ab_edit.kind != SNAP_FX || ab_edit.index != k || ab_edit.size != sizeof x) {
        for (i = 0; i < sizeof x; i++)
            ab_edit.bytes[i] = p[i];
        ab_edit.valid = 1u;
        ab_edit.kind = SNAP_FX;
        ab_edit.index = (uint8_t)k;
        ab_edit.side = 0u;
        ab_edit.swapped = 0u;
        ab_edit.size = (uint16_t)sizeof x;
        undo_edit.when = 0u;
        return 0;
    }
    for (i = 0; i < sizeof x; i++) {
        uint8_t t = p[i];
        p[i] = ab_edit.bytes[i];
        ab_edit.bytes[i] = t;
    }
    (*chs(k)) = x.slot;
    (*chm(k)) = x.mbc;
    (*chx(k)) = x.fxx;
    settings_apply();
    ab_edit.swapped = 1u;
    ab_edit.side ^= 1u;
    undo_edit.when = 0u;
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return ab_edit.side ? 2 : 1;
}
static uint32_t pat_len(void)            /* the steps the engine plays of a pattern: the break's (2 bars: 32) */
{
    const brk_break_t *b = brk_get_break();
    uint32_t n = (b ? b->bars : 2u) * BRK_STEPS_PER_BAR;
    return n < PAT_STEPS ? n : PAT_STEPS;
}
static void lane_toggle(uint32_t l, uint32_t i)
{
    pat_t *p = pat_now();
    undo_mark(UNDO_LANE_TOGGLE);
    p->lane[l] ^= (uint16_t)(1u << i);
    pat_lanes_out();
    say_int(p->lane[l] >> i & 1u ? LANE_NAME[l] : "OFF", (int32_t)i + 1, "");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    set_dirty = 1u;
}
/* REC: the step a key or a note lands on (the one playing, or the next past its middle) */
static uint32_t rec_at(uint32_t len, int bar)
{
    brk_status_t st;
    int32_t k;
    brk_status(&st);
    k = bar ? st.bar16 : st.step;
    if (k < 0)
        k = 0;
    return ((uint32_t)k + (st.phase > 0.5f ? 1u : 0u)) % len;
}
static void rec_slice(uint32_t s)
{
    uint32_t k = rec_at(pat_len(), 0);
    undo_mark(UNDO_STEP);
    pat_now()->st[k][0] = (uint8_t)(s + 2u);
    pat_step_out(k);
    set_dirty = 1u;
}
static int playing_now(void)
{
    brk_status_t st;
    brk_status(&st);
    return st.playing;
}
/* REC: a layer event (a shot hit, a loop tapped on or off) into the pattern, at the step it lands on: the nearest
 * (grid 0), or the next point of grid steps (its quantise: 1 a step, 4 a beat, 16 a bar). 1: that step is still to
 * come (the pattern plays it there: the key need not) */
static int rec_layer(uint32_t ev, uint32_t grid)
{
    brk_status_t st;
    uint32_t len = pat_len(), c, k;
    brk_status(&st);
    if (!ui.rec || !st.playing)
        return 0;
    c = st.step < 0 ? 0u : (uint32_t)st.step % len;
    k = !grid ? (c + (st.phase > 0.5f ? 1u : 0u)) % len : grid >= len ? 0u : ((c / grid + 1u) * grid) % len;
    undo_mark(UNDO_STEP);
    pat_now()->st[k][3] = (uint8_t)ev;
    pat_step_out(k);
    set_dirty = 1u;
    return k != c;
}
static void midi_slice(int s, int on)    /* a note 48..63: as the white key, recorded with REC */
{
    if (on && ui.rec && playing_now())
        rec_slice((uint32_t)s);
    brk_key(s, on);
}
static void midi_drum(uint32_t r)        /* a drum note: its role's slice now, and with REC into its lane */
{
    uint32_t l = r == ROLE_KICK ? LANE_KICK : r == ROLE_SNARE ? LANE_SNARE : LANE_HAT;
    brk_role_hit(r);
    if (ui.rec && playing_now() && r != ROLE_PERC) {
        undo_mark(UNDO_LANE_TOGGLE);
        pat_now()->lane[l] |= (uint16_t)(1u << rec_at(16u, 1));
        pat_lanes_out();
        set_dirty = 1u;
    }
}
/* K1-K4 on a drum lane (SEQ): FILL n hits spread evenly (Euclidean, from the downbeat), ROTATE it a step,
 * CLEAR (left) or four on the floor (right), COPY the previous pattern's lane */
static void lane_knob(int i, int32_t d)
{
    static const char *const NAME[4] = {"FILL", "ROTATE", "LANE", "COPY"};
    uint32_t l = ui.seq_lane - SL_KICK, m = pat_now()->lane[l], n = 0u, k;
    char t[16];
    undo_mark(UNDO_LANE + (uint32_t)i);
    if (i == 0) {
        for (k = m; k; k >>= 1)
            n += k & 1u;
        n = (uint32_t)clamp((int32_t)n + (d > 0 ? 1 : -1), 0, 16);
        for (m = 0u, k = 0u; k < 16u; k++)
            if (k * n % 16u < n)
                m |= 1u << k;
    } else if (i == 1)                   /* right: later */
        m = (d > 0 ? m << 1 | m >> 15 : m >> 1 | m << 15) & 0xFFFFu;
    else if (i == 2)
        m = d > 0 ? 0x1111u : 0u;
    else
        m = pats.p[(set.pattern + NPAT - 1u) % NPAT].lane[l];
    pat_now()->lane[l] = (uint16_t)m;
    pat_lanes_out();
    set_dirty = 1u;
    seq_value(i, t);
    app_say(NAME[i], i == 2 ? (m ? "4X4" : "CLEARED") : t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_key(uint32_t i)          /* a white key on SEQ: the step to edit, or a drum step on and off */
{
    char t[16];
    if (seq_drum()) {
        lane_toggle(ui.seq_lane - SL_KICK, i);
        return;
    }
    if (ui.seq_lane == SL_SHOTS) {       /* SHOTS: the pen on the step, or the step cleared */
        uint32_t k = ui.shot_half * 16u + i % 16u, pen = ui.shot_pen % BRK_EV_MAX + 1u;
        uint8_t *b = &pat_now()->st[k % PAT_STEPS][3];
        undo_mark(UNDO_LANE_TOGGLE);
        *b = (uint8_t)(*b == pen ? 0u : pen);
        pat_step_out(k % PAT_STEPS);
        set_dirty = 1u;
        {
            char h[12] = "STEP ";
            int_text((int32_t)k + 1, h + 5);
            ev_name(*b, t, 0);
            app_say(h, *b ? t : "NONE");
        }
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    ui.seq_step = (uint8_t)(ui.seq_lane * 16u + i);
    seq_value(0, t);
    say_int("STEP", (int32_t)ui.seq_step + 1, "");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_clear(int lane_only)     /* SEL + REC: on SEQ the lane, else the whole pattern */
{
    pat_t *p = pat_now();
    uint32_t k;
    undo_mark(UNDO_CLEAR);
    if (!lane_only || ui.seq_lane < SL_KICK)
        for (k = 0; k < PAT_STEPS; k++)
            if (!lane_only || k / 16u == ui.seq_lane) {
                p->st[k][0] = 1u;
                p->st[k][1] = p->st[k][2] = 0u;
            }
    if (!lane_only || ui.seq_lane == SL_SHOTS)
        for (k = 0; k < PAT_STEPS; k++)
            p->st[k][3] = 0u;
    if (!lane_only)
        p->lane[LANE_KICK] = p->lane[LANE_SNARE] = p->lane[LANE_HAT] = 0u;
    else if (seq_drum())
        p->lane[ui.seq_lane - SL_KICK] = 0u;
    pat_apply();
    set_dirty = 1u;
    app_say("CLEARED", lane_only ? SEQ_LANE_NAME[ui.seq_lane] : "PATTERN");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_value(int i, char *t)    /* the step edited: SLICE, PITCH, HITS, REVERSE */
{
    const uint8_t *b = pat_now()->st[ui.seq_step % PAT_STEPS];
    t[0] = 0;
    if (ui.seq_lane == SL_SHOTS) {       /* SHOTS: the pen, the half, CLEAR, COPY (from) */
        if (i == 0)
            ev_name(ui.shot_pen % BRK_EV_MAX + 1u, t, 0);
        else if (i == 1)
            text_cat(t, ui.shot_half ? "17-32" : "1-16");
        else if (i == 2)
            text_cat(t, "L CLR");
        else {
            text_cat(t, "FROM P");
            int_text((int32_t)((set.pattern + NPAT - 1u) % NPAT) + 1, t + 6);
        }
        return;
    }
    if (seq_drum()) {                    /* a drum lane: FILL (its hits), ROTATE, CLEAR / 4X4, COPY (from) */
        uint32_t m = pat_now()->lane[ui.seq_lane - SL_KICK], n = 0u;
        while (m) {
            n += m & 1u;
            m >>= 1;
        }
        if (i == 0) {
            int_text((int32_t)n, t);
            text_cat(t, " HITS");
        } else if (i == 1)
            text_cat(t, "< >");
        else if (i == 2)
            text_cat(t, "L CLR R 4X4");
        else {
            text_cat(t, "FROM P");
            int_text((int32_t)((set.pattern + NPAT - 1u) % NPAT) + 1, t + 6);
        }
        return;
    }
    if (i == 0) {
        if (b[0] < 2u)
            text_cat(t, b[0] ? "LOOP" : "OFF");
        else
            int_text(b[0] - 1, t);
    } else if (i == 1) {
        int_text((int8_t)b[1], t);
        text_cat(t, " ST");
    } else if (i == 2) {
        text_cat(t, "X");
        int_text(((b[2] >> 1) & 3u) + 1, t + 1);
    } else
        text_cat(t, b[2] & 1u ? "REVERSE" : "FORWARD");
}
static void seq_turn(int i, int32_t d)
{
    uint8_t *b = pat_now()->st[ui.seq_step % PAT_STEPS];
    char t[12];
    if (seq_drum()) {
        lane_knob(i, d);
        return;
    }
    if (ui.seq_lane == SL_SHOTS) {
        static const char *const NAME[4] = {"PUT", "HALF", "CLEAR", "COPY"};
        uint32_t k;
        if (i == 0)
            ui.shot_pen = (uint8_t)clamp((int32_t)ui.shot_pen + d, 0, (int32_t)BRK_EV_MAX - 1);
        else if (i == 1)
            ui.shot_half = (uint8_t)(d > 0);
        else if (i == 3 || d < 0) {      /* CLEAR (left), COPY: the lane's events */
            undo_mark(UNDO_LANE + (uint32_t)i);
            for (k = 0; k < PAT_STEPS; k++)
                pat_now()->st[k][3] = i == 3 ? pats.p[(set.pattern + NPAT - 1u) % NPAT].st[k][3] : 0u;
            pat_apply();
            set_dirty = 1u;
        }
        seq_value(i, t);
        app_say(NAME[i], i == 2 ? (d < 0 ? "CLEARED" : "TURN LEFT") : t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    undo_mark(UNDO_STEP + (uint32_t)i);
    if (i == 0)                          /* OFF, LOOP (follow the break), slices 1.. */
        b[0] = (uint8_t)clamp((int32_t)b[0] + d, 0, (int32_t)(n_slices() + 1u));
    else if (i == 1)
        b[1] = (uint8_t)(int8_t)clamp((int8_t)b[1] + d, -12, 12);
    else if (i == 2)
        b[2] = (uint8_t)((b[2] & 1u) | (uint32_t)clamp((int32_t)((b[2] >> 1) & 3u) + (d > 0 ? 1 : -1), 0, 3) << 1);
    else
        b[2] = (uint8_t)((b[2] & ~1u) | (d > 0 ? 1u : 0u));
    pat_step_out(ui.seq_step % PAT_STEPS);
    set_dirty = 1u;
    seq_value(i, t);
    say_int("STEP", (int32_t)ui.seq_step + 1, "");
    app_say(ui.msg[0], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;    /* (the knobs' values too: they show the step) */
}
static void pattern_go(int32_t want)      /* pattern want (playing: at the loop's end); a program change out */
{
    midi_send3(0xC0u, (uint32_t)want, 0u, MO_PC);
    if (playing_now())
        pat_next = (int8_t)want;
    else {
        set.pattern = (uint8_t)want;
        pat_apply();
        set_dirty = 1u;
    }
    say_int(playing_now() ? "NEXT PATTERN" : "PATTERN", want + 1, "");
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static void pattern_pick(int32_t d)      /* PRESETS: the next or previous pattern */
{
    int32_t cur = pat_next >= 0 ? pat_next : set.pattern;
    pattern_go((cur + (d > 0 ? 1 : (int32_t)NPAT - 1)) % (int32_t)NPAT);
}
static uint32_t keys_lit(const brk_status_t *st)   /* the white keys' lights on a lane's page (TAP: the beat) */
{
    if (ui.page == PG_TAP)
        return st->playing && st->bar16 >= 0 && !(st->bar16 & 3) ? 0xFFFFu : 0u;
    uint32_t m = 0u, l = seq_drum() ? ui.seq_lane - SL_KICK : NLANES, i;
    if (ui.seq_lane == SL_SHOTS) {       /* the half's steps with an event */
        for (i = 0; i < 16u; i++)
            if (pat_now()->st[ui.shot_half * 16u + i][3])
                m |= 1u << i;
        if (st->playing && st->step >= 0 && (uint32_t)st->step / 16u == ui.shot_half)
            m ^= 1u << (st->step % 16);
        return m;
    }
    if (l < NLANES) {
        m = pat_now()->lane[l];
        if (st->playing && st->bar16 >= 0)
            m ^= 1u << st->bar16;
        return m;
    }
    for (i = 0; i < 16u; i++)            /* SEQ's break steps: the ones with a slice of their own */
        if (pat_now()->st[ui.seq_lane * 16u + i][0] >= 2u)
            m |= 1u << i;
    if (st->playing && st->step >= 0 && (uint32_t)st->step / 16u == ui.seq_lane)
        m ^= 1u << (st->step % 16);
    return m;
}
/* the drum lanes of the pattern playing (the SEQ page's lower strip): kick, snare and hat, 16
 * steps each, the lane the keys edit outlined, the step playing white */
static void draw_lanes(const brk_status_t *st, uint32_t sel)
{
    uint32_t l, i;
    char t[2];
    cv_begin(240, 52, C_BLACK);
    for (l = 0; l < NLANES; l++) {
        uint32_t m = pat_now()->lane[l];
        int32_t y = (int32_t)l * 12;
        t[0] = LANE_NAME[l][0];
        t[1] = 0;
        cv_text(2, y, &FONT_XS, t, l == sel ? C_HI : C_DIM);
        for (i = 0; i < 16u; i++) {
            int on = m >> i & 1u, now = st->playing && st->bar16 == (int8_t)i;
            int32_t x = 14 + (int32_t)i * 14;
            uint16_t c = now ? C_WHITE : on ? (l == sel ? C_BLOCK_HI : C_AMB) : (i & 3u) ? C_BLOCK : C_LINE;
            cv_rect(x, y + 1, 12, 10, c);
            if (now)
                cv_rect(x + 2, y + 3, 8, 6, on ? C_BLOCK_HI : C_BLOCK);
        }
    }
    cv_blit(0, 140);
}

/* the SEQ page: the break's 16 steps of the half the keys edit (each its slice, LOOP, or off; the step edited
 * outlined, the one playing lit), or a drum lane picked; then the lanes */
static void draw_seq(const brk_status_t *st)
{
    const pat_t *p = pat_now();
    uint32_t i;
    char t[24];
    cv_begin(240, 52, C_BLACK);
    t[0] = 'P';
    int_text((int32_t)set.pattern + 1, t + 1);
    text_cat(t, pat_next >= 0 ? " >" : "  ");
    text_cat(t, SEQ_LANE_NAME[ui.seq_lane % NSEQL]);
    cv_text(6, 0, &FONT_XS, t, C_GRAY);
    if (ui.rec)
        cv_text(234 - text_w(&FONT_XS, "REC"), 0, &FONT_XS, "REC", C_AMB);
    if (ui.seq_lane < SL_KICK)
        for (i = 0; i < 16u; i++) {
            uint32_t k = ui.seq_lane * 16u + i, v = p->st[k][0];
            int32_t x = 1 + (int32_t)i * 15;
            int now = st->playing && st->step == (int32_t)k, sel = k == ui.seq_step;
            cv_rect(x, 16, 13, 32, sel ? C_WHITE : now ? C_BLOCK_HI : (i & 3u) ? C_BLOCK : C_LINE);
            if (sel)
                cv_rect(x + 1, 17, 11, 30, now ? C_BLOCK_HI : C_BLOCK);
            t[0] = 0;
            if (v >= 2u)
                int_text((int32_t)v - 1, t);
            else
                text_cat(t, v ? "." : "-");
            cv_text(x + (13 - text_w(&FONT_XS, t)) / 2, 22, &FONT_XS, t, now ? C_BLACK : v >= 2u ? C_HI : C_GRAY);
            if (p->st[k][2] & 7u)        /* reversed or ratcheted: a mark */
                cv_rect(x + 3, 42, 7, 2, now ? C_BLACK : C_AMB);
        }
    else if (ui.seq_lane == SL_SHOTS)   /* SHOTS: the half's steps, each its shot (or loop on, off), or none */
        for (i = 0; i < 16u; i++) {
            uint32_t k = ui.shot_half * 16u + i, v = p->st[k][3];
            int32_t x = 1 + (int32_t)i * 15;
            int now = st->playing && st->step == (int32_t)k;
            cv_rect(x, 16, 13, 32, now ? C_BLOCK_HI : (i & 3u) ? C_BLOCK : C_LINE);
            ev_name(v, t, 1);
            cv_text(x + (13 - text_w(&FONT_XS, t)) / 2, 22, &FONT_XS, t,
                    now ? C_BLACK : !v ? C_GRAY : v > BRK_EV_ON0 ? C_AMB : C_HI);
            if (v > BRK_EV_OFF0)         /* a loop off: struck through */
                cv_rect(x + 2, 26, 9, 1, now ? C_BLACK : C_AMB);
        }
    else
        cv_text(6, 22, &FONT_XS, "THE KEYS: THIS LANE'S STEPS", C_DIM);
    cv_blit(0, 88);
    draw_lanes(st, seq_drum() ? ui.seq_lane - SL_KICK : NLANES);
}
