/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the recorder (docs/PRD.md 8.4, 2 Dec 2026). REC armed and PLAY: everything played is recorded into the
 * pattern, as it plays, and the take runs on into the next pattern when one ends; PLAY plays it back as it was played.
 * (Part of app.c's unity: included after ui/mc.c.)
 *
 * What is recorded: what the UI asks of the engine, where it asks it (the rc_* calls below stand in for brk_key,
 * brk_pad, brk_ly_hit, brk_ly_want, brk_half, brk_jog, brk_mc_jump, brk_mc_start, brk_role_hit, a fill), the ARP keys'
 * effects held and latched, and every change to the settings that are the sound (a knob turned: the FX chain, the pads,
 * a slice's loop and effect, the gate, the tempo, the break, the split ...: rc_musical), as the bytes that changed. A
 * take's first pattern begins with how the FM-1 was set (its STATE: each of those bytes that isn't the factory's, the
 * loops on, the half latched, the effect keys latched), so a take plays back the same whatever was changed since.
 *
 * When: each event at its tick in its pattern (the 16th's 1/120, RC_TPS: the transport's 16ths, swung as they play),
 * read from the engine's own clock (brk_status steps and phase) where the UI acted. The engine takes a key, a pad, a
 * knob at its next audio block whatever the timing, so an event played back at its tick lands on the block it landed on
 * when it was played. QUANT moves each hit (a key, a pad, a shot down; its release with it) that much of the way to its
 * 16th as it plays: the recording keeps the times.
 *
 * Playing back a take puts the user's own settings aside (rc_shadow) and gives them back at STOP. */

static settings_t rc_shadow PLAT_POOL;   /* recording: the settings as last recorded (the diff's base); playing back:
                                          * the user's own, given back at STOP */
static struct {
    uint8_t on;                          /* a take is being recorded */
    uint8_t first;                       /* its first pattern */
    uint8_t full;                        /* it ran out of room */
    uint8_t tick2;                       /* (the settings looked at every other frame: 30 a second) */
    uint16_t keys, pads, shots, pfx;     /* recorded down, not yet up (let go at the take's end) */
    uint8_t back;                        /* a take ended: STOP goes back to its first pattern (RC_SELF none) */
} rc = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, RC_SELF};
static uint16_t rc_chroma_keys;
static uint8_t rc_chroma_shot[16], rc_chroma_note[16];
static struct {
    uint8_t run;                         /* the transport is running (the pattern clock below is valid) */
    uint8_t on;                          /* the pattern playing is a recording, being played back */
    uint8_t aside;                       /* the user's settings are in rc_shadow (back at STOP) */
    uint8_t take;                        /* the take whose STATE is in force (its first pattern), RC_SELF none */
    uint32_t t0;                         /* the pattern's start, in ticks of the transport */
    int32_t last;                        /* the transport's tick when last looked */
    uint16_t i;                          /* the next event (of the pattern's) */
    uint16_t keys, pads, shots, chromatic; /* held by the playback */
    uint8_t chromatic_shot[16], chromatic_note[16];
    int16_t dq[16 + NPFX + 16];          /* the QUANT's shift of each key's, pad's, shot's last down (its up follows) */
    uint8_t apply, brk;                  /* settings written this pass: apply them; the break or the split changed */
    uint8_t pre;                         /* PLAY put the take's state in place already (rc_play_pressed) */
} rp;

static int32_t rc_tick(const brk_status_t *st)   /* the transport's tick, -1 stopped */
{
    if (!st->playing || !st->steps)
        return -1;
    return (int32_t)((st->steps - 1u) * RC_TPS) + (int32_t)(st->phase * (float)RC_TPS);
}
static uint32_t rc_break_bars(void)
{
    const brk_break_t *b = brk_get_break();
    uint32_t n = b && b->bars ? b->bars : 2u;
    return n > RC_BARS_MAX ? RC_BARS_MAX : n;
}
static uint32_t pat_bars(uint32_t p)     /* how long pattern p plays: its recording's, else the break's */
{
    return pats.p[p % NPAT].bars ? pats.p[p % NPAT].bars : rc_break_bars();
}
static uint32_t pat_ticks(uint32_t p) { return pat_bars(p) * 16u * RC_TPS; }

/* the settings that are the sound (the rest is the FM-1's: MIDI, Bluetooth, the clock, the voices, which pattern) */
#define RC_OFF(f) ((uint32_t)offsetof(settings_t, f))
static int rc_musical(uint32_t o)
{
    static const uint16_t X[][2] = {
        {0u, 4u}, {RC_OFF(clk_in), RC_OFF(midi_to) + 1u}, {RC_OFF(pattern), RC_OFF(click)}, {RC_OFF(rsv), RC_OFF(rsv) + 1u},
        {RC_OFF(midi_ch), RC_OFF(split)}, {RC_OFF(ly_lv), RC_OFF(ly_sv) + 1u}};
    uint32_t k;
    for (k = 0; k < sizeof X / sizeof X[0]; k++)
        if (o >= X[k][0] && o < X[k][1])
            return 0;
    if (o >= RC_OFF(tempo_x10) && o < RC_OFF(tempo_x10) + 2u && ext_active())
        return 0;                        /* (an outside clock's tempo isn't played) */
    return 1;
}
static int rc_breakish(uint32_t o)       /* the break or the split: brought in by break_ask */
{
    return o == RC_OFF(brk) || (o >= RC_OFF(split) && o <= RC_OFF(split_bars)) ||
           (o >= RC_OFF(split_mode) && o < RC_OFF(split_rsv));
}

