/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the GLOBAL page: MIDI clock, Bluetooth MIDI, pitch, snap, RESET ALL, the channel; and HOME's second part,
 * the split. (Part of app.c's unity: included there in order.) */

static void reset_all(void);             /* (below, with the break's change) */
#define GPARTS 6u                        /* MIDI, PITCH, CHANNEL, LAYER, GROOVE, LINK */
#define GP_LINK 5u
static const char *const MO_NAME[3] = {"NOTES", "CC", "PC"};
/* the GLOBAL page's knobs: clock in, clock out, Bluetooth, where MIDI goes */
static const char *const MIDI_TO_NAME[3] = {"USB+BT", "USB", "BT"};
/* GLOBAL's LINK (7 Dec 2026): another CHOPPAH, or any Bluetooth MIDI device, linked over Bluetooth: the FM-1 connects
 * to it (fm1-base's central, ble_central = 3: no pairing) beside a computer (or another FM-1) connected to it, MIDI both
 * ways (TO_BLE goes to both). Each FM-1 has one link out and one in, so three or four make a chain, each linking to the
 * one before it: the leader's clock and transport go down it, each follower passing them on to its other link (never
 * back: clock_dest). The one that connects scans while this part is on screen (its own advertising paused meanwhile); the other
 * just advertises, as it always does. K1 the device, K2 link / let go, K3 the ROLE (LEAD: its clock and notes out;
 * FOLLOW: the clock in), K4 AUTO (reconnect to the last one at power-on and when the link goes). */
enum { LR_OFF, LR_LEAD, LR_FOLLOW, LR_OWN };
static const char *const LINK_ROLE[4] = {"OFF", "LEAD", "FOLLOW", "YOUR OWN"};
static struct {
    uint8_t row;                         /* the device the cursor is on (K1) */
    uint8_t scanning;                    /* we asked the radio to scan */
    uint8_t was;                         /* plat_ble_device last pass */
    uint8_t asked;                       /* a connect we asked for (to the name in name) */
    uint8_t off;                         /* K2 let it go: AUTO waits until K2 links again or the FM-1 restarts */
    uint32_t t;                          /* AUTO: when its scan began (3 s of every 10) */
    char name[21];                       /* the device asked for, then linked to */
} lk;
static void text_cpy(char *d, const char *s, uint32_t n)   /* at most n - 1 characters, ended */
{
    uint32_t i;
    for (i = 0; i + 1u < n && s[i]; i++)
        d[i] = s[i];
    d[i] = 0;
}
static int text_same(const char *a, const char *b, uint32_t n)   /* the first n characters alike (or both ended) */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (a[i] != b[i])
            return 0;
        if (!a[i])
            return 1;
    }
    return 1;
}
static uint32_t link_found(void)         /* the devices the scan heard */
{
    uint32_t n = 0u;
    while (n < 8u && plat_ble_found((int)n, 0, 0))
        n++;
    return n;
}
static uint32_t link_role(void)
{
    if (set.clk_in)
        return LR_FOLLOW;
    if (set.clk_out && (set.midi_out & MO_NOTES))
        return LR_LEAD;
    return !set.clk_out && !(set.midi_out & MO_NOTES) ? LR_OFF : LR_OWN;
}
static void link_connect(uint32_t i)
{
    char nm[21];
    nm[0] = 0;
    if (!plat_ble_found((int)i, nm, 0) || plat_ble_connect((int)i)) {
        app_warn("NOT LINKED", "WAIT, THEN K2");
        return;
    }
    text_cpy(lk.name, nm, sizeof lk.name);
    lk.asked = 1u;
    lk.scanning = 0u;                    /* (connecting stops the scan) */
    app_say("LINK", "CONNECTING");
}
static void link_boot(void)              /* at the start: nothing asked, AUTO's first look at once */
{
    lk.scanning = lk.was = lk.asked = lk.off = 0u;
    lk.name[0] = 0;
    lk.t = plat_ms();
}
/* every frame: the scan while LINK is on screen (or AUTO looks for the last one), the link coming and going */
static void link_poll(void)
{
    int st = plat_ble_device(), ready = !set.ble_off && plat_ble_state() == BLE_READY;
    int here = ui.page == PG_GLOBAL && ui.gpage == GP_LINK, busy = st == BLE_DEV_READY || st == BLE_DEV_CONNECTING;
    int aut = set.link_auto && set.link_name[0] && !lk.off;
    int want = ready && !busy && (here || (aut && (plat_ms() - lk.t) % 10000u < 3000u));
    if (want != (int)lk.scanning) {
        plat_ble_scan(want);
        lk.scanning = (uint8_t)want;
        if (want && !here)
            lk.t = plat_ms() - (plat_ms() - lk.t) % 10000u;
    }
    if (lk.scanning && aut) {            /* AUTO: the last one, by its name, when it is heard */
        uint32_t i, n = link_found();
        char nm[21];
        for (i = 0; i < n; i++) {
            nm[0] = 0;
            plat_ble_found((int)i, nm, 0);
            if (text_same(nm, set.link_name, sizeof set.link_name - 1u)) {
                link_connect(i);
                break;
            }
        }
    }
    if (st == BLE_DEV_READY && lk.was != BLE_DEV_READY) {   /* linked: said, and remembered (AUTO's name) */
        app_say("LINKED", lk.name[0] ? lk.name : "DEVICE");
        if (lk.name[0] && !text_same(set.link_name, lk.name, sizeof set.link_name - 1u)) {
            text_cpy(set.link_name, lk.name, sizeof set.link_name);
            changed();
        }
        ui.redraw |= RG_BLOCKS;
    } else if (st != BLE_DEV_READY && lk.was == BLE_DEV_READY) {
        app_warn("LINK LOST", set.link_auto && !lk.off ? "NOT HEARD, LINKING AGAIN" : "NOT HEARD, K2 LINKS AGAIN");
        lk.t = plat_ms();
        ui.redraw |= RG_BLOCKS;
    } else if (st != lk.was)
        ui.redraw |= RG_BLOCKS;
    if (st != BLE_DEV_CONNECTING)
        lk.asked = 0u;
    if (st != lk.was)
        foot_dirty = 1u;
    lk.was = (uint8_t)st;
    if (here && lk.scanning) {           /* (the list as it fills, K1's count with it) */
        static uint8_t n_was;
        uint32_t n = link_found();
        ui.redraw |= RG_BLOCKS;
        if (n != n_was) {
            n_was = (uint8_t)n;
            foot_dirty = 1u;
        }
    }
}
static void link_value(int i, char *t)
{
    if (i == 0) {
        uint32_t n = link_found();
        if (!n)
            text_cat(t, "-");
        else {
            int_text((int32_t)(lk.row % n) + 1, t);
            text_cat(t, "/");
            int_text((int32_t)n, t + text_len(t));
        }
    } else if (i == 1)
        text_cat(t, plat_ble_device() == BLE_DEV_READY ? "LINKED" : plat_ble_device() == BLE_DEV_CONNECTING
                    ? "WAIT" : "OFF");
    else if (i == 2)
        text_cat(t, LINK_ROLE[link_role()]);
    else
        text_cat(t, set.link_auto ? "ON" : "OFF");
}
static void link_turn(int i, int32_t d)
{
    static const char *const NAME[4] = {"DEVICE", "LINK", "ROLE", "AUTO"};
    char t[24];
    if (i == 0) {
        uint32_t n = link_found();
        lk.row = (uint8_t)(n ? clamp((int32_t)lk.row + d, 0, (int32_t)n - 1) : 0);
        t[0] = 0;
        if (n)
            plat_ble_found((int)lk.row, t, 0);
        app_say("DEVICE", n ? t : "NONE FOUND");
        ui.redraw |= RG_BLOCKS;
        return;
    }
    if (i == 1) {
        lk.off = d < 0;
        if (d > 0 && plat_ble_device() != BLE_DEV_READY) {
            if (set.ble_off)
                app_warn("NOT LINKED", "TURN BLUETOOTH ON");
            else
                link_connect(lk.row);
        } else if (d < 0 && (plat_ble_device() == BLE_DEV_READY || plat_ble_device() == BLE_DEV_CONNECTING)) {
            plat_ble_disconnect();
            app_say("LINK", "LET GO");
        }
        ui.redraw |= RG_BLOCKS;
        return;
    }
    if (i == 2) {                        /* the ROLE: what goes out and what is followed, set at once */
        uint32_t r = (uint32_t)clamp((int32_t)(link_role() == LR_OWN ? LR_OFF : link_role()) + d, LR_OFF, LR_FOLLOW);
        set.clk_out = r != LR_OFF;       /* (FOLLOW too: it passes the clock on, never back where it comes from,
                                          * so a chain of FM-1s follows one leader) */
        set.midi_out = (uint8_t)(r == LR_LEAD ? set.midi_out | MO_NOTES : r == LR_OFF ? set.midi_out & ~MO_NOTES
                                 : set.midi_out);
        if (set.clk_in != (r == LR_FOLLOW)) {
            set.clk_in = r == LR_FOLLOW;
            if (!set.clk_in) {           /* (the tempo is the knob's again) */
                ext.i = ext.n = 0u;
                ext.run = 0u;
                ext.bpm = 0.0f;
            }
        }
    } else
        set.link_auto = d > 0;
    t[0] = 0;
    link_value(i, t);
    app_say(NAME[i], t);
    ui.redraw |= RG_BLOCKS;
    changed();
}
/* this FM-1's own Bluetooth name, as the others see it in their lists: "FM-1 " and four hex digits from the flash's
 * unique ID, fm1-base's way (device/bt_own.c own_addr, bt/ble/ble_host.c gap_name: the address's two low octets);
 * "" without an ID (then the radio made one up) */
