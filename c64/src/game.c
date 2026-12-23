/* Top Tennis C64: matches and training (this part stays in RAM). */
#include "game.h"
Save save;
u8 fixpos, shots[12] = { 0 };
char names[2][20] = { "", "" }; static u8 cost, fps, lastf ; static int bal; u8 lag; u16 ticks;
u8 demo;

/* ---------------------------------------------------------------- text */
void at(u8 x, u8 y) { tx = x; ty = y; }
void puts_(const char *s) { static u8 c; while ((c = *s)) { if (c >= 'a' && c <= 'z') c -= 32; chr(c); ++s; } }
void text(u8 x, u8 y, u8 c, const char *s) { at(x, y); tc = c; puts_(s); }
void num(u8 n, u8 w) {
    static char b[4]; static u8 k; b[3] = 0; k = 3;
    do { b[--k] = '0' + n % 10; n /= 10; } while (n);
    while (3 - k < w) b[--k] = ' ';
    puts_(b + k);
}
void box(u8 x, u8 y, u8 w, u8 h) { fillch = ' '; tc = WHT; while (h--) { at(x, y++); scrub(w); } }
void mesh(u8 x, u8 y, u8 w, u8 h) { fillch = 127; tc = MESH; while (h--) { at(x, y++); scrub(w); } fillch = ' '; }
void wait(u8 n) { static u8 l; while (n--) { l = frm; while (l == frm); } }

/* ---------------------------------------------------------------- input */
u8 stopkey(void) { return keyrow(0x7f) & 0x80; }
u8 pad(void) { static u8 j; j = joy(0) | joy(1); if (keyrow(0x7f) & 0x10) j |= 16; return j; }
void release(void) { while (pad() || stopkey()) ; }
/* one menu step per push; held down it repeats after a third of a second */
void step(void) { static u8 rep, n; n = rep ? 6 : 17; while (n && pad()) { wait(1); --n; } rep = !n; if (n) wait(2); }
/* fire = 1, stop = 0 */
u8 anykey(void) { release(); for (;;) { rnd(2); if (pad() & 16) { release(); return 1; } if (stopkey()) { release(); return 0; } } }

/* ---------------------------------------------------------------- frames */
void sound(u8 id)
{
    if (id <= 4) { sfx(id); return; }
    if (id == 9) { sfx(9); return; }
    if (opt[O_VOICE]) say(id);
}
static void rom(void *to, u8 len) { rc_to = to; rc_len = len; romcopy(); rc_off += len; }
static void sign(void)                             /* the OUT! sign over the net */
{
    static u8 shown, r;
    if (o_sign == shown) return;
    shown = o_sign;
    if (shown) { rc_bank = NAMEBANK; rc_off = SIGNOFF + (g_court - 1) * 160; }
    for (r = 12; r < 14; ++r) {
        if (!shown) { at(17, r); restore(8); continue; }
        rom((u8 *)0xE000 + 17 * 8 + r * 320, 64); rom((u8 *)0xC000 + 17 + r * 40, 8); rom((u8 *)0xD800 + 17 + r * 40, 8);
    }
}
static void controls(void)
{
    static u8 i;
    for (i = 0; i < 2; ++i) if (p_human[i]) {
        p_input[i] = joy(p_id[i] - 1);
        /* the space bar is player 1's fire too; it shares a line with the button in port 1 */
        if (p_id[i] == 1 && (keyrow(0x7f) & 0x10) && !(joy(1) & 16)) p_input[i] |= 16;
    }
}
static void ask_quit(void);
void frame(void)
{
    static u8 n;
    ++g_now; ++ticks; bal -= cost;
    if (bal < cost) {
        sign(); render(); if (b_show && !fixpos) rec_add();        /* training is not recorded */
        do { while (frm == lastf); n = frm - lastf; lastf = frm; if (n > 4) n = 4; while (n--) bal += fps; } while (bal < cost);
        if (bal > 4 * cost) { bal = 4 * cost; ++lag; }
        if (demo ? pad() & 16 || stopkey() : fixpos && stopkey()) g_quit = 1; else if (!hudon && stopkey()) ask_quit();
        if (keyrow(0xdf) & 2) { while (keyrow(0xdf) & 2); while (!(keyrow(0xdf) & 2) && !stopkey()); while (keyrow(0xdf) & 2); lastf = frm; }
    }
    controls();
}
static const u8 speeds[3] = { 45, 63, 80 };
static void begin(u8 court)
{
    music_set(0); g_court = court; showpic(court);
    fps = speeds[opt[O_SPEED]]; cost = pal ? 50 : 60; set_speed(fps); bal = cost; g_quit = o_sign = 0; b_show = 0; drops = 0;
    b_x = 0; render(); wait(2); spron = 0xff; lastf = frm;
}