/* --- the events of a pattern: cut out, appended, put in, taken out (the table's first / n follow) --- */
static void rc_cut(uint32_t p)           /* pattern p's events gone (the rest close up) */
{
    pat_t *q = &pats.p[p];
    uint32_t i, a = q->first, n = q->n;
    if (!n) {
        q->first = (uint16_t)pats.nev;
        return;
    }
    for (i = a; i + n < pats.nev; i++)
        rc_ev[i] = rc_ev[i + n];
    pats.nev -= n;
    for (i = 0; i < NPAT; i++)
        if (pats.p[i].first > a)
            pats.p[i].first = (uint16_t)(pats.p[i].first - n);
    q->n = 0u;
    q->first = (uint16_t)pats.nev;
    rc_dirty = 1u;
}
static int rc_insert(uint32_t p, uint32_t at, rc_ev_t e)   /* event e at index at of pattern p (0 .. n): 0 full */
{
    pat_t *q = &pats.p[p];
    uint32_t i, k = q->first + at;
    if (pats.nev >= RC_SLOTS)
        return 0;
    for (i = pats.nev; i > k; i--)
        rc_ev[i] = rc_ev[i - 1u];
    rc_ev[k] = e;
    pats.nev++;
    for (i = 0; i < NPAT; i++)
        if (i != p && pats.p[i].first >= k && pats.p[i].n)
            pats.p[i].first++;
    q->n++;
    rc_dirty = 1u;
    return 1;
}
static void rc_remove(uint32_t p, uint32_t at, uint32_t n)   /* n events from index at of pattern p */
{
    pat_t *q = &pats.p[p];
    uint32_t i, k = q->first + at;
    for (i = k; i + n < pats.nev; i++)
        rc_ev[i] = rc_ev[i + n];
    pats.nev -= n;
    for (i = 0; i < NPAT; i++)
        if (i != p && pats.p[i].first > k)
            pats.p[i].first = (uint16_t)(pats.p[i].first - n);
    q->n = (uint16_t)(q->n - n);
    rc_dirty = 1u;
}

/* --- recording --- */
static void rc_end(void);
static void rc_put_at(uint32_t t, uint32_t op, uint32_t a)   /* into the pattern recorded (always the last events) */
{
    pat_t *q = &pats.p[set.pattern % NPAT];
    if (pats.nev >= RC_SLOTS) {
        if (!rc.full) {
            rc.full = 1u;
            app_warn("RECORDING FULL", "TAKE ENDED");
            rc_end();
        }
        return;
    }
    rc_ev[pats.nev].t = (uint16_t)t;
    rc_ev[pats.nev].op = (uint8_t)op;
    rc_ev[pats.nev].a = (uint8_t)a;
    pats.nev++;
    q->n++;
    rc_dirty = 1u;
}
static uint32_t rc_t_now(void)           /* the tick in the pattern recorded */
{
    brk_status_t st;
    int32_t t;
    brk_status(&st);
    t = rc_tick(&st) - (int32_t)rp.t0;
    return t < 0 ? 0u : (uint32_t)t >= pat_ticks(set.pattern) ? pat_ticks(set.pattern) - 1u : (uint32_t)t;
}
static void rc_put(uint32_t op, uint32_t a)
{
    if (rc.on)
        rc_put_at(rc_t_now(), op, a);
}
static void rc_set(uint32_t t, uint32_t o, const uint8_t *now, const uint8_t *was)   /* a 4-byte word at o changed */
{
    uint32_t k, n = 0u, b = 0u;
    for (k = 0; k < 4u && o + k < sizeof(settings_t); k++)
        if (now[o + k] != was[o + k] && rc_musical(o + k)) {
            n++;
            b = k;
        }
    if (!n)
        return;
    if (n == 1u) {                       /* one byte: SET8 and its value */
        rc_put_at(t, RC_SET8 | ((o + b) >> 8 & 15u), (o + b) & 255u);
        rc_put_at(now[o + b], RC_CONT, 0u);
    } else {                             /* the word: SET32 and two halves */
        rc_put_at(t, RC_SET32 | (o >> 8 & 15u), o & 255u);
        rc_put_at((uint32_t)now[o] | (uint32_t)now[o + 1u] << 8, RC_CONT, 0u);
        rc_put_at((uint32_t)now[o + 2u] | (uint32_t)now[o + 3u] << 8, RC_CONT, 0u);
    }
}
static void rc_diff(uint32_t t)          /* every changed word of the sound's settings, into the take */
{
    const uint8_t *now = (const uint8_t *)&set;
    uint8_t *was = (uint8_t *)&rc_shadow;
    uint32_t o, k;
    for (o = 0; o < sizeof(settings_t); o += 4u) {
        if (now[o] == was[o] && now[o + 1u] == was[o + 1u] && now[o + 2u] == was[o + 2u] && now[o + 3u] == was[o + 3u])
            continue;
        rc_set(t, o, now, was);
        for (k = 0; k < 4u; k++)
            was[o + k] = now[o + k];
    }
}
static void rc_open(uint32_t p)          /* pattern p recorded into from its start: its events cut, at the end */
{
    pat_t *q = &pats.p[p % NPAT];
    rc_cut(p % NPAT);
    q->bars = (uint8_t)rc_break_bars();
    q->next = RC_SELF;
    q->flags = 0u;
    q->quant = 0u;
}
static void rc_begin(uint32_t p)         /* a take from pattern p's start (the transport there now) */
{
    uint32_t i;
    brk_ly_status_t ls;
    rc.on = 1u;
    rc.back = RC_SELF;
    rc.first = (uint8_t)p;
    rc.full = 0u;
    rc.keys = rc.pads = rc.shots = rc.pfx = 0u;
    rp.on = rp.aside = 0u;               /* (what plays now is what the take keeps) */
    rp.take = (uint8_t)p;
    rc_open(p);
    pats.p[p].flags = PF_TAKE;
    /* its STATE: the sound's settings that aren't the factory's (the factory's in set for a moment) */
    rc_shadow = set;
    settings_defaults();
    {
        settings_t mine = rc_shadow;     /* (rc_set compares now (yours) against was (the factory's)) */
        rc_shadow = set;
        set = mine;
    }
    rc_diff(0u);                         /* (rc_shadow becomes yours as it goes) */
    brk_ly_status(&ls);
    for (i = 0; i < BRK_LY_LOOPS; i++)   /* the loops on, the half latched, the effect keys latched */
        if (ls.on >> i & 1u)
            rc_put_at(0u, RC_LOOP, i | 1u << 2);
    if (brk_get_half() >= 0)
        rc_put_at(0u, RC_HALF, (uint32_t)(brk_get_half() + 1));
    for (i = 0; i < NPFX; i++)
        if (pfx_latched >> i & 1u)
            rc_put_at(0u, RC_PFX, i | 1u << 5);
    rc.pfx = 0u;
    ui.redraw |= RG_HEAD;
    app_say("REC", "RECORDING");
}
static void rc_let_go(uint32_t t)        /* what the take holds down, let go (its end) */
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        if (rc.keys >> i & 1u)
            rc_put_at(t, RC_KEY_UP, i);
        if (rc_chroma_keys >> i & 1u) { rc_put_at(t, RC_CHROM_UP, (rc_chroma_shot[i] & 15u) | (i << 4)); brk_ly_note(rc_chroma_shot[i], rc_chroma_note[i], 0); rc_chroma_keys &= (uint16_t)~(1u << i); }
        if (rc.shots >> i & 1u)
            rc_put_at(t, RC_SHOT_UP, i);
    }
    for (i = 0; i < NPFX; i++) {
        if (rc.pads >> i & 1u)
            rc_put_at(t, RC_PAD_UP, i);
        if (rc.pfx >> i & 1u)
            rc_put_at(t, RC_PFX, i | (uint32_t)(pfx_latched >> i & 1u) << 5);
    }
    rc.keys = rc.pads = rc.shots = rc.pfx = 0u;
}
static void rc_end(void)                 /* the take ends: it plays round from its first pattern */
{
    if (!rc.on)
        return;
    rc_let_go(rc_t_now());
    rc.on = 0u;
    rc.back = rc.first;
    pats.p[set.pattern % NPAT].next = rc.first;
    ui.rec = 0u;
    set_dirty = 1u;
    ui.redraw |= RG_ALL;
    app_say("REC", "TAKE KEPT");
}

