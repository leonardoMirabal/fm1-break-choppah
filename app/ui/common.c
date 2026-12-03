/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the UI's state, its text helpers, messages, tap tempo, the screen's colours and big text. (Part of
 * app.c's unity: included there in order.) */

/* the screen's maths: the engine's shared copies (brk_math.c), not an inline copy at every call (the flash is full) */
#define brk_exp2f brk_exp2f_c
#define brk_log2f brk_log2f_c

/* the pages (their numbers kept: the scenarios' "expect page"). PG_MC: MATHCORE on EDIT (ui/mc.c), where the drums'
 * design was; page 7 was the snare and hat's, gone with them (22 Nov 2026); since 1.7 it is HOME's LOOP */
enum { PG_HOME, PG_GEN, PG_FX, PG_GLOBAL, PG_MC, PG_MIX, PG_SEQ, PG_LOOP, PG_TAP, PG_ARP, PG_SPLIT, PG_FILL, NPAGES };
static const char *const PAD_NAME[BRK_NPADS] = {"R8", "R16", "R32", "REV", "GLT", "HLF", "STP", "GAT", "RND",
                                                "FLT", "DUB"};
static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;

#define TAPS 8u                          /* tap tempo: the last eight taps (seven intervals) average */
static struct {
    uint32_t keys, btn;
    uint8_t page, fx_focus;              /* fx_focus: the FX chain's slot the FX page tunes (0..3) */
    char msg[2][24];
    uint32_t msg_until;
    uint32_t taps[TAPS], ntaps;          /* tap tempo on SEL: the taps' times, how many in this run */
    uint32_t tap_t;                      /* SEL went down then: a tap if it comes up alone */
    uint8_t tap_pend, tap_combo;         /* SEL down as a tap; something else touched while it was held */
    uint32_t oct_t, oct_rep;             /* OCT- / OCT+ held: repeats that speed up */
    int32_t last_step, last_slice, last_layer;
    int8_t last_half;
    uint32_t last_pads, last_keys, last_hdr;
    uint32_t intro_t0;                   /* the start screen: when it began (0: over) */
    uint8_t intro, intro_drawn;          /* showing it; blocks drawn so far */
    uint8_t touched;                     /* a key, button or encoder moved since app_frame last looked */
    uint32_t panel_drawn;                /* the GLOBAL panel's, the MB COMP meter's last frame */
    int8_t pad_focus;                    /* the pad held last (its animation, K1-K4 tune it); -1 none */
    int8_t key_focus;                    /* the white key held that loops (its view, K1-K4 tune it); -1 none */
    uint8_t key_layer;                   /* K1-K4 on a key held: 0 its loop, 1 its slice's effect (FX flips) */
    uint8_t key_turned;                  /* a knob turned while it is held: its view at once */
    uint32_t key_since;                  /* when it was pressed */
    int16_t shown;                       /* the strip shows: -1 the blocks, 0..10 a pad, 100 + k white key k */
    uint8_t gpage;                       /* the GLOBAL page's part: 0 MIDI and Bluetooth, 1 pitch, 2 channel */
    uint8_t mpage;                       /* the MIXER's part: 0 LEVELS (break, fills, loops, shots, FX), 1 ROUTE, 2 GROOVE */
    uint8_t rt_row;                      /* ROUTE's row: BREAK, FILLS, LOOPS, SHOTS, MASTER (PRD 8.5) */
    uint8_t seq_lane, seq_step;          /* the SEQ page: the lane (SL_*) and the break step (0..31) it edits */
    uint8_t fill_sel;                   /* the FILL page: the fill shown (its place in the catalogue) */
    uint8_t shot_pen, shot_half;         /* its SHOTS lane: the event the keys put (BRK_EV_* - 1), the half shown */
    uint8_t rec;                         /* REC: white keys and MIDI notes write into the pattern as it plays */
    uint8_t help;                        /* SEL pressed alone: the SEL combinations on the strip, until the next press */
    uint8_t guide, guide_step, guide_fx_phase; /* the interactive first-performance walkthrough */
    uint8_t guide_page, guide_mc_part, guide_seq_lane, guide_has_pack;
    uint8_t guide_mc_scene, guide_mc_lane, guide_seq_step, guide_key_layer, guide_arp_kind;
    int8_t guide_key_focus, guide_pad_focus;
    uint32_t guide_hold_t;                 /* how long the tutorial's loop key has been held */
    uint32_t help_t, tap_last;           /* when the card opened; the last tap (TAP's flash) */
    uint8_t drawn_page;                  /* the page last drawn (TAP takes the whole screen: leaving it redraws all) */
    uint32_t idle_t;                     /* the last key, button or knob touched (the demo: demo.c) */
    uint32_t lobo_t;                     /* RESET ALL done: the lobotomy screen, since then (0: not showing) */
    uint8_t home_hold, home_combo;       /* HOME held on its page (up alone: its other part); PLAY pressed meanwhile */
    uint8_t fx_hold, fx_turned;          /* FX held on the FX page (up alone: the next slot); a knob turned meanwhile */
    uint8_t fx_page;                     /* the focused slot's part: MAIN, MORE, MOD (an MB COMP: MBP_*) */
    uint8_t fx_chain;                    /* the FX page's cursor on CHAIN (K1-K4: the slots' mixes), above slot 1 */
    float mb_hold[3];                    /* its bands' reduction peaks held (dB), and since when */
    uint32_t mb_hold_t[3];
    uint32_t reset_t;                    /* GLOBAL's RESET ALL: when it was first turned (it asks twice) */
    uint32_t mix_drawn;                  /* its faders' meters: when last drawn */
    int16_t meter_x;                     /* the header's level meter: where (0: not shown now, a message is) */
    int8_t last_batt;                    /* the battery's level as drawn (-1: not read yet) */
    uint32_t meter_drawn;
    uint32_t pad_since, fx_drawn;        /* when it was pressed; the animation's last frame */
    float reel;                          /* the tape stop's reels, turns */
    uint8_t redraw;                      /* RG_* bits: the regions to draw again */
} ui;
/* the white keys play slices (or, on SEQ and MATHCORE's LANE, steps; on TAP, taps) */
static void page_say(void);              /* the header: the page's button and part, as its tabs (main.c) */
static int mc_lane_page(void);           /* (ui/mc.c) */
static int slices_page(void) { return ui.page != PG_SEQ && ui.page != PG_TAP && !mc_lane_page(); }
static int home_page(void) { return ui.page == PG_HOME || ui.page == PG_GEN || ui.page == PG_SPLIT || ui.page == PG_LOOP ||
                         ui.page == PG_FILL; }
enum { RG_HEAD = 1, RG_WAVE = 2, RG_BLOCKS = 4, RG_FOOT = 8, RG_ALL = 15, RG_FX = 16 };
/* Edit recovery declarations: implementations live in seq.c, which is included after FX and the shared pages. */
enum { UNDO_RANDOM = 1, UNDO_CLEAR = 2, UNDO_LANE = 16, UNDO_STEP = 32,
       UNDO_MC_EDIT = 48, UNDO_FX_EDIT = 49, UNDO_LANE_TOGGLE = 64 };
enum { SNAP_PATTERN = 1, SNAP_SCENE, SNAP_LANE, SNAP_MACRO, SNAP_FX, SNAP_MAP };
static void undo_mark(uint32_t what);
static void undo_mark_target(uint32_t what, uint8_t kind, uint8_t index, const void *src, uint32_t size);
static void undo_mark_fx(uint32_t what, uint32_t slot);
static int ab_swap_target(uint8_t kind, uint8_t index, void *target, uint32_t size);
/* the recorder's stand-ins for the engine's calls (ui/rec.c): the call, and with a take recording, its event */
static void rc_key(int s, int down);
static void rc_pad(int i, int down);
static void rc_ly_hit(uint32_t i, int down);
static void rc_ly_want(uint32_t i, int on, uint32_t q);
static void rc_half(int h);
static void rc_jog(int32_t d);
static void rc_mc_jump(int s, uint32_t q);
static void rc_mc_start(int s);
static void rc_role(uint32_t r);
static int ab_swap_fx(uint32_t slot);
static void ab_invalidate(void);


/* Shared CHOPPAH waveform renderer. The peak is the silhouette; the measured low / mid / high envelopes are
 * layered inside it. What sounds glows from amber at the rim to the amber lifted at the core (never whitened: no
 * cream); what does not play is grey for contrast. A pack's theme recolours the palette. mode: WV_LIT what sounds,
 * WV_DIM / WV_GRAY the rest (grey), WV_INK dark on a lit block (C_BLOCK_HI). */
#define WV_LIT 0
#define WV_DIM 1
#define WV_INK 2
#define WV_GRAY 3                            /* the top waveform's rest: the neutrals, as it always was */
static uint16_t rgb_mix(uint16_t a, uint16_t b, uint32_t t)   /* RGB565: a to b, t of 256 */
{
    uint32_t r = ((a >> 11) * (256u - t) + (b >> 11) * t) >> 8;
    uint32_t g = (((a >> 5) & 63u) * (256u - t) + ((b >> 5) & 63u) * t) >> 8;
    uint32_t bl = ((a & 31u) * (256u - t) + (b & 31u) * t) >> 8;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}
/* RGB565 c brighter: each channel times t of 256 (t > 256), clipped: the hue kept, unlike a mix with white */
static uint16_t rgb_lift(uint16_t c, uint32_t t)
{
    uint32_t r = (c >> 11) * t >> 8, g = ((c >> 5) & 63u) * t >> 8, b = (c & 31u) * t >> 8;
    return (uint16_t)(((r > 31u ? 31u : r) << 11) | ((g > 63u ? 63u : g) << 5) | (b > 31u ? 31u : b));
}
static uint16_t wv_c[4][5], wv_key[4];   /* the shades (rim, low, mid, high, core) of each mode, for these colours */
static void wave_shades(void)
{
    uint16_t bg = C_BLACK, a = C_AMB, h = C_HI, k = th_block_hi;   /* (th_block_hi: C_BLOCK_HI, defined below) */
    uint32_t i;
    wv_c[WV_GRAY][0] = wv_c[WV_GRAY][1] = C_LINE;   /* (the neutrals: a theme may change them alone) */
    wv_c[WV_GRAY][2] = C_DIM;
    wv_c[WV_GRAY][3] = wv_c[WV_GRAY][4] = C_GRAY;
    for (i = 0; i < 5u; i++)                  /* effect animations: neutral shades where sound is inactive */
        wv_c[WV_DIM][i] = wv_c[WV_GRAY][i];
    if (wv_key[0] == bg && wv_key[1] == a && wv_key[2] == h && wv_key[3] == k && (wv_c[0][4] | wv_c[0][2]))
        return;
    wv_key[0] = bg; wv_key[1] = a; wv_key[2] = h; wv_key[3] = k;
    wv_c[WV_LIT][0] = h;                      /* what sounds: the brand amber at the rim, brighter inwards */
    wv_c[WV_LIT][1] = h;
    wv_c[WV_LIT][2] = rgb_lift(h, 288u);
    wv_c[WV_LIT][3] = rgb_lift(h, 320u);
    wv_c[WV_LIT][4] = rgb_lift(h, 352u);      /* the core: the amber lifted, not whitened (no cream) */
    wv_c[WV_INK][0] = rgb_mix(k, bg, 90u);
    wv_c[WV_INK][1] = rgb_mix(k, bg, 140u);
    wv_c[WV_INK][2] = rgb_mix(k, bg, 180u);
    wv_c[WV_INK][3] = rgb_mix(k, bg, 210u);
    wv_c[WV_INK][4] = rgb_mix(k, bg, 235u);
}
static uint16_t wave_tint(uint16_t c, int mode, uint32_t orange)
{
    return mode == WV_LIT && orange ? rgb_mix(c, C_AMB, orange) : c;
}
static void wave_draw_col_tint(int32_t x, int32_t cy, int32_t scale, uint32_t peak,
                               uint32_t low, uint32_t mid, uint32_t high, uint32_t maxv, int mode, uint32_t orange)
{
    const uint16_t *c;
    int32_t p, l, m, h, body;
    if (!maxv) return;
    wave_shades();
    c = wv_c[mode == WV_INK || mode == WV_GRAY ? mode : mode ? WV_DIM : WV_LIT];
    p = (int32_t)(peak * (uint32_t)scale / maxv);
    l = (int32_t)(low * (uint32_t)scale / maxv);
    m = (int32_t)(mid * (uint32_t)scale / maxv);
    h = (int32_t)(high * (uint32_t)scale / maxv);
    if (l > p) p = l;                    /* a band never pokes out of the silhouette */
    if (m > p) p = m;
    if (h > p) p = h;
    if (p < 1 && (low || mid || high || peak)) p = 1;
    if (p <= 0) return;
    cv_rect(x, cy - p, 1, 2 * p + 1, wave_tint(c[0], mode, orange));
    body = p - 1 - p / 5;                /* inside the rim: the column's own body, the sound's energy */
    if (l > body) l = body;
    if (m > body) m = body;
    if (h > body) h = body;
    if (body > 0) cv_rect(x, cy - body, 1, 2 * body + 1, wave_tint(c[1], mode, orange));
    if (l > 0) cv_rect(x, cy - l, 1, 2 * l + 1, wave_tint(c[2], mode, orange));
    if (m > 0) cv_rect(x, cy - m, 1, 2 * m + 1, wave_tint(c[3], mode, orange));
    if (h > 0) cv_rect(x, cy - h, 1, 2 * h + 1, wave_tint(c[4], mode, orange));
}
static void wave_draw_col(int32_t x, int32_t cy, int32_t scale, uint32_t peak,
                          uint32_t low, uint32_t mid, uint32_t high, uint32_t maxv, int mode)
{
    wave_draw_col_tint(x, cy, scale, peak, low, mid, high, maxv, mode, 0u);
}

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static uint32_t text_len(const char *t)
{
    uint32_t n = 0;
    while (t[n])
        n++;
    return n;
}

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void tenths_text(int32_t v, char *b)   /* 1700 -> "170.0" */
{
    char t[12];
    int_text(v / 10, b);
    t[0] = '.';
    t[1] = (char)('0' + (v < 0 ? -v : v) % 10);
    t[2] = 0;
    text_cat(b, t);
}

static uint32_t say_keep;                 /* the next app_say is a warning (app_warn) */
void app_say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw |= 1u;               /* RG_HEAD: the message */
    if (ann_on() && a && a[0]) {   /* and to a screen reader: a run (a knob turning) said once it settles */
        char t[48];
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        if (say_keep)              /* a warning: at once, heard whole */
            ann_say(t, 0, ANN_NOW | ANN_KEEP);
        else
            ann_later(t, ANN_NOW, 120u, plat_ms());
    }
    say_keep = 0u;
}
static void app_warn(const char *a, const char *b)   /* a warning: heard whole (ANN_KEEP) */
{
    say_keep = ANN_KEEP;
    app_say(a, b);
}