/* ---------------------------------------------------------------- status bar: prepared whole, then slides over the court */
static u8 bartop = 223;
static void bar(void) { bmhi = 0x79; mxhi = 0x7e; mesh(0, 0, 40, 4); }      /* text now goes to the bar */
static void slide(u8 up)
{
    static u8 s, r, last, pre; bmhi = 0xe0; mxhi = 0xc0; last = pre = 0; s = up ? 247 : bartop + (bartop == 219 ? 2 : 4);    /* never a line 8n+1: the last two lines would stay black */
    if (up) {
        for (r = 0; r < 4; ++r) { barblank[r] = 1; for (last = 1; last < 39; ++last) if (((u8 *)0x7e00)[r * 40 + last] != MESH) barblank[r] = 0; }
        last = bar_m = 0; barrow(pre = 24);
    }
    for (;;) {
        wait(1); barbusy = 1; hudlim = s - 18; hudon = s; r = (s - 51) >> 3;
        if (r != last && (up || last || r != (bartop - 51) >> 3)) for (last = r, bar_m = 0; r < 25; ++bar_m, ++r) { if (r != pre) barrow(r); }
        barbusy = 0; r = *(u8 *)0xd012; if (!(*(u8 *)0xd011 & 0x80) && r < s && r > barend) barend = r;
        if (up) {
            if (s == bartop) break;
            s -= (s & 7) == 3 ? 4 : 2; r = (s - 53) >> 3;                       /* the row that comes next is prepared while it cannot be seen */
            if (r < last && r != pre && r > 20) { bar_m = 0; barrow(pre = r); }
        } else { if (s == 247) { wait(1); hudon = 0; break; } s += (s & 7) == 7 ? 4 : 2; }
    }
    lastf = frm;
}
#define hud_open() slide(1)
#define hud_close() slide(0)
static void ptext(u8 p)
{
    static u8 a, b; a = s_pts[p]; b = s_pts[p ^ 1];
    if (s_tb) { num(a, 2); return; }
    if (a == 0) puts_(b ? " 0" : "  "); else if (a == 40) puts_(b == 50 ? "  " : "40"); else if (a == 50) puts_(" A"); else num(a, 2);
}
static void shortname(Str s)                       /* ANDREW SEAGAL -> A. SEAGAL */
{
    static Str t; static u8 k; t = s; k = 14;
    while (*t && *t != ' ') ++t;
    if (*t && t[1]) { chr(*s); chr('.'); chr(' '); s = t + 1; k = 11; }
    while (*s && k--) chr(*s++);
}
#define FIELD COL(7,11)
static void board(void)
{
    static u8 p, i, y;
    fontpg = F_SCORE;
    for (p = 0; p < 2; ++p) {
        y = 1 + p; tc = FIELD; at(1, y); shortname(names[p]); while (tx < 16) chr(' ');
        tx = 17; chr(s_srv == !p ? '*' : ' '); tx = 19; ptext(p);
        for (i = 0; i < 5; ++i) { tx = 24 + i * 3; if (i < (s_bo3 == 1 ? 3 : s_bo3 ? 1 : 5)) num(s_games[p][i], 2); else puts_("  "); }
    }
    fontpg = F_TEXT;
}
static void idle(u8 n) { while (n-- && !g_quit) { player_update(1); player_update(0); frame(); } }
static void idle_voice(void) { static u8 k; k = 0; while (saying && !g_quit && ++k) idle(1); }
static void message(u8 snd, const char *a, const char *b)
{
    if (g_quit) return;
    bar(); text(1, 1, GRN, a); shortname(b); hud_open();
    idle_voice(); if (snd) sound(snd);
    idle(100); idle_voice(); hud_close();
}
/* RUN/STOP asks first, like ESC in the original */
static void ask_quit(void)
{
    static u8 k;
    bar(); text(1, 1, GRN, "QUIT MATCH? (Y/N)"); hud_open(); release();
    for (;;) { if (keyrow(0xf7) & 2) { k = 1; break; } if ((keyrow(0xef) & 0x80) || (pad() & 16) || stopkey()) { k = 0; break; } }
    release(); hud_close(); g_quit = k;
}