/* the stand-ins for the engine's calls: the call, and with a take recording, its event */
static void rc_key(int s, int down)
{
    uint32_t shot; uint8_t note;
    uint16_t bit = s >= 0 && s < 16 ? (uint16_t)(1u << s) : 0u;
    int chromatic = 0;
    if (!down && bit && (rc_chroma_keys & bit)) {
        shot = rc_chroma_shot[s]; note = rc_chroma_note[s];
        brk_ly_note(shot, note, 0);
        rc_chroma_keys &= (uint16_t)~bit;
        chromatic = 1;
        if (rc.on) rc_put(RC_CHROM_UP, (shot & 15u) | ((uint32_t)s << 4));
    } else if (s >= 0 && s < 16 && arp_chromatic_note((uint32_t)s, &shot, &note)) {
        if (down) {
            brk_ly_note(shot, note, 1); rc_chroma_shot[s] = (uint8_t)shot; rc_chroma_note[s] = note; rc_chroma_keys |= bit;
            if (rc.on) rc_put(RC_CHROM_DN, (shot & 15u) | ((uint32_t)s << 4));
        }
        chromatic = 1;
    } else brk_key(s, down);
    if (rc.on && s >= 0 && s < 16 && !chromatic) {
        rc_put(down ? RC_KEY_DN : RC_KEY_UP, (uint32_t)s);
        rc.keys = (uint16_t)(down ? rc.keys | 1u << s : rc.keys & ~(1u << s));
    }
}
static void rc_pad(int i, int down)
{
    brk_pad(i, down);
    if (rc.on && i >= 0 && i < (int)NPFX) {
        rc_put(down ? RC_PAD_DN : RC_PAD_UP, (uint32_t)i);
        rc.pads = (uint16_t)(down ? rc.pads | 1u << i : rc.pads & ~(1u << i));
    }
}
static void rc_ly_hit(uint32_t i, int down)
{
    brk_ly_hit(i, down);
    if (rc.on && i < 16u) {
        rc_put(down ? RC_SHOT_DN : RC_SHOT_UP, i);
        rc.shots = (uint16_t)(down ? rc.shots | 1u << i : rc.shots & ~(1u << i));
    }
}
static void rc_ly_want(uint32_t i, int on, uint32_t q)
{
    brk_ly_want(i, on, q);
    rc_put(RC_LOOP, (i & 3u) | (uint32_t)!!on << 2 | (q & 3u) << 3);
}
static void rc_half(int h) { brk_half(h); rc_put(RC_HALF, (uint32_t)(h + 1)); }
static void rc_jog(int32_t d) { brk_jog(d); rc_put(RC_JOG, (uint32_t)(uint8_t)(int8_t)clamp(d, -127, 127)); }
static void rc_mc_jump(int s, uint32_t q) { brk_mc_jump(s, q); rc_put(RC_MC_JUMP, (uint32_t)(s + 1) | (q == 4u ? 0x80u : 0u)); }
static void rc_mc_start(int s) { brk_mc_start(s); rc_put(RC_MC_START, (uint32_t)(s + 1)); }
static void rc_role(uint32_t r) { brk_role_hit(r); rc_put(RC_ROLE, r); }