static void link_me(char *t)
{
    static const char HEX[] = "0123456789ABCDEF";
    const uint8_t *u = plat_chip_uid();
    uint32_t h = 2166136261u, i = 1;
    t[0] = 0;
    while (u && i < 16u && u[i] == u[0])
        i++;
    if (!u || i >= 16u)
        return;
    for (i = 0; i < 16u; i++)
        h = (h ^ u[i]) * 16777619u;
    h ^= h >> 16;
    text_cat(t, "THIS ONE IS FM-1 ");
    for (i = 0; i < 4u; i++) {
        char c[2] = {HEX[h >> (12u - 4u * i) & 15u], 0};
        text_cat(t, c);
    }
}
static void draw_link(void)
{
    static const char *const ROLE_SAYS[4] = {"NOTHING SENT OR FOLLOWED", "SENDS ITS CLOCK AND NOTES",
                                             "FOLLOWS THE CLOCK, PASSES IT ON", "AS GLO MIDI AND CHANNEL SAY"};
    int st = plat_ble_device();
    uint32_t i, n = link_found();
    char t[40];
    cv_begin(240, 52, C_BLACK);
    cv_text(6, 2, &FONT_T, "LINK", C_GRAY);
    t[0] = 0;
    if (set.ble_off)
        text_cat(t, "BLUETOOTH IS OFF");
    else if (st == BLE_DEV_READY) {
        text_cat(t, "LINKED: ");
        text_cat(t, lk.name[0] ? lk.name : "DEVICE");
    } else if (st == BLE_DEV_CONNECTING)
        text_cat(t, "CONNECTING");
    else if (lk.scanning)
        text_cat(t, n ? "PICK ONE: K1, THEN K2" : "LOOKING");
    else
        text_cat(t, "NOT LINKED");
    cv_text(60, 2, &FONT_T, t, st == BLE_DEV_READY ? C_HI : C_WHITE);
    cv_text(6, 20, &FONT_T, "ROLE", C_GRAY);
    cv_text(60, 20, &FONT_T, LINK_ROLE[link_role()], link_role() == LR_OFF ? C_DIM : C_WHITE);
    cv_text(60, 32, &FONT_XS, ROLE_SAYS[link_role()], C_DIM);
    t[0] = 0;
    if (set.link_auto && set.link_name[0]) {
        text_cat(t, "AUTO: ");
        text_cat(t, set.link_name);
    }
    cv_text(6, 43, &FONT_XS, t, C_GRAY);
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);          /* the devices heard (the cursor's framed), or the other side's MIDI */
    if (st == BLE_DEV_READY || !lk.scanning) {
        cv_text(6, 4, &FONT_XS, st == BLE_DEV_READY ? "K2 LEFT LETS GO" : "THE OTHER CHOPPAH: ON, BLUETOOTH ON,",
                C_DIM);
        if (st != BLE_DEV_READY)
            cv_text(6, 16, &FONT_XS, "NOT ON ITS LINK PAGE (IT ADVERTISES)", C_DIM);
    } else
        for (i = 0; i < n && i < 3u; i++) {
            uint32_t k = lk.row >= 3u ? lk.row - 2u + i : i;
            int32_t y = 1 + (int32_t)i * 11;
            t[0] = 0;
            if (k >= n || !plat_ble_found((int)k, t, 0))
                continue;
            if (k == lk.row % n)
                cv_rect(6, y, 2, 10, C_HI);
            cv_text(12, y, &FONT_T, t, k == lk.row % n ? C_WHITE : C_GRAY);
        }
    link_me(t);                          /* (three or four in a chain: which one this is) */
    cv_text(6, 34, &FONT_XS, t, C_GRAY);
    cv_blit(0, 140);
}
static void global_value(int i, char *t)
{
    t[0] = 0;
    if (ui.gpage == GP_LINK) {
        link_value(i, t);
        return;
    }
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
    if (ui.gpage == GP_LINK) {
        link_turn(i, d);
        return;
    }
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

static void midi_time_text(uint32_t ms, char *out)
{
    uint32_t sec = ms / 1000u, min = ms / 60000u;
    char part[12];
    sec %= 60u;
    out[0] = 0;
    int_text((int32_t)min, part);
    text_cat(out, part);
    text_cat(out, ":");
    if (sec < 10u) text_cat(out, "0");
    int_text((int32_t)sec, part);
    text_cat(out, part);
}

/* the GLOBAL page's panel: Bluetooth, the clock coming in, the clock going out, MIDI through each port */
static void draw_global(const brk_status_t *st)
{
    if (ui.gpage == GP_LINK) {
        draw_link();
        return;
    }
    static const char *const PORT_NAME[NPORTS] = {"USB", "BT", "TRS"};
    char t[32], v[16];
    uint32_t p;
    int bs = plat_ble_state();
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
    cv_begin(240, 52, C_BLACK);          /* Bluetooth, the clock in, the clock out */
    cv_text(6, 2, &FONT_T, "BLUETOOTH", C_GRAY);
    t[0] = 0;
    text_cat(t, set.ble_off ? "OFF" : bs == BLE_STARTING ? "STARTING" : bs == BLE_FAILED ? "FAILED"
                : plat_ble_connected() ? "CONNECTED" : plat_ble_linked() ? "LINKING" : bs == BLE_READY
                ? "READY TO PAIR" : "OFF");
    cv_text(96, 2, &FONT_T, t, plat_ble_connected() ? C_HI : set.ble_off ? C_DIM : C_WHITE);
    if (!set.ble_off && !plat_ble_connected())
        cv_text(96, 13, &FONT_XS, "NAME: CHOPPAH ....", C_DIM);
    cv_text(6, 26, &FONT_T, "CLOCK IN", C_GRAY);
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
    cv_text(96, 26, &FONT_T, t, ext_active() ? C_HI : set.clk_in ? C_WHITE : C_DIM);
    cv_text(6, 40, &FONT_T, "CLOCK OUT", C_GRAY);
    t[0] = 0;
    if (!set.clk_out)
        text_cat(t, "OFF");
    else {                               /* (following a clock: not back to where it comes from) */
        uint32_t d = clock_dest();
        text_cat(t, "TO ");
        text_cat(t, (d & TO_USB) && (d & TO_BLE) ? "USB+BT" : d & TO_USB ? "USB" : d & TO_BLE ? "BT" : "NONE");
        text_cat(t, st->playing ? "  SENDING" : "  (WHILE PLAYING)");
    }
    cv_text(96, 40, &FONT_T, t, set.clk_out && st->playing ? C_HI : set.clk_out ? C_WHITE : C_DIM);
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);          /* MIDI through each port (lit: in the last 0.3 s), the pack's MIDI */
    cv_text(6, 4, &FONT_T, "MIDI", C_GRAY);
    for (p = 0; p < NPORTS; p++) {
        int32_t x = 96 + (int32_t)p * 48;
        int in = plat_midi_ago((int)p, 0) < 300u, out = p != PORT_TRS && plat_midi_ago((int)p, 1) < 300u;
        cv_rect(x, 2, 44, 18, C_BLOCK);
        cv_text(x + 4, 4, &FONT_T, PORT_NAME[p], in || out ? C_WHITE : C_DIM);
        cv_rect(x + 34, 5, 4, 4, in ? C_HI : C_LINE);        /* in */
        cv_rect(x + 34, 12, 4, 4, out ? C_HI : C_LINE);      /* out */
    }
    {                                    /* the pack's MIDI arrangement: its state, where it goes, how far */
        uint32_t count = pk_midi && pk_midi_len >= 16u ? rd32le(pk_midi + 4u) : 0u;
        uint32_t duration = pk_midi && pk_midi_len >= 16u ? rd32le(pk_midi + 8u) : 0u;
        uint32_t elapsed = midi_run ? plat_ms() - midi_start : midi_done ? duration : 0u;
        uint32_t shown = elapsed;
        int wants_bt = set.midi_to != 1u;
        int bt_ready = !wants_bt || (!set.ble_off && plat_ble_connected());
        int looping = pk_midi && (rd16le(pk_midi + 2u) & 1u);
        char info[48], tm[16], total[16], part[16];
        const char *state = pk_midi_invalid ? "INVALID" : !pk_midi ? "NONE" : midi_done ? "DONE" : midi_run ? (looping ? "LOOP" : "PLAYING") : "READY";
        if (looping && duration)
            shown %= duration;
        if (shown > duration && duration)
            shown = duration;
        midi_time_text(shown, tm);
        midi_time_text(duration, total);
        info[0] = 0;
        if (pk_midi_invalid)
            text_cat(info, "ITS MIDI CHUNK CAN'T BE READ");
        else if (!pk_midi)
            text_cat(info, "THE PACK HAS NO ARRANGEMENT");
        else if (wants_bt && !bt_ready)
            text_cat(info, set.ble_off ? "BLUETOOTH IS OFF" : "BLUETOOTH: PAIR A MIDI DEVICE");
        else if (midi_recovered && !midi_run && !midi_done)
            text_cat(info, "NOTES OFF SENT");
        else {
            int_text((int32_t)midi_ev, part);
            text_cat(info, part);
            text_cat(info, "/");
            int_text((int32_t)count, part);
            text_cat(info, part);
            text_cat(info, " EVENTS  ");
            int_text((int32_t)pk_midi_tracks, part);
            text_cat(info, part);
            text_cat(info, " TRACKS  ");
            text_cat(info, tm);
            text_cat(info, "/");
            text_cat(info, total);
        }
        cv_text(6, 26, &FONT_T, "PACK MIDI", C_GRAY);
        cv_text(96, 26, &FONT_T, state, pk_midi_invalid ? C_WHITE : pk_midi ? (midi_run ? C_HI : C_WHITE) : C_DIM);
        if (pk_midi)
            cv_text(170, 26, &FONT_T, MIDI_TO_NAME[set.midi_to % 3u], C_WHITE);
        cv_text(6, 39, &FONT_XS, info, pk_midi ? C_WHITE : C_DIM);
        if (pk_midi && duration) {       /* how far (in 32 bits: the device has no 64-bit division) */
            uint32_t pct = shown >= duration ? 100u : duration > 40000000u ? shown / (duration / 100u)
                           : shown * 100u / duration;
            cv_rect(6, 50, (int32_t)(228u * pct / 100u), 2, C_HI);
        }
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

static uint8_t sp_part;                  /* SPLIT's part on HOME's accordion: 0 MAIN, 1 B (B's own: as SEL + the knobs) */
static int sp_b(void) { return (ui.btn & 1u << B_SEL) || sp_part; }
static void split_turn(int i, int32_t d)
{
    char t[24];
    static const char *const SN[4] = {"SPLIT", "BREAK B", "BAR OF A", "BAR OF B"};
    static const char *const SS[4] = {"OPTION", "B TEMPO", "B PITCH", "B LEVEL"};
    uint32_t was = set.split | (uint32_t)set.split_b << 8 | (uint32_t)set.split_bars << 16 |
                   (uint32_t)set.split_mode << 24, was2 = set.split_opt | (uint32_t)set.split_tempo << 8 |
                   (uint32_t)(uint8_t)set.split_pitch << 16 | (uint32_t)(uint8_t)set.split_gain << 24;
    int32_t s = d > 0 ? 1 : -1;
    int sel = sp_b();
    if (sel) {                           /* B (or SEL + a knob): B's own settings, the mode's option */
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

/* SPLIT open on HOME's accordion, its rows from y: A and B, each its bar; MAIN: the mode (and whether it is in);
 * B: what B plays (its TEMPO, PITCH, LEVEL) */
static void split_body(int32_t y)
{
    char t[40], v[16];
    const brk_break_t *b = brk_get_break();
    uint32_t k, m = split_mode_now();
    int on = set.split != 0u;
    for (k = 0; k < 2u; k++) {
        int32_t yy = y + (int32_t)k * 13;
        cv_text(8, yy, &FONT_T, k ? "B" : "A", C_GRAY);
        cv_text(24, yy, &FONT_T, break_name(k ? split_b_of(set.brk) : set.brk), on ? C_HI : C_DIM);
        cv_text(186, yy + 1, &FONT_XS, set.split_bars >> k & 1u ? "ITS BAR 2" : "ITS BAR 1", C_DIM);
    }
    y += 26;
    t[0] = 0;
    if (sp_part) {                       /* B's TEMPO, PITCH, LEVEL */
        for (k = 1; k < 4u; k++) {
            split_sel_value((int)k, v);
            if (k > 1u)
                text_cat(t, "  ");
            text_cat(t, v);
        }
        cv_text(8, y, &FONT_T, "B PLAYS", C_GRAY);
    } else {
        text_cat(t, on ? SPM_NAME[m] : "OFF");
        if (on && m != SPM_BAR) {
            text_cat(t, " ");
            text_cat(t, split_opt_name(m, split_opt_now()));
        }
        cv_text(8, y, &FONT_T, "MODE", C_GRAY);
        if (on)
            cv_text(236 - text_w(&FONT_XS, b && b->split ? "ON" : "WAITING"), y + 1, &FONT_XS,
                    b && b->split ? "ON" : "WAITING", C_HI);
    }
    cv_text(64, y, &FONT_T, t, on ? C_WHITE : C_DIM);
    {                                    /* what the mode does, how the keys play it (B: what its knobs are) */
        static const char *const H[SPM_N][2] = {
            {"BAR 1 A, BAR 2 B. A KEY: LOOP ITS BAR", "SEL + KEY: BOTH. ONE OF EACH: LAYERED"},
            {"THE BEATS TAKE TURNS: A B A B, B A B A", "A KEY: LOOP ITS BAR. SEL + KEY: BOTH"},
            {"BAR 1: A'S GROOVE WITH B'S HITS", "BAR 2: B'S GROOVE WITH A'S HITS"},
            {"THE BARS IN THE PHRASE'S ORDER", "A KEY LATCHES. SEL + KEY: THE PHRASE"},
            {"A NEW BREAK B FROM THE BANK, ON THE BAR", "A KEY: LOOP ITS BAR. SEL + KEY: BOTH"}};
        cv_text(8, y + 20, &FONT_XS, sp_part ? "K1-K4: THE MODE'S OPTION, B'S TEMPO," : H[m][0], on ? C_GRAY : C_DIM);
        cv_text(8, y + 31, &FONT_XS, sp_part ? "PITCH AND LEVEL" : H[m][1], on ? C_GRAY : C_DIM);
    }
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
/* LOOP open on HOME's accordion, its rows from y: the break, its two bars' 16ths with the window lit */
static void loop_body(int32_t y)
{
    const bank_sset_t *ss = sset_of(set.brk);
    uint32_t k;
    cv_text(8, y, &FONT_T, break_name(set.brk), C_HI);
    for (k = 0; k < 32u; k++) {
        int in = ss && k >= ss->loop_start && k < (uint32_t)ss->loop_start + ss->loop_steps;
        cv_rect(8 + (int32_t)k * 7, y + 16, 6, 14, !ss || in ? C_BLOCK_HI : C_BLOCK);
        if (!(k & 3u))
            cv_rect(8 + (int32_t)k * 7, y + 32, 1, 4, k & 15u ? C_LINE : C_GRAY);
    }
    cv_text(8, y + 40, &FONT_XS, ss ? "SEL + A KNOB: AS THE PACK HAS IT" : "A PACK BREAK'S OWN LOOP: LOAD A PACK", C_DIM);
}

static void global_part(uint32_t g)      /* GLO (again: the next part) and SELECT on GLOBAL */
{
    ui.gpage = (uint8_t)g;
    ui.page = PG_GLOBAL;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    page_say();
}
