/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the MIXER (LFO): LEVELS (the break, its fills, the pack's loops and shots, FX), ROUTE (where each goes
 * into the chain and how much, PRD 8.5) and GROOVE (swing). (Part of app.c's unity: included there in order.) */

/* ------------------------------------------------------------------ ROUTE --- */
/* The four sources (BREAK, FILLS, LOOPS, SHOTS) and MASTER, one under another. A source goes into the chain at its
 * slot (PRESETS: IN AT) and through every slot after it; WET is its share through, the rest goes around. ALGORITHM
 * picks the row, K1 LEVEL (its MIXER fader), K2 WET, K3 SEND (into the chain's DELAY and REVERB), K4 DJ (the DJ filter
 * on it). MASTER, after slot 6: K1 FX, K2 PADS, K3 CLICK, K4 OUT */
static int nowave(void)                  /* FX and ROUTE draw from row 44: no waveform above them */
{
    return ui.page == PG_FX || (ui.page == PG_MIX && ui.mpage == 1u);
}
#define RT_ROWS 5u
#define RT_MASTER 4u
static const char *const RT_NAME[RT_ROWS] = {"BREAK", "FILLS", "LOOPS", "SHOTS", "MASTER"};
static uint8_t *rt_level(uint32_t s)    /* source s's fader: the MIXER's LEVELS */
{
    return s == 0u ? &set.brk_level : s == 1u ? &set.fill_level : s == 2u ? &set.lane_level : &set.shot_level;
}
static void pct_int(uint32_t v, char *t)
{
    int_text((int32_t)v, t);
    text_cat(t, "%");
}
static void rt_value(int i, char *t)     /* ROUTE's knob i on the row the cursor is on */
{
    uint32_t r = ui.rt_row;
    t[0] = 0;
    if (r == RT_MASTER) {
        if (i == 0)
            pct_text(set.fx.wet, t);
        else if (i == 3) {
            if (set.out_db > 0)
                text_cat(t, "+");
            int_text(set.out_db, t);
            text_cat(t, " DB");
        } else
            pct_int(i == 1 ? set.pads_level : set.click, t);
        return;
    }
    if (i == 0)
        pct_int(*rt_level(r), t);
    else if (i == 1) {
        if (set.rt_wet[r])
            pct_int(set.rt_wet[r], t);
        else
            text_cat(t, "AROUND");
    } else if (i == 2)
        pct_int(set.rt_send[r], t);
    else
        text_cat(t, set.rt_dj >> r & 1u ? "ON" : "OFF");
}
static const char *rt_knob(int i)        /* its name */
{
    static const char *const K[2][4] = {{"LEVEL", "WET", "SEND", "DJ"}, {"FX", "PADS", "CLICK", "OUT"}};
    return K[ui.rt_row == RT_MASTER][i & 3];
}
static void rt_turn(int i, int32_t d)    /* ROUTE: a knob */
{
    uint32_t r = ui.rt_row;
    char t[12];
    if (r == RT_MASTER) {
        if (i == 0)
            set.fx.wet = knob_f(set.fx.wet, d, 0.02f, 0.0f, 1.0f);
        else if (i == 1)
            set.pads_level = (uint8_t)clamp((int32_t)set.pads_level + d * 2, 0, 100);
        else if (i == 2)
            set.click = (uint8_t)clamp((int32_t)set.click + d * 5, 0, 100);
        else
            set.out_db = (int8_t)clamp((int32_t)set.out_db + d, -12, 6);
    } else if (i == 0) {
        uint8_t *lv = rt_level(r);
        *lv = (uint8_t)clamp((int32_t)*lv + d * 2, 0, 100);
    } else if (i == 1)
        set.rt_wet[r] = (uint8_t)clamp((int32_t)set.rt_wet[r] + d * 2, 0, 100);
    else if (i == 2)
        set.rt_send[r] = (uint8_t)clamp((int32_t)set.rt_send[r] + d * 2, 0, 100);
    else
        set.rt_dj = (uint8_t)(d > 0 ? set.rt_dj | 1u << r : set.rt_dj & ~(1u << r));
    rt_value(i, t);
    app_say(i == 0 && r < RT_MASTER ? RT_NAME[r] : i == 3 && r < RT_MASTER ? "DJ FILTER" : rt_knob(i), t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void rt_in_at(int32_t d)          /* ROUTE: PRESETS, the slot the row's source goes in at */
{
    uint32_t r = ui.rt_row;
    char t[12] = "IN AT ";
    if (r == RT_MASTER) {
        app_say("MASTER", "AFTER SLOT 6");
        return;
    }
    set.rt_at[r] = (uint8_t)clamp((int32_t)set.rt_at[r] + (d > 0 ? 1 : -1), 0, BRK_FX_SLOTS - 1);
    text_cat(t, SLOT_NUM[set.rt_at[r]]);
    app_say(RT_NAME[r], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    changed();
}
static void rt_walk(int32_t d)           /* ROUTE: ALGORITHM, the row */
{
    ui.rt_row = (uint8_t)clamp((int32_t)ui.rt_row + (d > 0 ? 1 : -1), 0, RT_ROWS - 1);
    page_say();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void route_push(void)             /* ROUTE's settings into the engine (every pass: single words) */
{
    float w[BRK_SRC];
    uint32_t s;
    for (s = 0; s < BRK_SRC; s++)
        w[s] = (float)set.rt_wet[s] * 0.01f;
    brk_fx_route(set.rt_at, w, set.rt_dj, (float)set.pads_level * 0.01f, brk_exp2f((float)set.out_db * (1.0f / 6.0206f)));
}
static int rt_passes(uint32_t s, uint32_t k)   /* source s goes through slot k (in before it, some of it through) */
{
    return k >= set.rt_at[s] && set.rt_wet[s] && *rt_level(s);
}
/* the ROUTE picture, 240 x 148 from row 44 (where other pages have the waveform and the blocks), in three strips */
static void rt_row_draw(uint32_t r, int32_t y)
{
    uint32_t here = ui.rt_row == r, k;
    int32_t yc = y + 9, x;
    char t[12];
    if (here) {
        cv_rect(0, y, 240, 18, C_BLOCK);
        cv_rect(0, y, 2, 18, C_HI);
    }
    cv_text(6, y - 1, &FONT_XS, RT_NAME[r], here ? C_HI : C_WHITE);
    cv_rect(6, y + 13, 44, 3, C_LINE);   /* its level (MASTER: its FX) */
    {
        float lv = r == RT_MASTER ? set.fx.wet : (float)*rt_level(r) * 0.01f;
        cv_rect(6, y + 13, (int32_t)(44.0f * brk_clampf(lv, 0.0f, 1.0f) + 0.5f), 3, here ? C_HI : C_GRAY);
    }
    t[0] = 0;
    if (r == RT_MASTER) {                /* after slot 6: the pads, the limiter, OUT */
        cv_rect(52, yc - 1, 138, 2, C_WHITE);
        cv_rect(98, y + 3, 34, 13, C_BLOCK);
        cv_frame(98, y + 3, 34, 13, C_LINE);
        cv_text(103, y + 3, &FONT_T, "PADS", C_GRAY);
        cv_rect(140, y + 3, 28, 13, C_BLOCK);
        cv_frame(140, y + 3, 28, 13, C_LINE);
        cv_text(146, y + 3, &FONT_T, "LIM", C_GRAY);
        if (set.out_db > 0)
            text_cat(t, "+");
        int_text(set.out_db, t);
        text_cat(t, " DB");
    } else {
        uint32_t at = set.rt_at[r], wet = set.rt_wet[r];
        int32_t xin = 60 + (int32_t)at * 20;
        if (set.rt_dj >> r & 1u)         /* the DJ filter on it */
            cv_text(42, y + 1, &FONT_T, "DJ", C_HI);
        for (x = 52; x < xin - 2; x += 3)   /* the slots it skips: dotted */
            cv_rect(x, yc, 1, 1, C_LINE);
        if (wet) {                       /* its share through: in at its slot, on to OUT */
            cv_rect(xin, yc - 1, 190 - xin, 2, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 5, yc - 3, 2, 7, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 3, yc - 2, 2, 5, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 1, yc - 1, 2, 3, wet >= 50u ? C_HI : C_AMB);
        }
        if (wet < 100u)                  /* the rest, around */
            cv_rect(52, yc + 7, 138, 1, C_GRAY);
        for (k = at; wet && k < BRK_FX_SLOTS; k++) {   /* a square at each slot it goes through */
            const brk_fxslot_t *sl = chs(k);
            int32_t cx = 70 + (int32_t)k * 20;
            if (sl->type == FXT_EMPTY)
                continue;
            cv_rect(cx - 4, yc - 4, 9, 9, here ? C_BLOCK : C_BLACK);
            if (sl->on)
                cv_rect(cx - 3, yc - 3, 7, 7, C_HI);
            else
                cv_frame(cx - 3, yc - 3, 7, 7, C_GRAY);
        }
        pct_int(*rt_level(r), t);
    }
    cv_text(236 - text_w(&FONT_T, t), y + 4, &FONT_T, t, here ? C_WHITE : C_GRAY);
}
static void rt_picture(int32_t top)
{
    uint32_t k;
    cv_oy = -top;
    for (k = 0; k < BRK_FX_SLOTS; k++) { /* the slots, as FX's tab bar shows them: amber on, grey bypassed, an outline
                                          * empty */
        const brk_fxslot_t *sl = chs(k);
        int32_t x = 63 + (int32_t)k * 20, op = sl->on && sl->type != FXT_EMPTY;
        if (sl->type == FXT_EMPTY)
            cv_frame(x, 2, 13, 11, C_LINE);
        else
            cv_rect(x, 2, 13, 11, op ? C_HI : C_LINE);
        cv_text(x + 4, 1, &FONT_T, SLOT_NUM[k], op ? C_BLACK : sl->type == FXT_EMPTY ? C_LINE : C_GRAY);
    }
    cv_text(196, 1, &FONT_T, "OUT", C_GRAY);
    for (k = 0; k < RT_MASTER; k++)
        rt_row_draw(k, 13 + (int32_t)k * 18);
    cv_rect(0, 85, 240, 1, C_BLOCK);
    rt_row_draw(RT_MASTER, 87);
    cv_oy = 0;
}
static void draw_route(void)
{
    cv_begin(240, 105, C_BLACK);
    rt_picture(0);
    cv_oy = 0;
    cv_blit(0, 87);
}

/* the MIXER's knob i on part h, as the foot and the strip show it: LEVELS BREAK, FILLS, LOOPS, SHOTS; ROUTE the row's;
 * GROOVE SWING */
static void mix_value(uint32_t h, int i, char *t)
{
    t[0] = 0;
    if (h == 1u) {
        rt_value(i, t);
        return;
    }
    if (h) {
        if (i == 0)
            pct_int(set.swing, t);
        return;
    }
    if ((i == 2 && !ly_nl) || (i == 3 && !ly_ns))   /* the pack's loops, its shots: their faders, or none */
        text_cat(t, "NONE");
    else
        pct_int(*rt_level((uint32_t)i), t);
}

/* the MIXER's strip: channels side by side (a fader, its value; BREAK and LANES with their level meters, FX with
 * the chain's slots; their values are in the foot), drawn as one 240 x 104 picture in two 52-row strips. GROOVE:
 * swing, the drums' route */
#define MX_Y 18                          /* the faders and meters: from row 18, 80 rows (the values are in the foot) */
#define MX_H 80
static int32_t meter_px(float lv, int32_t h)   /* a level's height on an h-pixel meter: -48..0 dBFS */
{
    float db = lv > 0.0039f ? 6.0206f * brk_log2f(lv) : -48.0f;
    return (int32_t)(brk_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * (float)h + 0.5f);
}
static void mix_meter(int32_t x, float lv)
{
    int32_t h = meter_px(lv, MX_H);
    cv_rect(x, MX_Y, 5, MX_H, C_BLOCK);
    if (h)
        cv_rect(x, MX_Y + MX_H - h, 5, h, h >= MX_H - 2 ? C_WHITE : h >= MX_H * 5 / 6 ? C_AMB : C_HI);
}
static void mix_fader(int32_t x, float v, int on)   /* 0..1 from the bottom */
{
    int32_t h = (int32_t)(brk_clampf(v, 0.0f, 1.0f) * (float)MX_H + 0.5f);
    cv_rect(x, MX_Y, 14, MX_H, C_BLOCK);
    if (h)
        cv_rect(x + 2, MX_Y + MX_H - h, 10, h, on ? C_HI : C_DIM);
    cv_rect(x - 1, MX_Y + MX_H - h - 1, 16, 2, C_WHITE);   /* the cap */
}
static void mix_picture(int32_t top)
{
    static const char *const NAME[5] = {"BREAK", "FILLS", "LOOPS", "SHOTS", "FX"};
    uint32_t c;
    cv_oy = -top;                        /* (this strip's rows of the picture) */
    if (ui.mpage) {                      /* GROOVE */
        cv_text(6, 1, &FONT_XS, "SWING", C_GRAY);
        mix_fader(10, (float)(set.swing - 50u) * (1.0f / 25.0f), set.swing > 50u);
        cv_text(66, 40, &FONT_XS, "LFO: LEVELS", C_DIM);
        return;
    }
    for (c = 0; c < 5u; c++) {           /* five channels, 48 wide: BREAK, FILLS, LOOPS, SHOTS (K1-K4), FX (ROUTE's
                                          * MASTER, PERFORM's K3) */
        int32_t x = (int32_t)c * 48;
        uint32_t has = c != 2u ? (c != 3u || ly_ns) : ly_nl;
        if (c)
            cv_rect(x, 4, 1, 96, C_LINE);
        cv_text(x + 5, 1, &FONT_T, NAME[c], C_GRAY);
        if (c < 4u) {
            static const volatile float *const M[4] = {&meter_brk, &meter_fl, &meter_ov, &meter_sh};
            if (has) {
                uint8_t lv = *rt_level(c);
                mix_fader(x + 6, (float)lv * 0.01f, lv > 0u);
            }
            mix_meter(x + 24, *M[c]);
        }
    }
    mix_fader(198, set.fx.wet, set.fx.wet > 0.005f);
    for (c = 0; c < BRK_FX_SLOTS; c++) { /* the chain's six slots, lit while on */
        const brk_fxslot_t *sl = chs(c);
        int on = sl->on && sl->type != FXT_EMPTY;
        cv_rect(222, MX_Y + (int32_t)c * 14, 6, 11, on ? C_BLOCK_HI : sl->type == FXT_EMPTY ? C_BLACK : C_BLOCK);
        if (sl->type == FXT_EMPTY)
            cv_rect(222, MX_Y + (int32_t)c * 14 + 5, 6, 1, C_LINE);
    }
}
static void draw_mixer(void)
{
    uint32_t c;
    static const char *const N[4] = {"BREAK", "FILLS", "LOOPS", "SHOTS"};
    cv_begin(240, 36, C_BLACK);
    for (c = 0; c < 4u; c++) {
        int32_t x = (int32_t)c * 60;
        uint8_t lv = *rt_level(c);
        char v[12];
        if (c) cv_rect(x, 0, 1, 34, C_LINE);
        cv_text(x + 4, 1, &FONT_T, N[c], C_GRAY);
        pct_int(lv, v);
        cv_text(x + 4, 12, &FONT_T, v, C_WHITE);
        cv_rect(x + 4, 27, 50, 4, C_BLOCK);
        if (lv) cv_rect(x + 4, 27, (int32_t)(50u * lv / 100u), 4, C_HI);
        if ((c == 2u && !ly_nl) || (c == 3u && !ly_ns))
            cv_text(x + 34, 12, &FONT_T, "NONE", C_DIM);
    }
    cv_blit(0, 44);
    draw_route();
}