static void say_int(const char *what, int32_t v, const char *unit)
{
    char t[24];
    int_text(v, t);
    text_cat(t, unit);
    app_say(what, t);
}

static float knob_f(float v, int32_t d, float step, float lo, float hi)
{
    v += (float)d * step;
    return v < lo ? lo : v > hi ? hi : v;
}

/* tap tempo (PRD A-38): SEL tapped in time, on any page. The tempo follows from the second tap on, the mean of the
 * last eight taps; a pause of 2 s starts a new run, and a tap far off the run's pace (under 0.7 or over 1.4 of it)
 * starts one from the tap before. A SEL that is part of a combination (SEL + ALGORITHM, + EDIT, + a knob ...) is no
 * tap: the tap counts when SEL comes up alone, at the time it went down */
static void tap_tempo(uint32_t t)
{
    char a[12], v[16];
    uint32_t n, span;
    if (ui.ntaps && t - ui.taps[(ui.ntaps - 1u) % TAPS] > 2000u)
        ui.ntaps = 0u;                   /* a pause starts a new run */
    if (ui.ntaps >= 3u) {                /* far off the run's pace: a new run from the last tap */
        uint32_t last = ui.taps[(ui.ntaps - 1u) % TAPS], m = ui.ntaps < TAPS ? ui.ntaps : TAPS;
        uint32_t avg = (last - ui.taps[(ui.ntaps - m) % TAPS]) / (m - 1u), iv = t - last;
        if (iv * 10u < avg * 7u || iv * 10u > avg * 14u) {
            ui.taps[0] = last;
            ui.ntaps = 1u;
        }
    }
    ui.taps[ui.ntaps % TAPS] = t;
    ui.ntaps++;
    ui.tap_last = t | 1u;
    ui.redraw |= 4u;                     /* (RG_BLOCKS: the TAP page) */
    a[0] = 0;
    text_cat(a, "TAP ");
    int_text((int32_t)(ui.ntaps < 99u ? ui.ntaps : 99u), a + 4);
    if (ui.ntaps < 2u) {
        app_say(a, "AGAIN IN TIME");
        return;
    }
    n = ui.ntaps < TAPS ? ui.ntaps : TAPS;
    span = t - ui.taps[(ui.ntaps - n) % TAPS];
    if (!span)
        return;
    n = (n - 1u) * 600000u / span;       /* BPM x 10 */
    set.tempo_x10 = (uint16_t)(n < 400u ? 400u : n > 3000u ? 3000u : n);
    changed();
    tenths_text(set.tempo_x10, v);
    text_cat(v, " BPM");
    app_say(a, v);
}