/* ---------------------------------------------------------------- replay of the last point: F3 while the score is shown */
static u8 k_x[8] = { 0 }, k_s[2] = { 0 };
static void replay(void)
{
    static u16 i, n, base; static u8 k, h;
    if (!rec_n) return;
    n = rec_n; base = 0; if (n > RECMAX) { base = n % RECMAX; n = RECMAX; }
    for (k = 0; k < 4; ++k) { k_x[k] = ((u8 *)p_x)[k]; k_x[k + 4] = ((u8 *)p_y)[k]; }
    k_s[0] = p_spr[0]; k_s[1] = p_spr[1];
    hud_close(); bartop = 239; bar(); fontpg = F_SCORE; text(1, 0, FIELD, "REPLAY"); text(14, 0, COL(13,11), "USE "); tc = FIELD; fontpg = F_TEXT; puts_("< >"); fontpg = F_SCORE; text(25, 0, FIELD, "STOP "); tc = COL(13,11); puts_("EXIT"); fontpg = F_TEXT; hud_open();
    release(); b_show = 1; i = 0;
    while (!stopkey() && !(pad() & 16)) {
        h = 0; rec_get((u8 *)0xA000 + (base + i) % RECMAX * 10);
        h = rb[9]; ((u8 *)p_x)[0] = rb[0]; ((u8 *)p_x)[1] = h >> 6 & 1; ((u8 *)p_x)[2] = rb[1]; ((u8 *)p_x)[3] = h >> 5 & 1;
        ((u8 *)p_y)[0] = rb[2]; ((u8 *)p_y)[1] = h >> 4 & 1; ((u8 *)p_y)[2] = rb[3]; ((u8 *)p_y)[3] = h >> 3 & 1;
        p_spr[0] = rb[4]; p_spr[1] = rb[5]; d_x = rb[6] | (h & 4 ? 256 : 0); d_y = h & 2 ? -99 : rb[7]; d_sy = h & 1 ? -99 : rb[8];
        render(); wait(1);
        k = pad(); if (k & 8) { if (i + 1 < n) ++i; } else if (k & 4) { if (i) --i; }
    }
    release(); b_show = 0; hud_close(); bartop = 223;
    for (k = 0; k < 4; ++k) { ((u8 *)p_x)[k] = k_x[k]; ((u8 *)p_y)[k] = k_x[k + 4]; }
    p_spr[0] = k_s[0]; p_spr[1] = k_s[1]; bar(); board(); hud_open();
}

/* ---------------------------------------------------------------- match: returns the winning player (1/2) */
static u8 play_match(void)
{
    static u8 r, m, a;
    lag = 0; ticks = 0;
    for (;;) {
        b_show = 1; rec_start(); r = play_point(); b_show = 0;
        if (g_quit) break;
        sign();
        if (r) message(26 + r, r == 1 ? "GAME " : r == 2 ? "GAME & SET " : "GAME, SET & MATCH ", names[s_last - 1]);
        if (g_quit) break;
        bar(); board(); hud_open(); idle(20); idle_voice();
        a = score_announce(); if (a) sound(a);
        for (a = 110; a-- && !g_quit; ) { idle(1); if (keyrow(0xfe) & 0x20) { replay(); a = 40; } }
        idle_voice(); hud_close();
        if (g_quit || r == 3) break;
        m = after_point(r);
        if (m & 4) message(30, "TIEBREAK", "");
        if (m & 1) message(0, "CHANGE SIDE", "");
        if (m & 2) message(0, "CHANGE SERVE", "");
        if (g_quit) break;
    }
    quiet(); blank(); release();
    if (g_quit) return p_human[0] ? p_id[1] : p_id[0];
    return s_last;
}
u8 start_match(u8 court, u8 h1, u8 l1, u8 h2, u8 l2, u8 sets)
{
    score_init(sets); match_begin(h1, l1, h2, l2); begin(court); return play_match();
}

