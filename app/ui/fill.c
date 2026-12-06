/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH's fill browser (docs/PRD_FILLS.md): the built-in starter library and the pack's fills, browsed, previewed
 * and triggered. A fill is a bounded turnaround of its own: it is chosen apart from the break that plays, and the
 * break that follows it starts exactly where it ends.
 *
 * HOME's part, one press from PERFORM. ALGORITHM walks the catalogue (the fill shown is the one that bridges a break
 * change to the next break). K1 previews it over what plays, K2 its musical length, K3 the boundary it begins on, K4
 * triggers it as an accent (no section change). The white keys play slices as they do everywhere else: nothing here
 * is overloaded. */

static const char *const FILL_LEN[5] = {"AS IT IS", "1/2 BAR", "1 BAR", "2 BARS", "4 BARS"};
static const char *const FILL_QUANT[4] = {"NOW", "BEAT", "BAR", "PHRASE"};

/* the fill shown: its record (0 when there is none) */
static int fill_shown(fill_rec_t *f)
{
    return fill_at(ui.fill_sel, f);
}
/* the page shows the fill that is chosen: the one that bridges a break change to the next break. The choice is
 * remembered over a reboot (FILL-013); the page's own place in the catalogue is not. */
static void fill_follow(void)
{
    uint32_t ix;
    if (set.fill_id && fill_index_of(set.fill_id, &ix))
        ui.fill_sel = (uint8_t)ix;
}
/* its name, its length in beats (the performer's override, or the fill's own) and where it is from */
static void fill_label(const fill_rec_t *f, char *t)
{
    fill_rec_name(f, t);
}
static uint32_t fill_beats_of(const fill_rec_t *f)
{
    return set.fill_beats ? set.fill_beats : f->rec->beats;
}
/* the catalogue: the built-in library first, then the pack's */
static uint32_t fill_total(void)
{
    return fill_count();
}
/* ALGORITHM: the next or previous fill. The one shown is the one that bridges to the next break, so it is the
 * selection (and it is remembered: FILL-013). */