/* ------------------------------------------------------------- the FX chain --- */

static void hz_text(float hz, char *t)   /* 340 -> "340HZ", 1234 -> "1.2K" */
{
    t[0] = 0;
    if (hz >= 1000.0f) {
        tenths_text((int32_t)(hz / 100.0f + 0.5f), t);
        text_cat(t, "K");
    } else {
        int_text((int32_t)(hz + 0.5f), t);
        text_cat(t, "HZ");
    }
}

static void hundredths_text(float v, char *t)   /* 0.25 -> "0.25" (0..99.99) */
{
    int32_t c = (int32_t)(v * 100.0f + 0.5f);
    char d[4];
    int_text(c / 100, t);
    text_cat(t, ".");
    d[0] = (char)('0' + c / 10 % 10);
    d[1] = (char)('0' + c % 10);
    d[2] = 0;
    text_cat(t, d);
}

static void pct_text(float v, char *t)   /* 0.42 -> "42%" */
{
    int_text((int32_t)(v * 100.0f + (v < 0.0f ? -0.5f : 0.5f)), t);
    text_cat(t, "%");
}
static void signed_tenths(float v, const char *unit, char *t)   /* -1.5 -> "-1.5ST" */
{
    int32_t x = (int32_t)(v * 10.0f + (v < 0.0f ? -0.5f : 0.5f));
    t[0] = x > 0 ? '+' : 0;
    t[1] = 0;
    tenths_text(x, t + (x > 0));
    if (x < 0 && x > -10) {              /* tenths_text drops the sign of -0.x */
        t[0] = '-';
        tenths_text(-x, t + 1);
    }
    text_cat(t, unit);
}
static void times_text(float v, char *t) /* 0.5 -> "x0.50" */
{
    int32_t x = (int32_t)(v * 100.0f + 0.5f);
    char d[8];
    t[0] = 'x';
    int_text(x / 100, t + 1);
    text_cat(t, ".");
    d[0] = (char)('0' + x / 10 % 10);
    d[1] = (char)('0' + x % 10);
    d[2] = 0;
    text_cat(t, d);
}