/* --- playing back --- */
static void rp_release(void)             /* what the playback holds, let go */
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        if (rp.keys >> i & 1u)
            brk_key((int)i, 0);
        if (rp.shots >> i & 1u)
            brk_ly_hit(i, 0);
        if (rp.chromatic >> i & 1u)
            brk_ly_note(rp.chromatic_shot[i], rp.chromatic_note[i], 0);
    }
    for (i = 0; i < NPFX; i++)
        if (rp.pads >> i & 1u)
            brk_pad((int)i, 0);
    rp.keys = rp.pads = rp.shots = rp.chromatic = 0u;
}
static int rc_hit_slot(uint32_t op, uint32_t a)   /* the QUANT's slot of a hit (down or up), -1 not a hit */
{
    if (op == RC_KEY_DN || op == RC_KEY_UP)
        return (int)(a & 15u);
    if (op == RC_CHROM_DN || op == RC_CHROM_UP)
        return (int)(a >> 4 & 15u);
    if (op == RC_PAD_DN || op == RC_PAD_UP)
        return a < NPFX ? 16 + (int)a : -1;
    if (op == RC_SHOT_DN || op == RC_SHOT_UP)
        return 16 + (int)NPFX + (int)(a & 15u);
    return -1;
}
static int32_t rc_eff(const pat_t *q, const rc_ev_t *e, int fire)   /* when e plays (the QUANT's shift on it) */
{
    int k = e->op < RC_NOPS ? rc_hit_slot(e->op, e->a) : -1;
    int32_t t = e->t;
    if (k < 0 || !q->quant)
        return t;
    if (e->op == RC_KEY_DN || e->op == RC_PAD_DN || e->op == RC_SHOT_DN) {
        int32_t g = (t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS, d = (g - t) * q->quant / 100;
        if (fire)
            rp.dq[k] = (int16_t)d;
        return t + d;
    }
    return t + rp.dq[k];
}
static uint32_t rc_len(const rc_ev_t *e) /* the slots event e takes */
{
    return e->op >= RC_SET32 ? 3u : e->op >= RC_SET8 ? 2u : 1u;
}
static void rp_set(const rc_ev_t *e)     /* a setting's change, into the settings (applied at the pass's end) */
{
    uint8_t *z = (uint8_t *)&set;
    uint32_t o = (uint32_t)(e->op & 15u) << 8 | e->a, n = e->op >= RC_SET32 ? 4u : 1u, k;
    uint8_t v[4];
    if (n == 1u)
        v[0] = (uint8_t)e[1].t;
    else {
        v[0] = (uint8_t)e[1].t;
        v[1] = (uint8_t)(e[1].t >> 8);
        v[2] = (uint8_t)e[2].t;
        v[3] = (uint8_t)(e[2].t >> 8);
    }
    for (k = 0; k < n; k++)
        if (o + k < sizeof(settings_t) && rc_musical(o + k) && z[o + k] != v[k]) {
            z[o + k] = v[k];
            rp.apply = 1u;
            if (rc_breakish(o + k))
                rp.brk = 1u;
        }
}
static void rp_fire(const rc_ev_t *e)
{
    uint32_t a = e->a, b = 1u << (a & 15u);
    switch (e->op) {
    case RC_KEY_DN: brk_key((int)(a & 15u), 1); rp.keys |= (uint16_t)b; break;
    case RC_KEY_UP: brk_key((int)(a & 15u), 0); rp.keys &= (uint16_t)~b; break;
    case RC_PAD_DN: if (a < NPFX) { brk_pad((int)a, 1); rp.pads |= (uint16_t)b; } break;
    case RC_PAD_UP: if (a < NPFX) { brk_pad((int)a, 0); rp.pads &= (uint16_t)~b; } break;
    case RC_SHOT_DN: brk_ly_hit(a & 15u, 1); rp.shots |= (uint16_t)b; break;
    case RC_SHOT_UP: brk_ly_hit(a & 15u, 0); rp.shots &= (uint16_t)~b; break;
    case RC_CHROM_DN: { uint32_t sh = a & 15u, k = a >> 4 & 15u; uint8_t note = (uint8_t)((ly_shex[sh].root + k) & 127u); brk_ly_note(sh, note, 1); rp.chromatic_shot[k] = (uint8_t)sh; rp.chromatic_note[k] = note; rp.chromatic |= (uint16_t)(1u << k); break; }
    case RC_CHROM_UP: { uint32_t k = a >> 4 & 15u; if (rp.chromatic & (uint16_t)(1u << k)) brk_ly_note(rp.chromatic_shot[k], rp.chromatic_note[k], 0); rp.chromatic &= (uint16_t)~(1u << k); break; }
    case RC_LOOP: brk_ly_want(a & 3u, (int)(a >> 2 & 1u), a >> 3 & 3u); break;
    case RC_HALF: brk_half((int)a - 1); break;
    case RC_JOG: brk_jog((int8_t)a); break;
    case RC_MC_JUMP: brk_mc_jump((int)(a & 0x7Fu) - 1, a & 0x80u ? 4u : 16u); break;
    case RC_MC_START: brk_mc_start((int)a - 1); break;
    case RC_ROLE: brk_role_hit(a); break;
    case RC_PFX:
        if ((a & 15u) < NPFX) {
            uint16_t m = (uint16_t)(1u << (a & 15u));
            pfx_held = (uint16_t)(a >> 4 & 1u ? pfx_held | m : pfx_held & ~m);
            pfx_latched = (uint16_t)(a >> 5 & 1u ? pfx_latched | m : pfx_latched & ~m);
        }
        break;
    default:
        if (e->op >= RC_SET8)
            rp_set(e);
    }
}
static void rp_settle(void)              /* the settings written this pass, to the engine */
{
    if (rp.apply)
        settings_apply();
    if (rp.brk)
        break_ask(set.brk);
    if (rp.apply || rp.brk)
        foot_dirty = 1u;
    rp.apply = rp.brk = 0u;
}
static uint32_t rc_take_of(uint32_t p)   /* the take pattern p is in: its first pattern (PF_TAKE), RC_SELF none */
{
    uint32_t i, k;
    for (i = 0; i < NPAT; i++) {         /* (from each take's first pattern along its chain, at most 16 steps) */
        if (!(pats.p[i].flags & PF_TAKE) || !pats.p[i].bars)
            continue;
        for (k = i, p %= NPAT; ; ) {
            if (k == p)
                return i;
            if (pats.p[k].next >= NPAT || pats.p[k].next == i || !pats.p[pats.p[k].next].bars ||
                (pats.p[pats.p[k].next].flags & PF_TAKE))
                break;
            k = pats.p[k].next;
        }
    }
    return RC_SELF;
}
static void rp_state(uint32_t p)         /* as the FM-1 was when pattern p's take played p: its STATE, and every
                                          * setting the patterns before p in it changed */
{
    uint32_t s = rc_take_of(p), k, i;
    if (s == RC_SELF)
        return;
    if (!rp.aside) {                     /* (yours aside, for STOP) */
        rc_shadow = set;
        rp.aside = 1u;
    }
    {                                    /* the factory's sound, the FM-1's own settings kept */
        settings_t mine = set;
        uint8_t *z = (uint8_t *)&set;
        const uint8_t *m = (const uint8_t *)&mine;
        settings_defaults();
        for (i = 0; i < sizeof(settings_t); i++)
            if (!rc_musical(i))
                z[i] = m[i];
        if (set.brk != mine.brk || set.split != mine.split)
            rp.brk = 1u;
    }
    rp.apply = 1u;
    pfx_latched = 0u;
    for (k = s; ; k = pats.p[k].next) {  /* the take's patterns before p: their settings (and the STATE's) */
        const pat_t *q = &pats.p[k];
        for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
            const rc_ev_t *e = &rc_ev[q->first + i];
            if (e->op >= RC_SET8 || (k == s && e->t == 0u && (e->op == RC_PFX || e->op == RC_HALF)))
                rp_fire(e);
            if (k == p && e->t > 0u)
                break;                   /* (p itself: its tick-0 STATE only) */
        }
        if (k == p || pats.p[k].next >= NPAT)
            break;
    }
    rp.take = (uint8_t)s;
    rp_settle();
}
static void rp_begin(uint32_t p, int fresh)   /* pattern p from its start; fresh: not straight on from its take's
                                          * pattern before it (the state to put in place first) */
{
    const pat_t *q = &pats.p[p % NPAT];
    rp.i = 0u;
    rp.on = (uint8_t)(q->bars && q->n);
    if (!rp.on)
        return;
    if (fresh || (q->flags & PF_TAKE) || rc_take_of(p) != rp.take) {   /* (a take's first pattern: its STATE
                                          * again, every round: the take's changes don't carry into its next round) */
        rp_release();
        rp_state(p);
    }
}
/* PLAY pressed (stopped): the pattern's take's state in place before the transport runs, so the break it was played
 * on is loaded at once (stopped, a break comes in at once; playing, at the bar's end) */
