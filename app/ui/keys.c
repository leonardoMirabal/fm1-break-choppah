/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the white keys: each key's loop and slice effect (K1-K4 while held), and the held key's view. (Part of
 * app.c's unity: included there in order.) */

/* ------------------------------------------------- the white keys' own loops --- */
static const char *const KEY_KNOB[4] = {"LENGTH", "PITCH", "START", "MODE"};
static const char *const SLX_KNOB[4] = {"EFFECT", "AMOUNT", "TONE", "LEVEL"};
static const char *const SLX_TAG[BRK_SLX] = {"", "LP", "HP", "CR", "DR", "RM", "EC", "VB"};

/* a key's other layer (a key held, FX): its slice's own effect, amount, tone (the filters' resonance, RING's mix)
 * and level */
static void slx_knob_value(int key, int k, char *t)
{
    const brk_slicefx_t *f = &set.slx[key & 15];
    t[0] = 0;
    if (k == 0)
        text_cat(t, BRK_SLX_NAME[f->type < BRK_SLX ? f->type : 0]);
    else if (k == 1)
        pct_text(f->type == SLX_OFF ? 0.0f : (float)f->amount * 0.01f, t);
    else if (k == 2) {
        if (f->type == SLX_LOPASS || f->type == SLX_HIPASS || f->type == SLX_RING)
            pct_text((float)f->tone * 0.01f, t);
        else
            text_cat(t, "-");
    } else
        pct_text((float)f->level * 0.01f, t);
}

static void slx_knob_turn(int key, int k, int32_t d)
{
    brk_slicefx_t *f = &set.slx[key & 15];
    char t[16];
    if (k == 0)
        f->type = (uint8_t)clamp((int32_t)f->type + (d > 0 ? 1 : -1), 0, BRK_SLX - 1);
    else if (k == 1)
        f->amount = (uint8_t)clamp((int32_t)f->amount + d * 2, 0, 100);
    else if (k == 2)
        f->tone = (uint8_t)clamp((int32_t)f->tone + d * 2, 0, 100);
    else if (k == 3)
        f->level = (uint8_t)clamp((int32_t)f->level + d * 2, 0, 100);
    else
        return;
    ui.key_turned = 1u;
    slx_knob_value(key, k, t);
    app_say(SLX_KNOB[k], t);
    changed();
}
#define KEY_SHOW_MS 160u                 /* a key held this long (or a knob turned) takes the strip: taps don't */

/* the key K1-K4 tune: the white key held, unless a pad was pressed after it */
static int key_tuned(void)
{
    if (ui.key_focus < 0 || !slices_page())
        return -1;
    return ui.pad_focus >= 0 && ui.pad_since > ui.key_since ? -1 : ui.key_focus;
}

static float key_sps(const brk_break_t *b)   /* 16ths in a slice of this break */
{
    return b && b->nslices ? (float)(b->bars * BRK_STEPS_PER_BAR) / (float)b->nslices : 1.0f;
}

/* a length in 16ths as music: 0.5 -> "1/32", 2 -> "1/8", 16 -> "1 BAR", 24 -> "1.5 BAR" */
static void sixteenths_text(float steps, char *t)
{
    static const uint32_t DEN[7] = {2u, 4u, 8u, 16u, 32u, 64u, 128u};
    uint32_t i;
    t[0] = 0;
    if (steps >= 16.0f) {
        tenths_text((int32_t)(steps / 16.0f * 10.0f + 0.5f), t);
        if (t[1] == '.' && t[2] == '0')
            t[1] = 0;                    /* "1.0" -> "1" */
        else if (t[2] == '.' && t[3] == '0')
            t[2] = 0;
        text_cat(t, " BAR");
        return;
    }
    for (i = 0; i < 7u; i++) {           /* the smallest denominator it is a whole number of */
        float n = steps * (float)DEN[i] / 16.0f;
        if (n - (float)(int32_t)(n + 0.001f) < 0.01f && n >= 0.99f) {
            char d[8];
            int_text((int32_t)(n + 0.5f), t);
            text_cat(t, "/");
            int_text((int32_t)DEN[i], d);
            text_cat(t, d);
            return;
        }
    }
    text_cat(t, "1/128");
}

static void key_knob_value(int key, int k, char *t)
{
    const brk_keyset_t *ks = &set.keys[key & 15];
    t[0] = 0;
    if (k == 0)
        sixteenths_text(BRK_KEY_SLICES[ks->len % BRK_KEY_LENS] * key_sps(brk_get_break()), t);
    else if (k == 1) {
        t[0] = ks->pitch > 0 ? '+' : 0;
        t[1] = 0;
        int_text(ks->pitch, t + (ks->pitch > 0));
        text_cat(t, " ST");
    } else if (k == 2)
        pct_text((float)ks->start / 16.0f, t);
    else
        text_cat(t, BRK_KEY_MODE_NAME[ks->mode % BRK_KEY_MODES]);
}

static void key_knob_turn(int key, int k, int32_t d)
{
    brk_keyset_t *ks = &set.keys[key & 15];
    char t[16], n[16];
    if (ui.key_layer) {                  /* the slice's effect layer */
        slx_knob_turn(key, k, d);
        return;
    }
    if (k == 0) {                        /* LENGTH: shortest to longest (3/16 after 1/8, 3/8 after 1/4) */
        int32_t o = 0;
        while (o < (int32_t)BRK_KEY_LENS - 1 && BRK_KEY_ORDER[o] != ks->len)
            o++;
        ks->len = BRK_KEY_ORDER[clamp(o + d, 0, BRK_KEY_LENS - 1)];
    }
    else if (k == 1)
        ks->pitch = (int8_t)clamp((int32_t)ks->pitch + d, -12, 12);
    else if (k == 2)
        ks->start = (uint8_t)clamp((int32_t)ks->start + d, 0, 15);
    else if (k == 3)
        ks->mode = (uint8_t)clamp((int32_t)ks->mode + d, 0, BRK_KEY_MODES - 1);
    else
        return;
    ui.key_turned = 1u;
    key_knob_value(key, k, t);
    n[0] = 0;
    text_cat(n, KEY_KNOB[k]);
    app_say(n, t);
    changed();
}

static int key_custom(int key)           /* the key has settings of its own (a dot on its block) */
{
    const brk_keyset_t *ks = &set.keys[key & 15];
    return ks->len != 3u || ks->pitch || ks->start || ks->mode != KEY_LOOP;
}

/* the held key's view: its loop window zoomed to the strip's width, the part this repeat has played lit, the
 * playhead, the slice lines inside it, and a counter of repeats along the bottom */
#define KW_X 4
#define KW_N 232                         /* columns of waveform */
static uint8_t key_px[KW_N] PLAT_POOL, key_lo[KW_N] PLAT_POOL, key_mid[KW_N] PLAT_POOL, key_hi[KW_N] PLAT_POOL;   /* cached peak and bands (pool) */
static uint32_t key_px_sig, key_max = 1u;   /* (key_max: the window's loudest column: the view fills the height) */

static void key_window(const brk_break_t *b, int key, float *lo, float *w)   /* (as the engine's key_begin) */
{
    const brk_keyset_t *ks = &set.keys[key & 15];
    uint32_t s = (uint32_t)key < b->nslices ? (uint32_t)key : 0u;
    *lo = (float)b->slice[s] + (float)(ks->start & 15u) / 16.0f * (float)(b->slice[s + 1] - b->slice[s]);
    *w = BRK_KEY_SLICES[ks->len % BRK_KEY_LENS] * key_sps(b) * (float)b->len / (float)(b->bars * BRK_STEPS_PER_BAR);
    if (*w < 32.0f)
        *w = 32.0f;
}

static int key_full(void);              /* (mixer.c: no waveform on the screen) */
static uint8_t kv_duo;                   /* the cache holds the split view's two windows (key_px A's, key_lo B's) */
/* the view's rows: under the waveform 96 from FX_Y; with no waveform on the screen the whole area, 148 from 44 */
static int32_t kv_y = FX_Y, kv_h = 96;
static void draw_key_band(int key, const brk_status_t *st, uint32_t now, int32_t top)
{
    int32_t kv_cy = kv_h == 96 ? FX_MID - 4 : 22 + (kv_h - 34) / 2, kv_sc = kv_h == 96 ? 30 : (kv_h - 34) / 2 - 2,
            kv_b = kv_h - 10;                /* (its centre line, its height a side, the bottom row) */
    const brk_break_t *b = brk_get_break();
    const brk_keyset_t *ks = &set.keys[key & 15];
    char t[24], v[16];
    float lo, w, ph;
    uint32_t c, sig, len;
    int32_t px = -1, x, live;
    (void)now;
    cv_begin(240, kv_h == 96 ? FX_BAND : 50u, C_BLACK);
    cv_oy = -top;                        /* (this band's rows of the picture) */
    if (!b || !b->len || !b->pcm) {
        cv_oy = 0;
        cv_blit(0, (uint32_t)(kv_y + top));
        return;
    }
    len = b->len;
    key_window(b, key, &lo, &w);
    sig = (uint32_t)lo ^ (uint32_t)w << 9 ^ len << 3 ^ (uint32_t)key << 27 ^ (uint32_t)set.brk << 16 ^ b->rate;
    if (sig != key_px_sig || kv_duo) {   /* the window's shape: the peak of each column (wrapping round the end) */
        key_px_sig = sig;
        kv_duo = 0u;                     /* (the split view had the cache) */
        {
            float lp_lo = 0.0f, lp_hi = 0.0f;
            float rate = b->rate ? (float)b->rate : 44100.0f;
            float al = 6.2831853f * 180.0f / rate, ah = 6.2831853f * 2500.0f / rate;
            if (al > 0.25f) al = 0.25f;
            if (ah > 0.80f) ah = 0.80f;
            if (al < 0.005f) al = 0.005f;
            if (ah < al) ah = al;
            for (c = 0; c < KW_N; c++) {
                uint32_t i0 = (uint32_t)(lo + w * (float)c / (float)KW_N);
                uint32_t i1 = (uint32_t)(lo + w * (float)(c + 1u) / (float)KW_N);
                uint32_t i, stp = (i1 - i0) / 24u + 1u, pk = 0u;
                float pl = 0.0f, pm = 0.0f, ph = 0.0f;
                for (i = i0; i <= i1; i += stp) {
                    float v = (float)b->pcm[i % len], l, m, h;
                    uint32_t av = (uint32_t)(v < 0.0f ? -v : v);
                    if (av > pk) pk = av;
                    lp_lo += al * (v - lp_lo);
                    lp_hi += ah * (v - lp_hi);
                    l = lp_lo; m = lp_hi - lp_lo; h = v - lp_hi;
                    if ((l < 0.0f ? -l : l) > pl) pl = l < 0.0f ? -l : l;
                    if ((m < 0.0f ? -m : m) > pm) pm = m < 0.0f ? -m : m;
                    if ((h < 0.0f ? -h : h) > ph) ph = h < 0.0f ? -h : h;
                }
                key_px[c] = (uint8_t)(pk > 32767u ? 255u : pk * 255u / 32768u);
                key_lo[c] = (uint8_t)((uint32_t)pl > 32767u ? 255u : (uint32_t)pl * 255u / 32768u);
                key_mid[c] = (uint8_t)((uint32_t)pm > 32767u ? 255u : (uint32_t)pm * 255u / 32768u);
                key_hi[c] = (uint8_t)((uint32_t)ph > 32767u ? 255u : (uint32_t)ph * 255u / 32768u);
            }
            for (key_max = 1u, c = 0; c < KW_N; c++)
                if (key_px[c] > key_max)
                    key_max = key_px[c];
        }
    }
    live = st->key == key;
    ph = live ? st->key_phase : 0.0f;
    if (live) {                          /* the playhead, while it is inside the window */
        float rel = st->pos - lo;
        if (rel < 0.0f)
            rel += (float)len;
        if (rel >= 0.0f && rel < w)
            px = (int32_t)(rel / w * (float)KW_N);
    }
    /* the title: KEY 5, its length and mode; on the right its pitch */
    t[0] = 0;
    text_cat(t, "KEY ");
    int_text(key + 1, v);
    text_cat(t, v);
    text_cat(t, " ");
    if (ui.key_layer) {                  /* the effect layer: the slice's effect */
        const brk_slicefx_t *sf = &set.slx[key & 15];
        text_cat(t, "FX");
        x = cv_text(6, 0, &FONT_B, t, C_HI);
        t[0] = 0;
        text_cat(t, BRK_SLX_NAME[sf->type < BRK_SLX ? sf->type : 0]);
        if (sf->level < 100u) {
            text_cat(t, "  LEVEL ");
            pct_text((float)sf->level * 0.01f, v);
            text_cat(t, v);
        }
        cv_text(x + 8, 4, &FONT_XS, t, sf->type ? C_AMB : C_GRAY);
    } else {
        sixteenths_text(BRK_KEY_SLICES[ks->len % BRK_KEY_LENS] * key_sps(b), v);
        text_cat(t, v);
        x = cv_text(6, 0, &FONT_B, t, C_HI);
        cv_text(x + 8, 4, &FONT_XS, BRK_KEY_MODE_NAME[ks->mode % BRK_KEY_MODES], C_GRAY);
    }
    if (ks->pitch) {
        key_knob_value(key, 1, v);
        cv_text(234 - text_w(&FONT_T, v), 2, &FONT_T, v, C_AMB);
    }
    /* the window: played this repeat lit (from the right when backwards), the rest grey */
    for (c = 0; c < KW_N; c++) {
        int lit = live && (st->key_rev ? (int32_t)c >= px : (int32_t)c <= px) && px >= 0;
        uint32_t m = key_max;        /* the full height, its loudest at the edge, eased up (1 - (1 - v)^2): the quiet
                                      * parts read too */
#define KEY_EASE(v) ((uint32_t)(v) > m ? m : (uint32_t)(v) * (2u * m - ((uint32_t)(v) > m ? m : (uint32_t)(v))) / m)
        wave_draw_col(KW_X + (int32_t)c, kv_cy, kv_sc, KEY_EASE(key_px[c]), KEY_EASE(key_lo[c]),
                      KEY_EASE(key_mid[c]), KEY_EASE(key_hi[c]), m, lit ? WV_LIT : WV_GRAY);   /* (not yet played: grey) */
#undef KEY_EASE
    }
    for (c = 1; c <= b->nslices; c++) {  /* the slice lines inside the window */
        float rel = (float)b->slice[c % b->nslices] - lo;
        if (rel <= 0.0f)
            rel += (float)len;
        if (rel > 0.0f && rel < w)
            cv_rect(KW_X + (int32_t)(rel / w * (float)KW_N), 22, 1, 5, C_GRAY);
    }
    if (px >= 0)
        cv_rect(KW_X + px, 20, 2, kv_b - 16, C_WHITE);
    /* the bottom: this repeat's progress, then a dot for each repeat (sixteen, then round again) */
    cv_rect(KW_X, kv_b + 2, (int32_t)(ph * 120.0f), 3, live ? C_HI : C_LINE);
    cv_rect(KW_X + (int32_t)(ph * 120.0f), kv_b + 2, 120 - (int32_t)(ph * 120.0f), 3, C_BLOCK);
    for (c = 0; c < 16u; c++) {
        int on = live && c <= (uint32_t)(st->key_n % 16u);
        cv_rect(132 + (int32_t)c * 7, kv_b, 5, 6, on ? (c == st->key_n % 16u ? C_WHITE : C_AMB) : C_BLOCK);
    }
    cv_oy = 0;
    cv_blit(0, (uint32_t)(kv_y + top));
}

/* the split view (PRD S-041): a slice of each of the split's breaks sounding at once (a key of A and the layer's of B,
 * either way round, held, latched, from MIDI or a pattern; or the pattern's slice under the layer's), on any page whose
 * white keys are the slices: the key's view as twin lanes, A's loop over B's, each on its slice block (the meeting
 * corners cut on the diagonal) with its square badge, its key and break; the bar's 16 steps between them. Every time
 * a lane's loop comes round it shakes hard, its badge flashes white, and pieces break off its waveform and fall,
 * tumbling, over the whole screen (the other lane, the pads and the knobs) and out of the bottom */
static int duo_keys(const brk_status_t *st, const brk_break_t *b)   /* 1: the main voice is A's, 2: the layer is, 0: none */
{                                        /* (the main voice: a key's loop, or the pattern's slice under the layer) */
    if (!b || !b->split || !b->len || !b->pcm || st->slice < 0 || st->layer < 0 || st->layer_pos < 0.0f ||
        (st->slice >= (int32_t)b->split) == (st->layer >= (int32_t)b->split))
        return 0;
    return st->slice < (int32_t)b->split ? 1 : 2;
}
static uint32_t duo_peaks(const brk_break_t *b, float lo, float w, uint8_t *d)   /* each column's peak, the loudest */
{
    uint32_t c, i, m = 1u;
    for (c = 0; c < KW_N; c++) {
        uint32_t i0 = (uint32_t)(lo + w * (float)c / (float)KW_N), i1 = (uint32_t)(lo + w * (float)(c + 1u) / (float)KW_N),
                 stp = (i1 - i0) / 24u + 1u, pk = 0u;
        for (i = i0; i <= i1; i += stp) {
            int32_t v = b->pcm[i % b->len];
            uint32_t av = (uint32_t)(v < 0 ? -v : v);
            if (av > pk)
                pk = av;
        }
        d[c] = (uint8_t)(pk > 32767u ? 255u : pk * 255u / 32768u);
        if (d[c] > m)
            m = d[c];
    }
    return m;
}
static uint32_t duo_m[2];
#define LN_PIECES 32u                    /* the pieces falling at most (the oldest gives way) */
#define LN_PER 3u                        /* pieces a lane's loop breaks off each time round */
#define LN_SHAKE_MS 150u
#define LN_FLASH_MS 70u
#define LN_BARS 70u                      /* a lane's waveform: 70 bars, 2 px and a gap */
typedef struct { int16_t x, y, vx, vy; uint8_t w, h, c, spin; } ln_piece_t;   /* x, y in 1/16 px; vx, vy px a second;
                                                                                  * c: 0 A's, 1 B's, 2 white; h 0: none */
static ln_piece_t ln_p[LN_PIECES] PLAT_POOL;
static uint32_t ln_next, ln_rnd = 0x2545F491u, ln_t, ln_foot_was;
static struct { int32_t key; uint32_t tag; float ph; } ln_v[2] = {{-1, 0u, 0.0f}, {-1, 0u, 0.0f}};   /* the main voice,
                                                                                * the layer: its loop last seen */
static uint32_t ln_t0[2];                /* each lane (A, B): when its loop last came round (0: not yet) */
static int32_t ln_rand(int32_t a, int32_t b)   /* a .. b - 1 */
{
    ln_rnd = ln_rnd * 1103515245u + 12345u;
    return a + (int32_t)((ln_rnd >> 16) % (uint32_t)(b - a));
}
static void ln_clear(void)
{
    uint32_t i;
    for (i = 0; i < LN_PIECES; i++)
        ln_p[i].h = 0u;
}
static uint32_t ln_live(void)
{
    uint32_t i, n = 0u;
    for (i = 0; i < LN_PIECES; i++)
        n += ln_p[i].h != 0u;
    return n;
}
static void ln_tick(uint32_t now)       /* gravity: each piece's fall since the last frame */
{
    uint32_t i, dt = ln_t && now - ln_t < 100u ? now - ln_t : 33u;
    ln_t = now;
    for (i = 0; i < LN_PIECES; i++) {
        ln_piece_t *p = &ln_p[i];
        if (!p->h)
            continue;
        p->vy = (int16_t)(p->vy + (int32_t)(640u * dt / 1000u));
        p->x = (int16_t)(p->x + p->vx * (int32_t)dt * 16 / 1000);
        p->y = (int16_t)(p->y + p->vy * (int32_t)dt * 16 / 1000);
        p->spin++;
        if (p->y / 16 > 240 || p->x / 16 < -10 || p->x / 16 > 250)
            p->h = 0u;                   /* out of the screen */
    }
}
static void ln_draw(int32_t y0)          /* the pieces, onto a strip whose top is screen row y0 */
{
    uint32_t i;
    for (i = 0; i < LN_PIECES; i++) {
        const ln_piece_t *p = &ln_p[i];
        int t = (p->spin >> 2) & 1;      /* (tumbling: on its side every few frames) */
        if (p->h)
            cv_rect(p->x / 16, p->y / 16 - y0, t ? p->h : p->w, t ? p->w : p->h,
                    p->c == 2u ? C_WHITE : p->c ? C_AMB : C_HI);
    }
}
static int ln_off(void)                  /* the split view over: its pieces gone, both loops forgotten; 1: some were
                                          * on the screen (the foot to draw again) */
{
    uint32_t n = ln_live();
    ln_clear();
    ln_v[0].key = ln_v[1].key = -1;
    return n != 0u;
}
static int ln_feet(void)                 /* the foot to draw again: a piece over it now, or one there last time */
{
    uint32_t i, on = 0u, was = ln_foot_was;
    for (i = 0; i < LN_PIECES; i++)
        if (ln_p[i].h && ln_p[i].y / 16 + 8 >= 186)
            on = 1u;
    ln_foot_was = on;
    return (int)(on | was);
}
/* the lanes' rows in the view: each lh tall, A's from 1, the steps' row under it, B's to the bottom */
static void ln_geom(int32_t *lh, int32_t *ay, int32_t *sy, int32_t *sh, int32_t *by)
{
    *lh = (kv_h - 18) / 2;
    *ay = 1;
    *sy = 1 + *lh + 3;
    *sh = kv_h >= 140 ? 6 : 4;
    *by = kv_h - 1 - *lh;
}
static void ln_spawn(int s, const uint8_t *pk, uint32_t m, int32_t top, int32_t lh)   /* a lane come round: pieces
                                                                                          * off its waveform's top */
{
    int32_t wy = lh >= 60 ? 21 : 15, wh = lh - wy - 3, cy = wy + wh / 2, k;
    for (k = 0; k < (int32_t)LN_PER; k++) {
        ln_piece_t *p = &ln_p[ln_next++ % LN_PIECES];
        int32_t bi = ln_rand(0, (int32_t)LN_BARS), v = pk[(uint32_t)bi * KW_N / LN_BARS], a;
        v = v > (int32_t)m ? (int32_t)m : v * (2 * (int32_t)m - v) / (int32_t)m;
        a = v * (wh / 2) / (int32_t)m;
        p->x = (int16_t)((15 + bi * 3) * 16);
        p->y = (int16_t)((kv_y + top + cy - a + ln_rand(0, a + 1)) * 16);
        p->vx = (int16_t)ln_rand(-55, 56);
        p->vy = (int16_t)ln_rand(-70, 25);   /* (a little pop up first, sometimes) */
        p->w = (uint8_t)ln_rand(3, 8);
        p->h = (uint8_t)ln_rand(3, 9);
        p->c = (uint8_t)(ln_rand(0, 100) < 22 ? 2 : s);
        p->spin = (uint8_t)ln_rand(0, 8);
    }
}
static const int8_t LN_SHK[6][2] = {{-4, 2}, {3, -3}, {-3, 2}, {2, -1}, {-1, 1}, {1, 0}};   /* the shake, 25 ms each */
static void ln_lane(int s, int32_t key, float lo, float w, float pos, int32_t top, int32_t lh, uint32_t now)
{
    const brk_break_t *b = brk_get_break();
    const uint8_t *pk = s ? key_lo : key_px;
    uint32_t m = duo_m[s], el = now - ln_t0[s], i;
    int32_t dx = 0, dy = 0, c = lh >= 60 ? 15 : 10, bs = lh >= 60 ? 15 : 12, wy = lh >= 60 ? 21 : 15,
            wh = lh - wy - 3, cy, half, r, x, lit = -1;
    uint16_t col = s ? C_AMB : C_HI;
    char t[24];
    if (ln_t0[s] && el < LN_SHAKE_MS) {   /* come round: shaken, A one way and B the other */
        dx = LN_SHK[el / 25u][0] * (s ? -1 : 1);
        dy = LN_SHK[el / 25u][1] * (s ? -1 : 1);
    }
    top += dy;
    for (r = 0; r < lh; r++) {           /* its block, the corners where the lanes meet cut on the diagonal */
        int32_t l = 4 + dx, rr = 236 + dx;
        if (!s && r > lh - c)
            rr -= r - (lh - c);
        if (s && r < c)
            l += c - r;
        cv_rect(l, top + r, rr - l, 1, C_BLOCK);
    }
    cv_rect(8 + dx, top + 3, bs, bs, ln_t0[s] && el < LN_FLASH_MS ? C_WHITE : col);   /* its badge */
    t[0] = s ? 'B' : 'A';
    t[1] = 0;
    cv_text(8 + dx + (bs - text_w(&FONT_T, t)) / 2, top + 3 + (bs - 12) / 2, &FONT_T, t, C_BLACK);
    t[0] = 0;
    text_cat(t, "KEY ");
    int_text(key + 1, t + 4);
    x = cv_text(8 + dx + bs + 5, top + (lh >= 60 ? 2 : 3), lh >= 60 ? &FONT_B : &FONT_T, t, col);
    cv_text(x + 5, top + (lh >= 60 ? 6 : 3), &FONT_T, break_name(s ? split_b_of(set.brk) : set.brk), C_GRAY);
    if (pos >= 0.0f && w > 0.0f) {      /* how far this time round: lit to there */
        float rel = pos - lo;
        if (rel < 0.0f)
            rel += (float)b->len;
        if (rel < w)
            lit = (int32_t)(rel / w * (float)LN_BARS);
    }
    cy = top + wy + wh / 2;
    half = wh / 2;
    for (i = 0; i < LN_BARS; i++) {      /* its waveform: the loudest of each bar's columns, eased (the quiet reads too) */
        uint32_t c0 = i * KW_N / LN_BARS, c1 = (i + 1u) * KW_N / LN_BARS, v = 0u, j;
        int32_t a;
        for (j = c0; j < c1 && j < KW_N; j++)
            if (pk[j] > v)
                v = pk[j];
        v = v > m ? m : v * (2u * m - v) / m;
        a = (int32_t)(v * (uint32_t)half / m);
        if (a < 1)
            a = 1;
        cv_rect(15 + dx + (int32_t)i * 3, cy - a, 2, 2 * a, (int32_t)i <= lit ? col : C_DIM);
    }
    if (lit >= 0)                        /* its playhead */
        cv_rect(15 + dx + lit * 3, top + wy - 2, 2, wh + 4, C_WHITE);
}
static void draw_duo_band(int focus, int a_key, const brk_status_t *st, uint32_t now, int32_t top)
{
    const brk_break_t *b = brk_get_break();
    int32_t key[2], lh, ay, sy, sh, by, s, k;
    float lo[2], w[2], pos[2];
    uint32_t sig;
    (void)focus;
    cv_begin(240, kv_h == 96 ? FX_BAND : 50u, C_BLACK);
    cv_oy = -top;
    /* the two windows, A's first: the engine's own (from the status), cached while they stay */
    key[a_key ? 0 : 1] = st->slice, pos[a_key ? 0 : 1] = st->pos;
    if (st->key == st->slice)            /* a key's loop: its window; the pattern's slice: the slice */
        lo[a_key ? 0 : 1] = st->key_lo, w[a_key ? 0 : 1] = st->key_w;
    else
        lo[a_key ? 0 : 1] = (float)b->slice[st->slice],
        w[a_key ? 0 : 1] = (float)((uint32_t)st->slice + 1u < b->nslices ? b->slice[st->slice + 1] : b->len) -
                           (float)b->slice[st->slice];
    key[a_key ? 1 : 0] = st->layer, lo[a_key ? 1 : 0] = st->layer_lo, w[a_key ? 1 : 0] = st->layer_w;
    pos[a_key ? 1 : 0] = st->layer_pos;
    for (s = 0; s < 2; s++)
        if (w[s] < 32.0f)
            key_window(b, key[s], &lo[s], &w[s]);
    sig = (uint32_t)lo[0] ^ (uint32_t)w[0] << 9 ^ (uint32_t)lo[1] << 5 ^ (uint32_t)w[1] << 14 ^ b->len << 3 ^
          (uint32_t)set.brk << 16 ^ (uint32_t)set.split_b << 24;
    if (!kv_duo || sig != key_px_sig) {
        key_px_sig = sig;
        kv_duo = 1u;
        duo_m[0] = duo_peaks(b, lo[0], w[0], key_px);
        duo_m[1] = duo_peaks(b, lo[1], w[1], key_lo);
    }
    ln_geom(&lh, &ay, &sy, &sh, &by);
    if (!top) {                          /* (once a frame, the first band): each loop come round, the pieces fall */
        int32_t v;
        for (v = 0; v < 2; v++) {        /* 0 the main voice (a key: its repeats; the pattern: its slice), 1 the layer */
            int32_t kk = v ? st->layer : st->slice;
            uint32_t tag = v ? 0u : st->key == st->slice ? (uint32_t)st->key_n : 0u;
            float ph = v ? st->layer_phase : st->key == st->slice ? st->key_phase : 0.0f;
            int side = (v == 0) == (a_key != 0) ? 0 : 1, round = kk != ln_v[v].key || tag != ln_v[v].tag ||
                       (v && ph + 0.25f < ln_v[v].ph);
            if (round) {                 /* come round: that lane shakes, pieces break off it */
                ln_t0[side] = now | 1u;
                ln_spawn(side, side ? key_lo : key_px, duo_m[side], side ? by : ay, lh);
            }
            ln_v[v].key = kk, ln_v[v].tag = tag, ln_v[v].ph = ph;
        }
        ln_tick(now);
    }
    ln_lane(0, key[0], lo[0], w[0], pos[0], ay, lh, now);
    ln_lane(1, key[1], lo[1], w[1], pos[1], by, lh, now);
    for (k = 0; k < 16; k++)             /* the bar's 16 steps, the one playing white */
        cv_rect(4 + k * 232 / 16, sy, 232 / 16 - 1, sh, st->playing && st->bar16 == k ? C_WHITE : C_LINE);
    ln_draw(kv_y);                       /* the pieces, over it all */
    cv_oy = 0;
    cv_blit(0, (uint32_t)(kv_y + top));
}

/* (drawn in bands: the canvas is 60 rows; under the waveform two of FX_BAND, the whole area three of 50) */
static void draw_key(int key, const brk_status_t *st, uint32_t now)
{
    int32_t full = key_full(), k, duo = duo_keys(st, brk_get_break());
    kv_y = full ? 44 : FX_Y;
    kv_h = full ? 148 : 96;
    for (k = 0; k < (full ? 3 : 2); k++) {
        if (duo)                         /* a slice of each break looping: the split view */
            draw_duo_band(key, duo == 1, st, now, full ? k * 50 : k * FX_BAND);
        else
            draw_key_band(key, st, now, full ? k * 50 : k * FX_BAND);
    }
}