/* ------------------------------------------------------------- start screen --- */
#define C_BLOCK th_block                 /* a slice block's ground (RGB(24, 24, 30); a pack's theme: its panel) */
#define C_BLOCK_HI th_block_hi           /* the block sounding (RGB(255, 184, 70); a pack's theme: its wave) */

/* big text: a font at twice its size, each of its pixels a 2 x 2 block (blended as cv_text blends). It stands in for
 * a 31-pixel font: that one costs 20 KB of flash, which Bluetooth audio needed */
static int32_t text2_w(const felucca_font_t *f, const char *s) { return 2 * text_w(f, s); }
static int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n);
static int32_t cv_text2(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    return cv_textn(x, y, f, s, c, 2u);
}
/* a font at n times its size (TAP's tempo: 3) */
static int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n)
{
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t a = gd[gy * bpr + gx / 2u], k;
                a = (gx & 1u) ? (a & 15u) : (a >> 4);
                if (!a)
                    continue;
                for (k = 0; k < n * n; k++) {
                    int32_t px = x + (int32_t)n * ((int32_t)gx - f->pad) + (int32_t)(k % n),
                            py = y + (int32_t)n * (int32_t)gy + (int32_t)(k / n) + cv_oy;
                    uint32_t at, bg;
                    if ((uint32_t)px >= cv_w || py < cv_y0 || py >= cv_y1)
                        continue;
                    at = (uint32_t)py * cv_w + (uint32_t)px;
                    bg = swap16(cv_px[at]);
                    cv_px[at] = swap16((((r * a + (bg >> 11) * (15u - a)) / 15u) << 11) |
                                       (((g * a + ((bg >> 5) & 63u) * (15u - a)) / 15u) << 5) |
                                       ((b * a + (bg & 31u) * (15u - a)) / 15u));
                }
            }
        x += (int32_t)n * f->adv[gi];
    }
    return x;
}