static void rc_play_pressed(void)
{
    if (ui.rec || pat_next >= 0)
        return;
    if (pats.p[set.pattern % NPAT].bars && pats.p[set.pattern % NPAT].n) {
        rp_release();
        rp_state(set.pattern % NPAT);
        rp.pre = 1u;
    }
}
static void rp_give_back(void)           /* STOP after a playback: your settings again */
{
    rp_release();
    if (rp.aside) {
        uint8_t *z = (uint8_t *)&set;
        const uint8_t *m = (const uint8_t *)&rc_shadow;
        uint32_t i;
        int brk = 0;
        for (i = 0; i < sizeof(settings_t); i++)
            if (rc_musical(i) && z[i] != m[i]) {
                if (rc_breakish(i))
                    brk = 1;
                z[i] = m[i];
            }
        settings_apply();
        if (brk)
            break_ask(set.brk);
        rp.aside = 0u;
    }
    rp.on = 0u;
    rp.take = RC_SELF;
}

/* main loop, every pass (app_loop): the pattern's clock, the takes, the events due */
static void rc_poll(void)
{
    brk_status_t st;
    int32_t now;
    pat_t *q;
    brk_status(&st);
    now = rc_tick(&st);
    if (now < 0) {                       /* stopped (or not begun) */
        if (rp.run) {
            rp.run = 0u;
            rc_end();
            rp_give_back();
            if (rc.back < NPAT) {        /* (a take just recorded: PLAY plays it from its start) */
                set.pattern = rc.back;
                pat_next = -1;
                pat_apply();
                ui.redraw |= RG_ALL;
            }
            rc.back = RC_SELF;
        }
        return;
    }
    if (!rp.run || now < rp.last - 2 * (int32_t)RC_TPS) {   /* PLAY, or HOME + PLAY's reset: the pattern from its top */
        int fresh = !rp.run;
        rp.run = 1u;
        rp.t0 = 0u;
        rp.last = now;
        if (rc.on)
            rc_end();
        if (pat_next >= 0 && fresh) {    /* (picked while stopped: it is the one) */
            set.pattern = (uint8_t)pat_next;
            pat_next = -1;
            pat_apply();
        }
        if (ui.rec)
            rc_begin(set.pattern % NPAT);
        else
            rp_begin(set.pattern % NPAT, !(fresh && rp.pre));
        rp.pre = 0u;
    }
    rp.last = now;
    q = &pats.p[set.pattern % NPAT];
    if (rp.on && !rc.on)                 /* the events due */
        while (rp.i < q->n) {
            const rc_ev_t *e = &rc_ev[q->first + rp.i];
            if ((int32_t)rp.t0 + rc_eff(q, e, 0) > now)
                break;
            (void)rc_eff(q, e, 1);
            rp_fire(e);
            rp.i = (uint16_t)(rp.i + rc_len(e));
        }
    rp_settle();
    if ((uint32_t)(now - (int32_t)rp.t0) >= pat_ticks(set.pattern)) {   /* its end: the next pattern */
        uint32_t cur = set.pattern % NPAT, nx;
        int chained;
        rp.t0 += pat_ticks(cur);
        if (rc.on) {                     /* a take runs on into the next pattern, if there is one */
            rc_let_go(pat_ticks(cur) - 1u);
            if (cur + 1u >= NPAT) {
                app_warn("REC", "LAST PATTERN: TAKE ENDED");
                rc_end();
                nx = cur;
            } else {
                q->next = (uint8_t)(cur + 1u);
                nx = cur + 1u;
                set.pattern = (uint8_t)nx;
                rc_open(nx);
                pat_apply();
                ui.redraw |= RG_ALL;
                return;
            }
        }
        nx = pat_next >= 0 ? (uint32_t)pat_next : q->bars && q->next < NPAT ? q->next : cur;
        chained = pat_next < 0;
        pat_next = -1;
        if (ui.rec && !rc.on) {          /* REC armed while playing: the take from the pattern coming */
            set.pattern = (uint8_t)nx;
            pat_apply();
            rp_release();
            rc_begin(nx);
            ui.redraw |= RG_ALL;
            return;
        }
        if (nx != cur)
            midi_send3(0xC0u, nx, 0u, MO_PC);
        set.pattern = (uint8_t)nx;
        pat_apply();
        rp_begin(nx, !chained && nx != cur);
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    }
}

/* every frame (app_frame): a take keeps the settings changed and the ARP keys' effects */
static void rc_frame(void)
{
    uint32_t i, t;
    uint16_t on;
    if (!rc.on || (rc.tick2 ^= 1u))
        return;
    t = rc_t_now();
    rc_diff(t);
    on = (uint16_t)(pfx_held | pfx_latched);
    for (i = 0; i < NPFX; i++) {         /* an ARP key's effect on or off, held or latched */
        uint32_t m = 1u << i, h = pfx_held & m ? 1u : 0u, l = pfx_latched & m ? 1u : 0u;
        if (((rc.pfx ^ on) & m) || (h && !(rc.pfx & m)))
            rc_put_at(t, RC_PFX, i | h << 4 | l << 5);
    }
    rc.pfx = on;
}

/* REC: armed (stopped: PLAY starts the take; playing: the next pattern does), or the take ended */
static void rc_rec_button(void)
{
    if (rc.on) {
        rc_end();
        return;
    }
    ui.rec ^= 1u;
    app_say("REC", ui.rec ? (playing_now() ? "AT THE NEXT PATTERN" : "PRESS PLAY") : "OFF");
    ui.redraw |= RG_HEAD;
}