static void fill_select(int32_t d)
{
    uint32_t n = fill_total(), i;
    fill_rec_t f;
    if (!n) {
        app_say("NO FILLS", "");
        return;
    }
    i = (uint32_t)((int32_t)ui.fill_sel + d);
    if ((int32_t)i < 0)
        i = n - 1u;
    if (i >= n)
        i = 0u;
    ui.fill_sel = (uint8_t)i;
    if (fill_at(i, &f)) {
        if (set.fill_id != f.rec->id) {
            set.fill_id = f.rec->id;
            changed();
        }
        {
            char t[16];
            fill_label(&f, t);
            app_say("FILL", t);
        }
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* the length the performer can choose: the fill's own, then 1/2, 1, 2 and 4 bars */
static void fill_len_turn(int32_t d)
{
    static const uint8_t L[5] = {0u, 2u, 4u, 8u, 16u};
    int32_t i = 0, k;
    for (k = 0; k < 5; k++)
        if (L[k] == set.fill_beats) {
            i = k;
            break;
        }
    i = clamp(i + d, 0, 4);
    set.fill_beats = L[i];
    changed();
    app_say("LENGTH", FILL_LEN[i]);
}
/* the boundary a fill begins on */
static void fill_quant_turn(int32_t d)
{
    int32_t q = (int32_t)set.fill_quant + d;
    while (q < 0)
        q += FQ_N;
    set.fill_quant = (uint8_t)(q % FQ_N);
    changed();
    app_say("ON THE", FILL_QUANT[set.fill_quant % FQ_N]);
}
/* the knobs: K1 previews, K2 the length, K3 the boundary, K4 triggers it as an accent */
static void fill_turn(int i, int32_t d)
{
    fill_rec_t f;
    fill_follow();                      /* the page shows the fill that is chosen */
    if (i == 0) {                        /* preview: over what plays, the transport and the section untouched */
        if (!fill_shown(&f)) {
            app_say("NO FILL", "");
            return;
        }
        if (fill_preview_at(ui.fill_sel))
            app_say("FILL", "PREVIEW");
        else
            app_say("FILL", "BUSY");
        ui.redraw |= RG_BLOCKS;
        return;
    }
    if (i == 1) {
        fill_len_turn(d);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (i == 2) {
        fill_quant_turn(d);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (i == 3) {                        /* the accent: the fill over the break, no section change */
        if (!fill_shown(&f)) {
            app_say("NO FILL", "");
            return;
        }
        if (fill_accent_at(ui.fill_sel, set.fill_quant))
            app_say("FILL", "QUEUED");
        else
            app_say("FILL", "BUSY");
        ui.redraw |= RG_BLOCKS;
    }
}
/* the knob's value, as the foot shows it */
static const char *fill_knob_value(int i, char *t)
{
    fill_rec_t f;
    t[0] = 0;
    if (i == 1) {
        static const uint8_t L[5] = {0u, 2u, 4u, 8u, 16u};
        int32_t k = 0, m;
        for (m = 0; m < 5; m++)
            if (L[m] == set.fill_beats) {
                k = m;
                break;
            }
        text_cat(t, FILL_LEN[k]);
        return "LENGTH";
    }
    if (i == 2) {
        text_cat(t, FILL_QUANT[set.fill_quant % FQ_N]);
        return "ON THE";
    }
    if (i == 0)
        return "PREVIEW";
    if (i == 3) {
        brk_fill_status_t fs;
        brk_fill_status(&fs);
        if (fs.state == FL_QUEUED)
            text_cat(t, "QUEUED");
        else if (fs.state == FL_PLAYING)
            text_cat(t, "PLAYING");
        else if (fs.state == FL_MISSED)
            text_cat(t, "MISSED");
        else
            text_cat(t, "ACCENT");
        return "TRIGGER";
    }
    (void)f;
    return 0;
}
/* FILLS open on HOME's accordion, its rows from y: the fill shown with the one before and after it, then its state */
static void fill_body(int32_t y)
{
    uint32_t n = fill_total(), k, first;
    fill_rec_t f;
    brk_fill_status_t fs;
    const char *w;
    uint16_t c = C_DIM;
    if (!n) {
        cv_text(8, y + 2, &FONT_XS, "NO FILLS: A PACK CAN BRING ITS OWN", C_DIM);
        cv_text(8, y + 16, &FONT_XS, "THE BREAK CHANGES STRAIGHT ON", C_DIM);
        return;
    }
    if (ui.fill_sel >= n)
        ui.fill_sel = (uint8_t)(n - 1u);
    fill_follow();                      /* the fill that is chosen */
    first = ui.fill_sel >= 1u ? ui.fill_sel - 1u : 0u;
    if (first + 3u > n)
        first = n > 3u ? n - 3u : 0u;
    for (k = 0; k < 3u && first + k < n; k++) {
        uint32_t i = first + k, b;
        int sel = i == ui.fill_sel;
        int32_t yy = y + (int32_t)k * 13;
        char nm[12] = {0}, lb[12] = {0};
        if (!fill_at(i, &f))
            continue;
        if (sel) {
            cv_rect(4, yy, 232, 12, C_BLOCK);
            cv_rect(4, yy, 2, 12, C_WHITE);
        }
        fill_label(&f, nm);
        cv_text(12, yy, &FONT_T, nm, sel ? C_WHITE : C_GRAY);
        b = fill_beats_of(&f);
        if (b == 2u)
            text_cat(lb, "1/2 BAR");
        else if (b == 4u || b == 8u || b == 16u) {
            int_text((int32_t)(b / 4u), lb);
            text_cat(lb, b == 4u ? " BAR" : " BARS");
        } else {
            int_text((int32_t)b, lb);
            text_cat(lb, " BEATS");
        }
        cv_text(150 - text_w(&FONT_XS, lb), yy + 1, &FONT_XS, lb, sel ? C_HI : C_DIM);
        cv_text(160, yy + 1, &FONT_XS, f.src ? "PACK" : "BUILT IN", sel ? C_HI : C_DIM);
    }
    brk_fill_status(&fs);
    w = fs.state == FL_QUEUED ? "QUEUED: IT STARTS ON ITS BOUNDARY" : fs.state == FL_PLAYING ? "PLAYING"
        : fs.state == FL_MISSED ? "IT COULD NOT PLAY: CHOOSE ANOTHER"
        : set.fill_id && !fill_selected(&f) ? "THE CHOSEN FILL IS GONE"
        : set.fill_id && fill_shown(&f) ? "IT BRIDGES TO THE NEXT BREAK" : "NO FILL: THE BREAK CHANGES STRAIGHT ON";
    if (fs.state == FL_MISSED || (set.fill_id && !fill_selected(&f)))
        c = C_AMB;
    else if (fs.state == FL_PLAYING)
        c = C_HI;
    cv_text(8, y + 42, &FONT_XS, w, c);
}