/* ---------------------------------------------------------------- training */
static void help(const char *a, const char *b)
{
    bartop = 219; bar(); text(1, 1, GRN, a); text(1, 2, GRN, b); text(1, 3, YEL, "FIRE = START      RUN/STOP = MENU"); hud_open();
}
void serve_training(void)
{
    static u8 out;
    score_init(1); match_begin(1, 1, 0, 1); p_show[1] = 0; begin(opt[O_COURT] + 1);
    help("HOLD FIRE = TOSS THE BALL", "LET GO + UP/DOWN(+LEFT/RIGHT) = SERVE");
    if (anykey()) {
        hud_close(); bartop = 223; b_show = 1;
        while (!g_quit) {
            o_sign = 0; g_rally = 1; g_first = 1; g_outflag = 0; serve_side(0, 1); out = 0;
            while (!g_quit && ball_step(1)) {
                ball_net(); if (!out && b_bounces == 1) { out = ball_out(); o_sign = out; }
                player_update(0); if (b_bounces) g_rally = 0;
                frame();
            }
            if (fixpos < 2) apply_pos(0, 0); else player_reset(0);
        }
    }
    bartop = 223; o_sign = 0; b_show = 0; quiet(); blank(); release();
}
static const u8 waits[3] = { 25, 50, 75 };
void machine_training(void)
{
    static u8 k;
    static u8 fly, out, wait_; static u16 hits, balls;
    score_init(1); match_begin(1, 1, 0, 1); player_set_pos(0, 5); player_reset(0);
    p_spr[1] = 239; p_x[1] = 200; p_y[1] = 90; begin(opt[O_COURT] + 1);
    help("HOLD FIRE = PREPARE THE STROKE", "LET GO + DIRECTION = CHOOSE THE SHOT");
    if (anykey()) {
        hud_close(); bartop = 223; g_rally = g_outflag = 0; fly = out = 0; wait_ = waits[opt[O_DELAY]]; hits = balls = 0; k = 0;
        while (!g_quit) {
            if (!fly && !--wait_) { machine_throw(shots[k]); if (++k == 12) k = 0; b_show = 1; o_sign = out = 0; fly = 1; ++balls; sound(9); }
            if (fly && !ball_step(1)) { fly = 0; wait_ = waits[opt[O_DELAY]]; b_show = 0; }
            if (fly) {
                ball_net(); if (!out && b_bounces == 1) { out = ball_out(); o_sign = out; }
                if (!out && b_bounces < 2 && !b_dir && player_hits(0)) { ball_shot(p_anim[0]); ++hits; }
            }
            player_update(0); frame();
        }
    }
    bartop = 223; o_sign = 0; b_show = 0; quiet(); blank(); release();
}

/* the hall of fame has a bank of its own */
void hof_run(u8 what, u8 id, u8 round)
{
    rc_len = 1; rc_to = rb; rc_off = 0; rc_bank = NAMEBANK; homebank = MENUBANK2; romcopy(); hof_main(what, id, round); homebank = MENUBANK; rc_len = 1; rc_to = rb; rc_bank = NAMEBANK; romcopy();    /* back to the menus' bank */
}
void main(void) {
    timer_init(); fillch = ' '; opt[O_LEVEL] = opt[O_SPEED] = opt[O_MUSIC] = opt[O_VOICE] = opt[O_DELAY] = 1; menus(); }