/* while a take plays back, your own settings are aside: swapped in for SAVE (1), and out again (0) */
static void rc_yours(int in)
{
    uint8_t *z = (uint8_t *)&set, *m = (uint8_t *)&rc_shadow;
    uint32_t i;
    (void)in;
    if (!rp.aside)
        return;
    for (i = 0; i < sizeof(settings_t); i++)
        if (rc_musical(i)) {
            uint8_t t = z[i];
            z[i] = m[i];
            m[i] = t;
        }
}

/* SAVE: the events, then the table that goes with them (0: done) */
static int rc_store(void)
{
    if (rc_save())
        return -1;
    return plat_store_save(OBJ_PAT, &pats, sizeof pats);
}

/* --- the SEQ page on a recording (docs/PRD.md 8.4): HITS 1-16 / 17-32 (a bar each, of the two bars shown: TAKE's
 * VIEW pages on through a longer pattern) show the slice keys recorded on each 16th, the white keys pick one (K1 its
 * slice, or a new hit there; K2 moves it; K3 QUANT; K4 left: away); TAKE the whole pattern (K1 BARS, K2 NEXT, K3 QUANT,
 * K4 VIEW: the bars HITS shows); the drum lanes as they were */
static uint32_t seq_abs(uint32_t i)      /* a white key's 16th in the pattern (HITS, the view's bars) */
{
    return ui.shot_half * 32u + (ui.seq_lane == SL_BREAK2 ? 16u : 0u) + (i & 15u);
}
static int rc_hit_at(uint32_t p, uint32_t step)   /* the first key hit recorded on that 16th (its index), -1 none */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    int32_t c = (int32_t)(step * RC_TPS);
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
        const rc_ev_t *e = &rc_ev[q->first + i];
        if (e->op == RC_KEY_DN && (int32_t)e->t >= c - (int32_t)RC_TPS / 2 && (int32_t)e->t < c + (int32_t)RC_TPS / 2)
            return (int)i;
    }
    return -1;
}
static int rc_up_of(uint32_t p, uint32_t i)   /* the release that goes with the key hit at i, -1 none */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t k, s = rc_ev[q->first + i].a;
    for (k = i + 1u; k < q->n; k += rc_len(&rc_ev[q->first + k]))
        if (rc_ev[q->first + k].op == RC_KEY_UP && rc_ev[q->first + k].a == s)
            return (int)k;
        else if (rc_ev[q->first + k].op == RC_KEY_DN && rc_ev[q->first + k].a == s)
            break;
    return -1;
}
static uint32_t rc_slot_for(uint32_t p, uint32_t t)   /* where an event at tick t goes in pattern p (after its equals) */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i]))
        if (rc_ev[q->first + i].t > t && rc_ev[q->first + i].op != RC_CONT)
            break;
    return i;
}
static int rc_move_hit(uint32_t p, uint32_t i, int32_t dt, int32_t slice)   /* hit i moved dt ticks, or to slice
                                          * (-1: as it is); its release with it. -> its new index */
{
    rc_ev_t dn = rc_ev[pats.p[p].first + i], up;
    int u = rc_up_of(p, i);
    int32_t len = RC_TPS - 10, lim = (int32_t)pat_ticks(p) - 1, t;
    if (u >= 0) {
        up = rc_ev[pats.p[p].first + (uint32_t)u];
        len = (int32_t)up.t - (int32_t)dn.t;
        rc_remove(p, (uint32_t)u, 1u);
    }
    rc_remove(p, i, 1u);
    t = clamp((int32_t)dn.t + dt, 0, lim);
    dn.t = (uint16_t)t;
    if (slice >= 0)
        dn.a = (uint8_t)slice;
    up.t = (uint16_t)clamp(t + len, t, lim);
    up.op = RC_KEY_UP;
    up.a = dn.a;
    i = rc_slot_for(p, dn.t);
    (void)rc_insert(p, i, dn);
    (void)rc_insert(p, rc_slot_for(p, up.t), up);
    return (int)i;
}
static void rc_drop_hit(uint32_t p, uint32_t i)   /* hit i and its release, away */
{
    int u = rc_up_of(p, i);
    if (u >= 0)
        rc_remove(p, (uint32_t)u, 1u);
    rc_remove(p, i, 1u);
}

