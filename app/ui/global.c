/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the GLOBAL page: MIDI clock, Bluetooth MIDI, pitch, snap, RESET ALL, the channel; and HOME's second part,
 * the split. (Part of app.c's unity: included there in order.) */
int app_link_sysex(const uint8_t *p, uint32_t n, uint32_t from);

static void reset_all(void);             /* (below, with the break's change) */
#define GPARTS 6u                        /* MIDI, PITCH, CHANNEL, LAYER, GROOVE, LINK */
#define GP_LINK 5u
static const char *const MO_NAME[3] = {"NOTES", "CC", "PC"};
/* the GLOBAL page's knobs: clock in, clock out, Bluetooth, where MIDI goes */
static const char *const MIDI_TO_NAME[3] = {"USB+BT", "USB", "BT"};
/* GLOBAL's LINK (7 Dec 2026): another CHOPPAH, or any Bluetooth MIDI device, linked over Bluetooth: the FM-1 connects
 * to it as the central (fm1-base's central, ble_central = 3: no pairing), MIDI both ways (TO_BLE goes to both).
 * The radio holds one thing at a time (bt/ble/ble_ll.c: advertising, scanning, initiating or one link), so an FM-1 that
 * scans can't be found. Two CHOPPAHs both on this page used to scan the whole time, neither advertising: they never
 * met, and a name heard just before the other began to scan was connected to forever (initiating has no timeout of its
 * own). Since 7 Dec 2026 the page links by itself (Laurens: "all automatic the moment you are on the page"):
 *   - the radio takes turns, a short scan (`LK_SCAN_MS`) then advertising for a random while (`LK_ADV_MS` + up to
 *     `LK_ADV_RND`), so two on the page hear each other within a few turns;
 *   - a scan that hears another FM-1 ("FM-1 XXXX", fm1-base's name) connects to it at once; a connect not up in
 *     `LK_CONN_MS` (plus a random bit, so two that connect to each other don't both give up together) is let go and the
 *     radio advertises a while before it scans again;
 *   - linked, the two say hello over the link (a SysEx of their own, `link_hello`: how long each has been on the page,
 *     its id, the flags) and agree who leads: **the one on the page first** (more than a second apart; else the
 *     higher id): LEAD (its clock and notes out), the other FOLLOW (the clock in). An FM-1 that answers off its LINK
 *     page is let go (no stranger's FM-1 is taken over); one that doesn't answer at all isn't a CHOPPAH on LINK.
 *   - the FM-1 that was connected to (the peripheral) learns the other's name from the hello and shows the link too;
 *     its K2 left asks the other to let go (`LK_BYE`).
 * K1 picks a device by hand (the scan stays on while you pick), K2 links / lets go, K3 the ROLE, K4 AUTO (link again
 * to the last one at power-on and when the link goes, off this page too). A chain of three or four needs links the
 * radio can't hold at once; FOLLOW still passes the clock on to its USB (clock_dest never sends back to ext.from). */
enum { LR_OFF, LR_LEAD, LR_FOLLOW, LR_OWN };
static const char *const LINK_ROLE[4] = {"OFF", "LEAD", "FOLLOW", "YOUR OWN"};
#define LK_SCAN_MS 1200u                 /* a turn's scan on the page */
#define LK_ADV_MS 1500u                  /* a turn's advertising on the page, at least, */
#define LK_ADV_RND 2000u                 /* and a random part on top */
#define LK_CONN_MS 3000u                 /* a connect given up after this (and up to 1.5 s more, random) */
#define LK_HELLO_MS 600u                 /* the hello sent again until it's answered, */
#define LK_HELLO_WAIT 4000u              /* for this long */
#define LK_SKIP_MS 20000u                /* an FM-1 that isn't a CHOPPAH on its LINK page: not tried again for this long */
#define LK_NO_ID (UINT16_MAX + 1u)        /* outside the 16-bit ID range; the chip ID wasn't available */
enum { LK_HELLO = 1, LK_BYE = 2 };       /* the link's SysEx: F0 7D 43 4C CMD ... F7 */
#define LKF_HERE 1u                      /* hello flags: on its LINK page, */
#define LKF_REPLY 2u                     /* an answer to the other's hello, */
#define LKF_CEN 4u                       /* the one that connected */
static struct {
    uint8_t row;                         /* the device the cursor is on (K1) */
    uint8_t scanning;                    /* we asked the radio to scan */
    uint8_t was;                         /* plat_ble_device last pass */
    uint8_t asked;                       /* a connect we asked for (to the name in name): 1 by hand, 2 the page's own,
                                          * 3 AUTO's */
    uint8_t off;                         /* K2 let it go: no linking by itself until K2 links, the page opens again or
                                          * the FM-1 restarts */
    uint8_t here;                        /* the page was on screen last pass */
    uint8_t hosted;                      /* plat_ble_linked last pass (something connected to us) */
    uint8_t peer;                        /* the other's a CHOPPAH: 0 not known, 1 our hello waits, 2 agreed */
    uint8_t cen;                         /* (with peer) we connected to it */
    uint8_t ph_scan;                     /* the turn: scanning (1) or advertising (0) */
    uint8_t sx_on, sx_bad;                /* a SysEx coming in from a link; overflow is discarded */
    uint16_t sx_n;
    uint8_t sx[600];
    uint16_t my_age;                     /* our time on the page as the hello said it (100 ms; kept for the link) */
    uint32_t sx_from;
    uint32_t here_t;                     /* when the page came on screen */
    uint32_t ph_t, ph_len;               /* the turn: when it began, how long it lasts */
    uint32_t conn_t, conn_len;           /* the connect asked for: when, its patience */
    uint32_t hello_t0, hello_t;          /* our hello: first sent, last sent */
    uint32_t pick_t;                     /* K1 turned (the scan stays on while you pick) */
    uint32_t rnd;
    uint32_t skip_t[4];
    char skip[4][15];                    /* FM-1s that answered off their page, or not at all */
    char name[21];                       /* the device asked for, then linked to (or, connected to, the other's) */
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
static uint32_t link_rand(uint32_t n)    /* 0 .. n - 1 (xorshift; seeded from the chip's id and the time) */
{
    uint32_t x = lk.rnd ? lk.rnd : 0x9E3779B9u ^ plat_ms();
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    lk.rnd = x;
    return n ? x % n : 0u;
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
static void link_set_role(uint32_t r)    /* OFF, LEAD or FOLLOW: what goes out and what is followed, set at once */
{
    set.clk_out = r != LR_OFF;           /* (FOLLOW too: it passes the clock on, never back where it comes from) */
    set.midi_out = (uint8_t)(r == LR_LEAD ? set.midi_out | MO_NOTES : r == LR_OFF ? set.midi_out & ~MO_NOTES
                             : set.midi_out);
    if (r != LR_OFF && set.midi_to == 1u)
        set.midi_to = 0u;                /* (MIDI TO USB alone would keep it off the link: USB+BT) */
    if (set.clk_in != (r == LR_FOLLOW)) {
        set.clk_in = r == LR_FOLLOW;
        if (!set.clk_in) {               /* (the tempo is the knob's again) */
            ext.i = ext.n = 0u;
            ext.run = 0u;
            ext.bpm = 0.0f;
        }
    }
    changed();
}
/* this FM-1's id as the others see it in their lists ("FM-1 " and four hex digits from the flash's unique ID,
 * fm1-base's way: device/bt_own.c own_addr, bt/ble/ble_host.c gap_name); 0x10000: no ID (the radio made one up) */
static uint32_t link_id(void)
{
    const uint8_t *u = plat_chip_uid();
    uint32_t h = 2166136261u, i = 1;
    while (u && i < 16u && u[i] == u[0])
        i++;
    if (!u || i >= 16u)
        return LK_NO_ID;
    for (i = 0; i < 16u; i++)
        h = (h ^ u[i]) * 16777619u;
    h ^= h >> 16;
    return h & 0xFFFFu;
}
static void link_hex(uint32_t id, char *t)   /* "FM-1 XXXX" (t: 10 bytes) */
{
    static const char HEX[] = "0123456789ABCDEF";
    uint32_t i;
    text_cpy(t, "FM-1 ", 10u);
    for (i = 0; i < 4u; i++)
        t[5u + i] = HEX[id >> (12u - 4u * i) & 15u];
    t[9] = 0;
}
static void link_me(char *t)
{
    uint32_t id = link_id();
    char h[10];
    t[0] = 0;
    if (id > 0xFFFFu)
        return;
    link_hex(id, h);
    text_cat(t, "THIS ONE IS ");
    text_cat(t, h);
}
static int link_skipped(const char *nm)
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (lk.skip[i][0] && plat_ms() - lk.skip_t[i] < LK_SKIP_MS && text_same(nm, lk.skip[i], 14u))
            return 1;
    return 0;
}
static void link_skip(const char *nm)
{
    uint32_t i, k = 0;
    for (i = 1; i < 4u; i++)
        if (lk.skip_t[i] < lk.skip_t[k])
            k = i;
    text_cpy(lk.skip[k], nm, sizeof lk.skip[k]);
    lk.skip_t[k] = plat_ms();
}
static void link_turn_adv(uint32_t ms)   /* the next turn: advertise this long, then scan */
{
    lk.ph_scan = 0u;
    lk.ph_t = plat_ms();
    lk.ph_len = ms;
}
static void link_connect(uint32_t i, uint32_t how)
{
    char nm[21];
    nm[0] = 0;
    if (!plat_ble_found((int)i, nm, 0) || plat_ble_connect((int)i)) {
        if (how == 1u)
            app_warn("NOT LINKED", "WAIT, THEN K2");
        return;
    }
    text_cpy(lk.name, nm, sizeof lk.name);
    lk.asked = (uint8_t)how;
    lk.scanning = 0u;                    /* (connecting stops the scan) */
    lk.conn_t = plat_ms();
    lk.conn_len = LK_CONN_MS + link_rand(1500u);
    app_say("LINK", "CONNECTING");
}
/* the link's own SysEx out, to the link it's for (TO_BLE_DEV: the one we connected to; TO_BLE_HOST: the one that
 * connected to us), USB-MIDI packets as fm1-base's queues take them */
static void link_sysex(const uint8_t *b, uint32_t n, uint32_t to)
{
    uint32_t i = 0;
    while (i < n) {
        uint32_t k = n - i > 3u ? 3u : n - i, cin = 4u, pkt;
        if (b[i + k - 1u] == 0xF7u)
            cin = 4u + k;                /* (5, 6, 7: the SysEx ends with 1, 2 or 3 bytes) */
        pkt = cin | (uint32_t)b[i] << 8 | (k > 1u ? (uint32_t)b[i + 1u] << 16 : 0u) |
              (k > 2u ? (uint32_t)b[i + 2u] << 24 : 0u);
        plat_midi_send(pkt, to);
        i += k;
    }
}
/* Pack replies return only to the BLE peer that issued the read request. */
static void link_reply_send(const uint8_t *b, uint32_t n, uint32_t to)
{
    link_sysex(b, n, to);
}
static uint32_t link_age(void)           /* our time on the page, 100 ms (0 off it) */
{
    uint32_t a = lk.here ? (plat_ms() - lk.here_t) / 100u : 0u;
    return a > 0x3FFFu ? 0x3FFFu : a;
}
static void link_hello(uint32_t reply, uint32_t to)
{
    uint32_t id = link_id() & 0xFFFFu;
    uint8_t b[13];
    b[0] = 0xF0u, b[1] = 0x7Du, b[2] = 0x43u, b[3] = 0x4Cu, b[4] = LK_HELLO;
    b[5] = (uint8_t)(lk.my_age >> 7 & 0x7Fu);
    b[6] = (uint8_t)(lk.my_age & 0x7Fu);
    b[7] = (uint8_t)(id >> 12 & 15u), b[8] = (uint8_t)(id >> 8 & 15u), b[9] = (uint8_t)(id >> 4 & 15u);
    b[10] = (uint8_t)(id & 15u);
    b[11] = (uint8_t)((lk.here ? LKF_HERE : 0u) | (reply ? LKF_REPLY : 0u) | (to == TO_BLE_DEV ? LKF_CEN : 0u));
    b[12] = 0xF7u;
    link_sysex(b, sizeof b, to);
}
static void link_bye(uint32_t to)
{
    static const uint8_t B[6] = {0xF0u, 0x7Du, 0x43u, 0x4Cu, LK_BYE, 0xF7u};
    link_sysex(B, sizeof B, to);
}
/* who leads: both on the page, the one there first (more than a second apart), else the higher id, else the one that
 * connected. Both sides work it out from the same two hellos, so they agree. 0: keep the roles (one of them off its
 * page: AUTO linking again, or a link by hand) */
static uint32_t link_decide(uint32_t th_age, uint32_t th_id, uint32_t th_fl)
{
    uint32_t me = link_id() & 0xFFFFu;
    int32_t d = (int32_t)lk.my_age - (int32_t)th_age;
    if (!lk.here || !(th_fl & LKF_HERE))
        return 0u;
    if (d > 10 || d < -10)
        return d > 0 ? LR_LEAD : LR_FOLLOW;
    if (me != th_id)
        return me > th_id ? LR_LEAD : LR_FOLLOW;
    return lk.cen ? LR_LEAD : LR_FOLLOW;
}
static void link_agree(uint32_t th_age, uint32_t th_id, uint32_t th_fl)
{
    uint32_t r = link_decide(th_age, th_id, th_fl);
    lk.peer = 2u;
    if (r && r != link_role()) {
        link_set_role(r);
        app_say("LINKED", r == LR_LEAD ? "THIS ONE LEADS" : "THIS ONE FOLLOWS");
    } else
        app_say("LINKED", lk.name[0] ? lk.name : "CHOPPAH");
    ui.redraw |= RG_BLOCKS;
    foot_dirty = 1u;
}
static void link_msg(void)               /* a whole SysEx from a link: F0 .. F7 in lk.sx */
{
    const uint8_t *b = lk.sx;
    uint32_t to = lk.sx_from;
    if (lk.sx_n < 6u || b[1] != 0x7Du || b[2] != 0x43u)
        return;
    if (b[3] == 0x48u) {
        uint32_t cmd = b[4] & 15u;
        /* Remote pack access is read-only until receiver-side approval exists. */
        if (cmd == 1u || cmd == 5u || cmd == 7u || cmd == 9u || cmd == 15u)
            (void)app_link_sysex(b + 1u, lk.sx_n - 2u, to);
        return;
    }
    if (b[3] != 0x4Cu)
        return;
    if (b[4] == LK_BYE) {                /* the other let go */
        lk.off = 1u;
        lk.peer = 0u;
        if (to == TO_BLE_DEV)
            plat_ble_disconnect();
        app_say("LINK", "THE OTHER LET GO");
        ui.redraw |= RG_BLOCKS;
        return;
    }
    if (b[4] != LK_HELLO || lk.sx_n < 13u)
        return;
    uint32_t age = (uint32_t)b[5] << 7 | b[6], id = (uint32_t)b[7] << 12 | (uint32_t)b[8] << 8 | (uint32_t)b[9] << 4 | b[10];
    uint32_t fl = b[11];
    if (to == TO_BLE_HOST) {             /* we were connected to: its hello first, ours back */
        if (lk.peer != 2u || lk.cen) {
            lk.cen = 0u;
            lk.my_age = (uint16_t)link_age();
            link_hex(id, lk.name);
            link_hello(1u, TO_BLE_HOST);
            link_agree(age, id, fl);
        } else
            link_hello(1u, TO_BLE_HOST); /* (its hello again: ours was lost) */
        return;
    }
    if (!(fl & LKF_REPLY)) {             /* (we connected, but it said hello first: answer) */
        link_hello(1u, TO_BLE_DEV);
        if (lk.peer == 2u)
            return;
    } else if (lk.peer == 2u)
        return;
    if (lk.asked == 2u && lk.here && !(fl & LKF_HERE)) {   /* found by the page, but not on its own: let it be */
        link_skip(lk.name);
        lk.peer = 0u;
        plat_ble_disconnect();
        app_say("NOT LINKED", "IT'S NOT ON ITS LINK PAGE");
        link_turn_adv(LK_ADV_MS);
        return;
    }
    lk.cen = 1u;
    link_agree(age, id, fl);
}
/* app_loop's MIDI in: a SysEx from a Bluetooth link, gathered (1: taken). Its packets' first byte is F0, then data
 * (or F7) until the F7 (the host's script gives every byte as a status: so read by bytes, not by CIN) */
static int link_sx(uint32_t pkt)
{
    uint32_t st = pkt >> 8 & 0xFFu, from = plat_midi_in_from(), i;
    if (st >= 0xF8u)
        return 0;                        /* (real time goes on, inside a SysEx too) */
    if (st == 0xF0u && (from & TO_BLE)) {
        lk.sx_on = 1u;
        lk.sx_bad = 0u;
        lk.sx_n = 0u;
        lk.sx_from = from;
    } else if (!lk.sx_on || !(st < 0x80u || st == 0xF7u))
        return lk.sx_on = 0u, 0;
    for (i = 0; i < 3u; i++) {
        uint32_t c = pkt >> (8u + 8u * i) & 0xFFu;
        if (lk.sx_n < sizeof lk.sx)
            lk.sx[lk.sx_n++] = (uint8_t)c;
        else
            lk.sx_bad = 1u;
        if (c == 0xF7u) {
            lk.sx_on = 0u;
            if (!lk.sx_bad)
                link_msg();
            break;
        }
    }
    return 1;
}
static void link_boot(void)              /* at the start: nothing asked, AUTO's first look soon */
{
    uint32_t id = link_id();
    lk.scanning = lk.was = lk.asked = lk.off = lk.here = lk.hosted = lk.peer = lk.sx_on = 0u;
    lk.name[0] = 0;
    lk.pick_t = plat_ms() - 6000u;
    lk.rnd = (id * 2654435761u) ^ plat_ms() ^ 0xA5A5u;
    link_turn_adv(500u + link_rand(1500u));
}
/* every frame: the turns (scan, advertise) while LINK is on screen (or AUTO looks for the last one), linking by
 * itself, the connect's patience, the hello, the link coming and going */
static void link_poll(void)
{
    uint32_t now = plat_ms();
    int st = plat_ble_device(), ready = !set.ble_off && plat_ble_state() == BLE_READY;
    int here = ui.page == PG_GLOBAL && ui.gpage == GP_LINK, hosted = plat_ble_linked();
    int busy = st == BLE_DEV_READY || st == BLE_DEV_CONNECTING || st == BLE_DEV_SEARCHING || hosted;
    int aut = set.link_auto && set.link_name[0] && !lk.off && !here;
    int want;
    if (here && !lk.here) {              /* the page opened: linking by itself again, a scan first */
        lk.here_t = now;
        lk.off = 0u;
        lk.skip[0][0] = lk.skip[1][0] = lk.skip[2][0] = lk.skip[3][0] = 0;
        lk.ph_scan = 1u;
        lk.ph_t = now;
        lk.ph_len = 600u + link_rand(800u);
    }
    lk.here = (uint8_t)here;
    if (!ready || busy) {                /* (no turns while linked, connecting or the radio not up: a scan soon
                                          * after) */
        link_turn_adv(busy ? 300u + link_rand(1200u) : 200u);
        want = 0;
    } else if (here && now - lk.pick_t < 6000u)
        want = 1;                        /* (K1 picking by hand: the list stays) */
    else if (here || aut) {
        if (now - lk.ph_t >= lk.ph_len) {
            lk.ph_scan = (uint8_t)!lk.ph_scan;
            lk.ph_t = now;
            lk.ph_len = lk.ph_scan ? (here ? LK_SCAN_MS : 2000u)
                                   : here ? LK_ADV_MS + link_rand(LK_ADV_RND) : 5000u + link_rand(4000u);
        }
        want = lk.ph_scan;
    } else
        want = 0;
    if (want != (int)lk.scanning) {
        plat_ble_scan(want);
        lk.scanning = (uint8_t)want;
    }
    if (lk.scanning && ((here && !lk.off) || aut)) {   /* linking by itself: another FM-1 (the page), the last one
                                          * by its name (AUTO) */
        uint32_t i, n = link_found();
        char nm[21];
        for (i = 0; i < n; i++) {
            nm[0] = 0;
            plat_ble_found((int)i, nm, 0);
            if (set.link_auto && set.link_name[0] && text_same(nm, set.link_name, sizeof set.link_name - 1u)) {
                link_connect(i, 3u);
                break;
            }
            if (here && !lk.off && text_same(nm, "FM-1 ", 5u) && nm[5] && !link_skipped(nm) && now - lk.pick_t >= 6000u) {
                link_connect(i, 2u);
                break;
            }
        }
    }
    st = plat_ble_device();
    if ((st == BLE_DEV_CONNECTING || st == BLE_DEV_SEARCHING) && lk.asked && now - lk.conn_t > lk.conn_len) {
        plat_ble_disconnect();           /* (it stopped advertising: it scans, or it went) */
        lk.asked = 0u;
        link_turn_adv(LK_ADV_MS + link_rand(LK_ADV_RND));   /* (it may connect to us meanwhile) */
        if (here)
            app_say("LINK", "NO ANSWER, LOOKING AGAIN");
        st = plat_ble_device();
    }
    if (st == BLE_DEV_READY && lk.was != BLE_DEV_READY) {   /* linked: said, remembered (AUTO's name), the hello */
        app_say("LINKED", lk.name[0] ? lk.name : "DEVICE");
        if (lk.name[0] && !text_same(set.link_name, lk.name, sizeof set.link_name - 1u)) {
            text_cpy(set.link_name, lk.name, sizeof set.link_name);
            changed();
        }
        lk.peer = 1u;
        lk.cen = 1u;
        lk.my_age = (uint16_t)link_age();
        lk.hello_t0 = now;
        lk.hello_t = now - LK_HELLO_MS;
        ui.redraw |= RG_BLOCKS;
    } else if (st != BLE_DEV_READY && lk.was == BLE_DEV_READY) {
        app_warn("LINK LOST", set.link_auto && !lk.off ? "NOT HEARD, LINKING AGAIN" : here && !lk.off
                 ? "NOT HEARD, LOOKING AGAIN" : "NOT HEARD, K2 LINKS AGAIN");
        if (lk.cen)
            lk.peer = 0u;
        ui.redraw |= RG_BLOCKS;
    } else if (st != lk.was)
        ui.redraw |= RG_BLOCKS;
    if (st == BLE_DEV_READY && lk.cen && lk.peer == 1u) {  /* our hello, until it's answered */
        if (now - lk.hello_t0 > LK_HELLO_WAIT) {
            lk.peer = 0u;
            if (lk.asked == 2u || (lk.here && !lk.asked && !set.link_auto)) {
                link_skip(lk.name);      /* (found by the page: an FM-1 that isn't a CHOPPAH on LINK) */
                plat_ble_disconnect();
                link_turn_adv(LK_ADV_MS);
                app_say("NOT LINKED", "NO CHOPPAH ANSWERED");
            }
        } else if (now - lk.hello_t >= LK_HELLO_MS) {
            lk.hello_t = now;
            link_hello(0u, TO_BLE_DEV);
        }
    }
    if (st != BLE_DEV_READY && st != BLE_DEV_CONNECTING && st != BLE_DEV_SEARCHING)
        lk.asked = 0u;
    if (!hosted && lk.hosted && !lk.cen && lk.peer) {   /* the one that connected to us went */
        lk.peer = 0u;
        app_warn("LINK LOST", here && !lk.off ? "NOT HEARD, LOOKING AGAIN" : "NOT HEARD");
        ui.redraw |= RG_BLOCKS;
    }
    if (hosted != (int)lk.hosted)
        ui.redraw |= RG_BLOCKS, foot_dirty = 1u;
    lk.hosted = (uint8_t)hosted;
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
static int link_up(void)                 /* linked to another (as the one that connected, or connected to by one) */
{
    return plat_ble_device() == BLE_DEV_READY || (lk.peer == 2u && !lk.cen && plat_ble_linked());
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
        text_cat(t, link_up() ? "LINKED" : plat_ble_device() == BLE_DEV_CONNECTING
                    || plat_ble_device() == BLE_DEV_SEARCHING ? "WAIT" : lk.off ? "OFF" : "AUTO");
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
        lk.pick_t = plat_ms();
        lk.row = (uint8_t)(n ? clamp((int32_t)lk.row + d, 0, (int32_t)n - 1) : 0);
        t[0] = 0;
        if (n)
            plat_ble_found((int)lk.row, t, 0);
        app_say("DEVICE", n ? t : "NONE FOUND");
        ui.redraw |= RG_BLOCKS;
        return;
    }
    if (i == 1) {
        int dev = plat_ble_device();
        lk.off = d < 0;
        if (d > 0 && !link_up()) {
            if (set.ble_off)
                app_warn("NOT LINKED", "TURN BLUETOOTH ON");
            else if (dev == BLE_DEV_CONNECTING || dev == BLE_DEV_SEARCHING)
                ;                        /* (on its way) */
            else if (plat_ble_linked())
                app_warn("NOT LINKED", "A COMPUTER HOLDS BLUETOOTH");
            else {
                if (link_found())
                    link_connect(lk.row, 1u);
                else
                    app_say("LINK", "LOOKING");
            }
        } else if (d < 0 && (dev == BLE_DEV_READY || dev == BLE_DEV_CONNECTING || dev == BLE_DEV_SEARCHING)) {
            if (dev == BLE_DEV_READY && lk.peer == 2u)
                link_bye(TO_BLE_DEV);
            plat_ble_disconnect();
            lk.peer = 0u;
            app_say("LINK", "LET GO");
        } else if (d < 0 && link_up()) { /* (connected to: the other one lets go) */
            link_bye(TO_BLE_HOST);
            lk.peer = 0u;
            app_say("LINK", "LET GO");
        }
        ui.redraw |= RG_BLOCKS;
        return;
    }
    if (i == 2)                          /* the ROLE */
        link_set_role((uint32_t)clamp((int32_t)(link_role() == LR_OWN ? LR_OFF : link_role()) + d, LR_OFF,
                                      LR_FOLLOW));
    else {
        set.link_auto = d > 0;
        changed();
    }
    t[0] = 0;
    link_value(i, t);
    app_say(NAME[i], t);
    ui.redraw |= RG_BLOCKS;
}
static void draw_link(void)
{
    static const char *const ROLE_SAYS[4] = {"NOTHING SENT OR FOLLOWED", "SENDS ITS CLOCK AND NOTES",
                                             "FOLLOWS THE CLOCK, PASSES IT ON", "AS GLO MIDI AND CHANNEL SAY"};
    int st = plat_ble_device(), up = link_up();
    uint32_t i, n = link_found();
    char t[40];
    cv_begin(240, 52, C_BLACK);
    cv_text(6, 2, &FONT_T, "LINK", C_GRAY);
    t[0] = 0;
    if (set.ble_off)
        text_cat(t, "BLUETOOTH IS OFF");
    else if (up) {
        text_cat(t, "LINKED: ");
        text_cat(t, lk.name[0] ? lk.name : "DEVICE");
    } else if (st == BLE_DEV_CONNECTING || st == BLE_DEV_SEARCHING)
        text_cat(t, "CONNECTING");
    else if (plat_ble_linked())
        text_cat(t, "A COMPUTER HOLDS BT");
    else if (lk.off)
        text_cat(t, n ? "PICK ONE: K1, THEN K2" : "NOT LINKED");
    else
        text_cat(t, "LOOKING FOR CHOPPAHS");
    cv_text(60, 2, &FONT_T, t, up ? C_HI : C_WHITE);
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
    cv_begin(240, 52, C_BLACK);          /* the devices heard (the cursor's framed), or what to do */
    if (up || !n || set.ble_off) {
        cv_text(6, 4, &FONT_XS, up ? "K2 LEFT LETS GO" : "OPEN LINK ON THE OTHER CHOPPAH TOO:", C_DIM);
        if (!up)
            cv_text(6, 16, &FONT_XS, "THE FIRST ONE HERE LEADS, IT LINKS ITSELF", C_DIM);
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
    link_me(t);                          /* (which one this is) */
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