static void seq_value(int i, char *t)
{
    const pat_t *q = pat_now();
    t[0] = 0;
    if (seq_drum()) {                    /* a drum lane: FILL (its hits), ROTATE, CLEAR / 4X4, COPY (from) */
        uint32_t m = q->lane[ui.seq_lane - SL_KICK], n = 0u;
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
    if (ui.seq_lane == SL_SHOTS) {       /* TAKE: BARS, NEXT, QUANT, VIEW */
        if (i == 0) {
            if (!q->bars)
                text_cat(t, "NONE");
            else {
                int_text(q->bars, t);
                text_cat(t, q->bars == 1u ? " BAR" : " BARS");
            }
        } else if (i == 1) {
            if (q->next >= NPAT)
                text_cat(t, "ITSELF");
            else {
                t[0] = 'P';
                int_text((int32_t)q->next + 1, t + 1);
            }
        } else if (i == 2) {
            int_text(q->quant, t);
            text_cat(t, "%");
        } else {
            text_cat(t, "BARS ");
            int_text((int32_t)ui.shot_half * 2 + 1, t + 5);
            text_cat(t, "-");
            int_text((int32_t)ui.shot_half * 2 + 2, t + text_len(t));
        }
        return;
    }
    {                                    /* HITS: the 16th picked */
        int h = rc_hit_at(set.pattern, ui.seq_step);
        if (i == 0) {
            if (h < 0)
                text_cat(t, "NONE");
            else
                int_text((int32_t)rc_ev[q->first + (uint32_t)h].a + 1, t);
        } else if (i == 1) {
            if (h < 0)
                text_cat(t, "-");
            else
                signed_tenths(((float)rc_ev[q->first + (uint32_t)h].t - (float)(ui.seq_step * RC_TPS)) *
                              (10.0f / (float)RC_TPS), "%", t);
        } else if (i == 2) {
            int_text(q->quant, t);
            text_cat(t, "%");
        } else
            text_cat(t, h < 0 ? "-" : "L AWAY");
    }
}
static void seq_key(uint32_t i)          /* a white key on SEQ: the 16th to edit, or a drum step on and off */
{
    char t[16];
    if (seq_drum()) {
        lane_toggle(ui.seq_lane - SL_KICK, i);
        return;
    }
    if (ui.seq_lane == SL_SHOTS) {       /* TAKE: a key, the bars it shows (two a key's worth) */
        app_say("TAKE", "K1-K4: BARS NEXT QUANT VIEW");
        return;
    }
    ui.seq_step = (uint8_t)seq_abs(i);
    seq_value(0, t);
    say_int("STEP", (int32_t)ui.seq_step + 1, "");
    app_say(ui.msg[0], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_turn(int i, int32_t d)
{
    uint32_t p = set.pattern % NPAT;
    pat_t *q = &pats.p[p];
    char t[16];
    static const char *const NM_TAKE[4] = {"BARS", "NEXT", "QUANT", "VIEW"}, *const NM_HITS[4] = {"SLICE", "NUDGE",
                                                                                                    "QUANT", "DELETE"};
    if (seq_drum()) {
        lane_knob(i, d);
        return;
    }
    if (rc.on) {
        app_warn("SEQ", "RECORDING: EDIT AFTER");
        return;
    }
    if (i == 2) {                        /* QUANT, 5 % a detent */
        q->quant = (uint8_t)clamp((int32_t)q->quant + 5 * d, 0, 100);
        set_dirty = 1u;
    } else if (ui.seq_lane == SL_SHOTS) {
        if (i == 0) {                    /* BARS: 1, 2, 4, 8 (a pattern without a recording gets one, empty) */
            static const uint8_t B[4] = {1u, 2u, 4u, 8u};
            int32_t k = 0;
            while (k < 3 && B[k] < (q->bars ? q->bars : rc_break_bars()))
                k++;
            q->bars = B[clamp(k + (d > 0 ? 1 : -1), 0, 3)];
        } else if (i == 1) {             /* NEXT: itself, P1 .. P16 */
            int32_t n = q->next >= NPAT ? -1 : q->next;
            n = clamp(n + d, -1, (int32_t)NPAT - 1);
            q->next = (uint8_t)(n < 0 ? RC_SELF : (uint32_t)n);
        } else                           /* VIEW: bars 1-2, 3-4, 5-6, 7-8 */
            ui.shot_half = (uint8_t)clamp((int32_t)ui.shot_half + (d > 0 ? 1 : -1), 0, 3);
        set_dirty = 1u;
        rc_dirty = 1u;
    } else {                             /* HITS: the 16th picked */
        int h = rc_hit_at(p, ui.seq_step);
        if (i == 0) {                    /* SLICE: another, past 1 away; none there: a new hit of a 16th */
            if (h >= 0) {
                int32_t s = (int32_t)rc_ev[q->first + (uint32_t)h].a + d;
                if (s < 0)
                    rc_drop_hit(p, (uint32_t)h);
                else
                    (void)rc_move_hit(p, (uint32_t)h, 0, clamp(s, 0, 15));
            } else if (d > 0) {
                rc_ev_t dn, up;
                if (!q->bars) {
                    rc_cut(p);
                    q->bars = (uint8_t)rc_break_bars();
                }
                dn.t = (uint16_t)(ui.seq_step * RC_TPS);
                dn.op = RC_KEY_DN;
                dn.a = (uint8_t)clamp(d - 1, 0, 15);
                up.t = (uint16_t)(dn.t + RC_TPS - 10u);
                up.op = RC_KEY_UP;
                up.a = dn.a;
                if (!rc_insert(p, rc_slot_for(p, dn.t), dn) || !rc_insert(p, rc_slot_for(p, up.t), up))
                    app_warn("SEQ", "RECORDING FULL");
            }
        } else if (i == 1 && h >= 0)     /* NUDGE: a 12th of a 16th a detent */
            (void)rc_move_hit(p, (uint32_t)h, d * (int32_t)(RC_TPS / 12u), -1);
        else if (i == 3 && h >= 0 && d < 0)   /* DELETE (turned left) */
            rc_drop_hit(p, (uint32_t)h);
        set_dirty = 1u;
    }
    seq_value(i, t);
    app_say(ui.seq_lane == SL_SHOTS ? NM_TAKE[i] : NM_HITS[i], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void seq_clear(int lane_only)     /* SEL + REC: on SEQ the lane (HITS: the key hits), else the whole pattern */
{
    uint32_t p = set.pattern % NPAT, i;
    pat_t *q = &pats.p[p];
    if (rc.on)
        rc_end();
    if (lane_only && seq_drum()) {
        undo_mark(UNDO_CLEAR);
        q->lane[ui.seq_lane - SL_KICK] = 0u;
    } else if (lane_only && ui.seq_lane < SL_KICK) {
        for (i = 0; i < q->n;) {         /* the key hits, the rest of the recording kept */
            if (rc_ev[q->first + i].op == RC_KEY_DN || rc_ev[q->first + i].op == RC_KEY_UP)
                rc_remove(p, i, 1u);
            else
                i += rc_len(&rc_ev[q->first + i]);
        }
    } else {                             /* the pattern: its recording, its lanes */
        undo_mark(UNDO_CLEAR);
        rc_cut(p);
        q->bars = 0u;
        q->next = RC_SELF;
        q->flags = q->quant = 0u;
        if (!lane_only)
            q->lane[LANE_KICK] = q->lane[LANE_SNARE] = q->lane[LANE_HAT] = 0u;
        if (set.pattern % NPAT == p)
            rp.on = 0u;
    }
    pat_apply();
    set_dirty = 1u;
    app_say("CLEARED", lane_only ? SEQ_LANE_NAME[ui.seq_lane] : "PATTERN");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint32_t keys_lit(const brk_status_t *st)   /* the white keys' lights on a lane's page (TAP: the beat) */
{
    uint32_t m = 0u, l = seq_drum() ? ui.seq_lane - SL_KICK : NLANES, i;
    int32_t now = rc_tick(st) - (int32_t)rp.t0;
    if (ui.page == PG_TAP)
        return st->playing && st->bar16 >= 0 && !(st->bar16 & 3) ? 0xFFFFu : 0u;
    if (l < NLANES) {
        m = pat_now()->lane[l];
        if (st->playing && st->bar16 >= 0)
            m ^= 1u << st->bar16;
        return m;
    }
    if (ui.seq_lane == SL_SHOTS)         /* TAKE: the bars played so far, a key each */
        return now >= 0 ? (1u << (uint32_t)clamp(now / (int32_t)(16u * RC_TPS) + 1, 0, 16)) - 1u : 0u;
    for (i = 0; i < 16u; i++)            /* HITS: the 16ths with a hit, the one playing toggled */
        if (rc_hit_at(set.pattern, seq_abs(i)) >= 0)
            m |= 1u << i;
    if (now >= 0 && (uint32_t)now / RC_TPS >= seq_abs(0) && (uint32_t)now / RC_TPS < seq_abs(0) + 16u)
        m ^= 1u << ((uint32_t)now / RC_TPS - seq_abs(0));
    return m;
}

/* the SEQ page: HITS (a bar's 16ths, each the slice of its hit, the other events marks under it), TAKE (the whole
 * pattern: its events by kind along it, where it plays), or a drum lane; then the lanes */
static void draw_seq(const brk_status_t *st)
{
    const pat_t *q = pat_now();
    uint32_t i, len = pat_ticks(set.pattern);
    int32_t now = rp.run ? rc_tick(st) - (int32_t)rp.t0 : -1;
    char t[32];
    cv_begin(240, 52, C_BLACK);
    t[0] = 'P';
    int_text((int32_t)set.pattern + 1, t + 1);
    text_cat(t, pat_next >= 0 ? " >" : "  ");
    text_cat(t, SEQ_LANE_NAME[ui.seq_lane % NSEQL]);
    if (ui.seq_lane < SL_KICK) {
        text_cat(t, " BAR ");
        int_text((int32_t)seq_abs(0) / 16 + 1, t + text_len(t));
    }
    cv_text(6, 0, &FONT_XS, t, C_GRAY);
    if (rc.on || ui.rec)
        cv_text(234 - text_w(&FONT_XS, "REC"), 0, &FONT_XS, "REC", rc.on ? th_warn : C_AMB);
    else if (rp.on)
        cv_text(234 - text_w(&FONT_XS, "PLAYS"), 0, &FONT_XS, "PLAYS", C_HI);
    if (ui.seq_lane == SL_SHOTS) {       /* TAKE: four rows along the pattern: keys (held as bars), pads, the layer,
                                          * the knobs; the playhead */
        static const char *const ROW[4] = {"K", "P", "L", "F"};
        int32_t held[16];
        for (i = 0; i < 16u; i++)
            held[i] = -1;
        for (i = 0; i < 4u; i++)
            cv_text(2, 12 + (int32_t)i * 9, &FONT_T, ROW[i], C_DIM);
        cv_rect(10, 13, 228, 35, C_BLOCK);
        for (i = 1; i < pat_bars(set.pattern); i++)
            cv_rect(10 + (int32_t)(i * 228u / pat_bars(set.pattern)), 13, 1, 35, C_LINE);
        for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
            const rc_ev_t *e = &rc_ev[q->first + i];
            int32_t x = 10 + (int32_t)((uint32_t)e->t * 227u / len), row = e->op == RC_KEY_DN || e->op == RC_KEY_UP ? 0
                        : e->op == RC_PAD_DN || e->op == RC_PAD_UP || e->op == RC_PFX ? 1
                        : e->op >= RC_SET8 ? 3 : 2;
            if (e->op == RC_KEY_DN)
                held[e->a & 15u] = x;
            else if (e->op == RC_KEY_UP && held[e->a & 15u] >= 0) {   /* a key held: a bar from down to up */
                cv_rect(held[e->a & 15u], 14 + (int32_t)(e->a & 3u) * 2, x - held[e->a & 15u] + 1, 2, C_AMB);
                held[e->a & 15u] = -1;
            }
            cv_rect(x, 13 + row * 9, 1, row ? 7 : 8, row == 0 ? C_HI : row == 1 ? th_warn : row == 2 ? C_WHITE : C_GRAY);
        }
        if (now >= 0 && (uint32_t)now < len)
            cv_rect(10 + (int32_t)((uint32_t)now * 227u / len), 12, 1, 37, C_WHITE);
    } else if (ui.seq_lane < SL_KICK)    /* HITS */
        for (i = 0; i < 16u; i++) {
            uint32_t k = seq_abs(i), m = 0u, j;
            int h = rc_hit_at(set.pattern, k);
            int32_t x = 1 + (int32_t)i * 15;
            int on = now >= 0 && (uint32_t)now / RC_TPS == k, sel = k == ui.seq_step;
            cv_rect(x, 16, 13, 32, sel ? C_WHITE : on ? C_BLOCK_HI : (i & 3u) ? C_BLOCK : C_LINE);
            if (sel)
                cv_rect(x + 1, 17, 11, 30, on ? C_BLOCK_HI : C_BLOCK);
            t[0] = 0;
            if (h >= 0)
                int_text((int32_t)rc_ev[q->first + (uint32_t)h].a + 1, t);
            else
                text_cat(t, "-");
            cv_text(x + (13 - text_w(&FONT_XS, t)) / 2, 22, &FONT_XS, t, on ? C_BLACK : h >= 0 ? C_HI : C_GRAY);
            for (j = 0; j < q->n; j += rc_len(&rc_ev[q->first + j])) {   /* the 16th's other events: marks */
                const rc_ev_t *e = &rc_ev[q->first + j];
                if (e->t / RC_TPS != k || e->op == RC_KEY_DN || e->op == RC_KEY_UP || e->op == RC_CONT ||
                    (!e->t && (q->flags & PF_TAKE)))   /* (the take's STATE: not played, the FM-1 as it was) */
                    continue;
                m |= e->op >= RC_SET8 ? 4u : e->op == RC_PAD_DN || e->op == RC_PFX ? 1u : 2u;
            }
            if (m & 1u)
                cv_rect(x + 2, 42, 3, 2, on ? C_BLACK : th_warn);
            if (m & 2u)
                cv_rect(x + 5, 42, 3, 2, on ? C_BLACK : C_WHITE);
            if (m & 4u)
                cv_rect(x + 8, 42, 3, 2, on ? C_BLACK : C_GRAY);
        }
    else
        cv_text(6, 22, &FONT_XS, "THE KEYS: THIS LANE'S STEPS", C_DIM);
    cv_blit(0, 88);
    draw_lanes(st, seq_drum() ? ui.seq_lane - SL_KICK : NLANES);
}
