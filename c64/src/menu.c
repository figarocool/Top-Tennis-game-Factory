/* Top Tennis C64: every menu and full screen page, with the original's texts, order and pictures. Runs from the cartridge at $8000. */
#pragma code-name ("MENU")
#pragma rodata-name ("MENU")
#include "game.h"
static char nbuf[20] = { 0 };                     /* in the program area: the variable area is full */
/* ---------------------------------------------------------------- tournaments */
static const Str city[12] = { "SYDNEY", "MELBOURNE", "SAN FRANCISCO", "TOKYO", "BARCELONA", "PARIS", "LONDON", "MONTREAL", "NEW YORK", "STOCKHOLM", "MOSCOW", "FRANKFURT" };
static const u8 t_court[12] = { 2, 2, 2, 4, 1, 1, 3, 2, 2, 1, 1, 4 };
static const u8 t_final5[12] = { 0, 1, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0 };
static const Str courts[4] = { "CLAY", "HARD", "GRASS", "INDOOR" };
static const Str rounds[7] = { "", "1ST. ROUND", "2ND. ROUND", "3RD. ROUND", "QUARTERFINALS", "SEMIFINALS", "FINAL" };
static char *name_of(u8 i)                         /* database entry -> name, at most 18 characters, no trailing blanks */
{
    static u8 k; static u8 n;
    n = db[i].name;
    if (n >= 64) return save.me[n - 64];
    rc_to = nbuf; rc_off = (u16)n * 18; rc_bank = NAMEBANK; rc_len = 18; romcopy();
    k = 18; while (k && nbuf[k - 1] == ' ') --k; nbuf[k] = 0; return nbuf;
}
static void db_init(void)
{
    static u8 i;
    for (i = 1; i <= 64; ++i) {
        db[i].name = i - 1; db[i].pts = i <= 60 ? 240 - 4 * (i - 1) : 0; db[i].ctrl = 0;
        db[i].level = i < 11 ? 4 : i < 36 ? 3 : i < 55 ? 2 : 1;
    }
}
static void db_sort(void)
{
    static u8 i, j; static Db t;
    for (i = 2; i <= 64; ++i) { t = db[i]; for (j = i; j > 1 && db[j - 1].pts < t.pts; --j) db[j] = db[j - 1]; db[j] = t; }
}
static u8 simulate(u8 a, u8 b)
{
    static u8 p; p = b < a ? 6 : 4;
    if (db[a].level < db[b].level) p += 2; else if (db[b].level < db[a].level) p -= 2;
    return (u8)rnd(10) < p ? b : a;
}
static void copyname(char *d, const char *s) { static u8 k; for (k = 0; k < 18 && s[k]; ++k) d[k] = s[k]; d[k] = 0; }
static u8 sets(void) { return opt[O_SETS] == 0 ? 1 : opt[O_SETS] == 1 ? 0 : 2; }

/* ---------------------------------------------------------------- menus. '@' marks the letter shown in green, as in the original */
u8 cur; static u8 j; static u16 t;
static void item(u8 x, u8 y, Str s, u8 on)
{
    static u8 c; at(x, y);
    while ((c = *s++)) { tc = on ? YEL : CYN; if (c == '@') { c = *s++; if (!on) tc = GRN; } chr(c); }
}
/* pitch = rows between lines; 0 = one row, side by side. 255 = stop, or nothing done for 40 s when idle is set */
static u8 pick(const Str *it, u8 n, u8 x, u8 y, u8 pitch, u8 idle)
{
    static u8 i, l, x1;
    release(); t = 0;
    for (;;) {
        x1 = x;
        for (i = 0; i < n; ++i) { item(x1, y + i * pitch, it[i], i == cur); if (!pitch) x1 = tx + 2; }
        do {
            j = pad(); rnd(2); if (stopkey()) { release(); return 255; }
            if (l != frm) { l = frm; if (idle && ++t == 2000) return 254; }
        } while (!j);
        t = 0;
        if (j & 16) { release(); return cur; }
        if (j & 5) cur = cur ? cur - 1 : n - 1; else cur = cur + 1 < n ? cur + 1 : 0;
        step();
    }
}
#pragma code-name (push, "CODE")
/* a menu whose lines can be choices: v[i] = option number (255 = command), 26 letters wide */
typedef struct { Str name; u8 o, n; const Str *val; } Item;
static u8 form(const Item *it, u8 n, u8 x, u8 y, u8 w)
{
    static u8 i, k; static const Item *p; static Str s;
    release();
    for (;;) {
        for (i = 0; i < n; ++i) {
            p = it + i; item(x, y + i * 2, p->name, i == cur);
            if (p->val) { s = p->val[opt[p->o]]; k = x + w; { static Str q; q = s; while (*q) { ++q; --k; } } chr(' '); while (tx < k - 1) chr('.'); chr(' '); puts_(s); }
        }
        do { j = pad(); rnd(2); if (stopkey()) { release(); return 255; } } while (!j);
        p = it + cur;
        if (j & 1) cur = cur ? cur - 1 : n - 1; else if (j & 2) cur = cur + 1 < n ? cur + 1 : 0;
        else if (!p->val) { if (j & 16) { release(); return cur; } }
        else {
            i = opt[p->o]; if (j & 4) i = i ? i - 1 : p->n - 1; else i = i + 1 < p->n ? i + 1 : 0;
            opt[p->o] = i; if (p->o == O_MUSIC) music_set(i);
            release();
        }
        step();
    }
}

/* ---------------------------------------------------------------- dialog: PLAYER 1 NAME */
static const u8 keyrows[8] = { 0xfe, 0xfd, 0xfb, 0xf7, 0xef, 0xdf, 0xbf, 0x7f };
static const char keymap[65] = 
    "\b\r      " " WA ZSE " " RD CFTX" " YG BHUV" " IJ MKON" " PL     " "        " "      Q ";
static u8 key(void)                                   /* letter, 8 = delete, 13 = return, 0 = none */
{
    static u8 r, b, i; 
    for (r = i = 0; r < 8; ++r) { b = keyrow(keyrows[r]); for (j = 0; j < 8; ++j, ++i, b >>= 1) if ((b & 1) && keymap[i] != ' ') return keymap[i]; }
    return 0;
}
#define DLG COL(0,3)
static u8 ask_name(u8 p)                              /* 0 = cancelled */
{
    static u8 n, k, c; static char *s;
    s = save.me[p]; s[0] = 0; n = 0; k = 255;
    mesh(6, 11, 28, 8); text(12, 11, DLG, "PLAYER "); num(p + 1, 1); puts_(" NAME:");
    text(10, 16, COL(0,3), " OK = FIRE  "); text(23, 16, COL(0,3), " CANCEL "); 
    release(); while (key()) ;
    for (;;) {
        text(10, 13, COL(7,6), s); if (k != 255) { tc = COL(6,7); chr(k == 26 ? ' ' : 'A' + k); } else { tc = COL(2,2); chr(' '); } tc = COL(7,6); while (tx < 30) chr(' ');
        do { c = key(); if (c) break; j = pad(); rnd(2); if (stopkey()) { release(); return 0; } } while (!j);
        if (c) {
            if (c == 13) break;
            if (c == 8) { if (n) s[--n] = 0; } else if (n < 17) { s[n++] = c; s[n] = 0; }
            k = 255; while (key()) ; continue;
        }
        if (j & 16) { if (k < 26) { s[n++] = 'A' + k; s[n] = 0; } break; }
        if (j & 1) k = k >= 26 ? 0 : k + 1; else if (j & 2) k = k == 255 || !k ? 26 : k - 1;
        else if (j & 8) { if (n < 16) { s[n++] = k >= 26 ? ' ' : 'A' + k; s[n] = 0; release(); } }
        else if (n) { s[--n] = 0; release(); }
        step();
    }
    if (!n) copyname(s, p ? "PLAYER 2" : "PLAYER 1");
    release(); return 1;
}

#pragma code-name (pop)
#pragma code-name (push, "CODE")
void small(u16 x, u8 y, Str s, u8 n) { px = x; py = y; while (*s && n--) tiny(*s++); }
#pragma code-name (pop)
/* ---------------------------------------------------------------- tournament pages */
static Str ctrl(u8 i) { return !db[i].ctrl ? "COMPUTER" : "JOYSTICK 2"; }
static u8 play_draw(u8 a, u8 b)
{
    static u8 w, i, x; static Str s;
    i = save.id; showpic(PIC_VS + i);
    text(15, 0, CYN, "COMING NEXT"); s = rounds[save.round]; text(14, 24, CYN, s);
    text(0, 4, YEL, name_of(a)); s = name_of(b); x = 40; while (*s++) --x; text(x, 4, YEL, nbuf[0] && db[b].name < 64 ? nbuf : name_of(b));
    text(0, 9, GRN, "RANKING: "); num(a, 2); text(21, 9, GRN, "RANKING: "); num(b, 2);
    text(0, 11, GRN, "CONTROL: "); puts_(ctrl(a)); text(21, 11, GRN, "CONTROL: "); puts_(ctrl(b));
    anykey();
    copyname(names[0], name_of(a)); copyname(names[1], name_of(b));
    w = start_match(t_court[i - 1], db[a].ctrl, db[a].level, db[b].ctrl, db[b].level, opt[O_SETS] == 2 ? 2 : !(t_final5[i - 1] && save.round == 6));
    if (!g_quit) hof_run(1, i, save.round);
    return w == 1 ? a : b;
}
static void winner(u8 w)
{
    showpic(PIC_WIN); music_set(opt[O_MUSIC] ? 2 : 0);
    text(1, 22, YEL, "WINNER OF "); puts_(city[save.id - 1]); text(1, 24, YEL, name_of(w));
    anykey(); music_set(0);
}
static const Str cont[3] = { "@CONTINUE", "@SAVE", "@QUIT" };
static u8 ask(void)                                   /* 0 continue, 2 quit */
{
    static u8 k; cur = 0;
    for (;;) {
        k = pick(cont, 3, 19, 24, 0, 0);
        if (k == 255) k = 2;
        if (k != 1) return k;
        box(19, 24, 21, 1); text(19, 24, YEL, "SAVING..."); save.magic = 0x54;
        k = ksave(); text(19, 24, k ? RED : GRN, k ? "DISK ERROR" : "SAVED     "); anykey(); box(19, 24, 21, 1); cur = 0;
    }
}
static Str surname(u8 i) { static Str s, q; s = q = name_of(i); while (*q && *q != ' ') ++q; return *q && q[1] ? q + 1 : s; }
static const u8 runs[] = { DRAWRUNS }, drbank[12] = { DRAWBANKS }; static const u16 droff[12] = { DRAWOFFS };
/* the city behind the draw sheet */
static void city_back(void)
{
    static u8 i, n; static const u8 *p; static u16 c;
    p = runs; rc_bank = drbank[save.id - 1]; rc_off = droff[save.id - 1];
    for (i = 0; i < sizeof runs / 3; ++i) {
        c = *p++; c *= 40; c += *p++; n = *p++;
        if (rc_off + (u16)n * 9 > 8192) { ++rc_bank; rc_off = 0; }
        rc_to = (u8 *)0xE000 + c * 8; rc_len = n * 8; romcopy(); rc_off += rc_len;
        rc_to = (u8 *)0xC000 + c; rc_len = n; romcopy(); rc_off += n;
    }
}
/* the draw sheet: columns of the rounds played so far; hist = the players of rounds 2..6 */
static u8 draw_page(void)
{
    static u8 r, i, n, k, y, c, o; static u16 x; static u8 *m;
    showpic(PIC_DRAW); city_back(); o = 0; n = 32;
    for (r = 0; r <= save.round - 2; ++r) {
        x = (u16)r * 64 + 2; y = (6 << r) - 1;
        for (i = 0; i < n; ++i) {
            k = save.hist[o + i];
            if (db[k].ctrl) { m = (u8 *)0xC000 + ((y + 2) >> 3) * 40 + r * 8; for (c = 0; c < 8; ++c) m[c] = COL(7,2); }
            small(x, y, surname(k), 10);
            y += i & 1 ? (12 << r) - 6 : 6;
        }
        o += n; n >>= 1;
    }
    n = 0; { static Str q; q = city[save.id - 1]; while (*q++) ++n; } text(39 - n, 0, YEL, city[save.id - 1]);
    return ask();
}
/* plays from save.round on; 1 = quit */
static u8 run_tournament(void)
{
    static u8 p, a, b, w, n, o;
    showpic(PIC_CITY + save.id);
    text(0, 0, CYN, "TOURNAMENT N. "); num(save.id, 2);
    text(1, 22, YEL, city[save.id - 1]); text(1, 23, GRN, courts[t_court[save.id - 1] - 1]); puts_(" COURT");
    if (!anykey()) return 1;
    if (save.round == 1) { rc_to = br + 1; rc_off = 1152; rc_bank = NAMEBANK; rc_len = 64; romcopy(); for (p = 0; p < 62; ++p) save.hist[p] = 0; }
    for (; save.round < 7; ++save.round) {
        n = 64 >> (save.round - 1); o = 64 - n;                /* round 1: winners go to hist[0..31] */
        for (p = 1; p <= n; p += 2) {
            a = br[p]; b = br[p + 1];
            w = db[a].ctrl || db[b].ctrl ? play_draw(a, b) : simulate(b, a);
            db[w].pts += save.round < 5 ? 10 : 20;
            br[(p + 1) >> 1] = w; if (save.round < 6) save.hist[o + (p >> 1)] = w;
        }
        if (save.round == 6) break;
        ++save.round; a = draw_page(); --save.round;
        if (a == 2) return 1;
    }
    winner(br[1]); return 0;
}
static u8 ranking(void)
{
    static u8 i, y; static u16 x;
    showpic(PIC_RANK); tc = COL(7,2);
    for (i = 1; i <= 64; ++i) {
        x = i > 32 ? 163 : 3; y = ((i - 1) & 31) * 6 + 7;
        nbuf[0] = i < 10 ? ' ' : '0' + i / 10; nbuf[1] = '0' + i % 10; nbuf[2] = 0; small(x, y, nbuf, 2);
        small(x + 18, y, name_of(i), 18);
        { static u16 v; static u8 k; v = db[i].pts; nbuf[4] = 0; for (k = 4; k--; ) { nbuf[k] = v || k == 3 ? '0' + v % 10 : ' '; v /= 10; } } small(x + 126, y, nbuf, 4);
    }
    return anykey() ? 0 : 2;
}
static void season(void)
{
    static u8 q;
    for (;;) {
        q = run_tournament(); db_sort();
        if (q || !save.season || ++save.id > 12) break;
        save.round = 1;
        if (ranking() == 2) return;
    }
    if (save.season && save.id > 12) ranking();
}
static void begin_event(u8 id, u8 is_season)
{
    if (!ask_name(0)) return;
    db_init(); db[64].name = 64; db[64].ctrl = 1; save.id = id; save.round = 1; save.season = is_season;
    if (is_season && ranking() == 2) return;
    season();
}
static u8 keep[8] = { 0 };
/* a damaged file must not start a season with impossible values */
static u8 save_ok(void)
{
    static u8 i;
    if (save.magic != 0x54 || !save.id || save.id > 12 || !save.round || save.round > 6 || save.season > 1) return 0;
    for (i = 0; i < 65; ++i) if (db[i].name > 65 || db[i].level > 4 || br[i] > 64) return 0;
    if (opt[O_COURT] > 3 || opt[O_LEVEL] > 3 || opt[O_SETS] > 2 || opt[O_SPEED] > 2 || opt[O_P2] > 1 || opt[O_DELAY] > 2) return 0;
    for (i = 0; i < 62; ++i) if (save.hist[i] > 64) return 0;
    save.me[0][18] = save.me[1][18] = 0; return 1;
}
static void load_event(u8 x, u8 y)
{
    static u8 i;
    for (i = 0; i < 8; ++i) keep[i] = opt[i];
    for (i = 0; i < 62; ++i) save.hist[i] = 0;
    text(x, y, YEL, "LOADING...     "); save.magic = 0;
    if (kload() || !save_ok()) { text(x, y, RED, "NO SAVED GAME  "); for (i = 0; i < 8; ++i) opt[i] = keep[i]; anykey(); }
    else season();
}

/* ---------------------------------------------------------------- the menus */
static const Str m_main[6] = { "@PLAY", "@DEMO", "@TRAINING", "@OPTIONS", "@CREDITS", "@EXIT" };
static const Str m_tour[14] = { "@SYDNEY", "@MELBOURNE", "S@AN FRANCISCO", "@TOKYO", "@BARCELONA", "@PARIS", "LON@DON", "MON@TREAL", "@NEW YORK", "STOC@KHOLM", "MOSCO@W", "@FRANKFURT", "@LOAD TOURNAMENT", "@CANCEL" };
static const Str m_season[3] = { "@NEW SEASON", "@LOAD SEASON", "@CANCEL" };
static const Str levels[4] = { "BEGINNER", "AMATEUR", "PRO", "TOP" }, setsn[3] = { "3 SETS", "5 SETS", "1 SET" }, spd[3] = { "LOW", "NORMAL", "HIGH" }, onoff[2] = { "OFF", "100%" };
static const Str p2[2] = { "CPU", "JOYSTICK 1" }, delays[3] = { "SHORT", "MEDIUM", "LONG" };
static const Item m_play[8] = { { "@FRIENDLY MATCH", 255, 0, 0 }, { "@TOURNAMENT", 255, 0, 0 }, { "FULL @SEASON", 255, 0, 0 }, { "@CPU LEVEL", O_LEVEL, 4, levels },
    { "MATCH @LENGTH", O_SETS, 3, setsn }, { "C@OURT TYPE", O_COURT, 4, courts }, { "@HALL OF FAME", 255, 0, 0 }, { "@MAIN MENU", 255, 0, 0 } };
static const Item m_train[6] = { { "@SERVE TRAINING", 255, 0, 0 }, { "M@ACHINE TRAINING", 255, 0, 0 }, { "MACHINE @DELAY", O_DELAY, 3, delays }, { "@COURT TYPE", O_COURT, 4, courts }, { "SERVE P@OSITION: FIXED", 255, 0, 0 }, { "@MAIN MENU", 255, 0, 0 } };
static const Item m_opt[5] = { { "M@USIC VOLUME", O_MUSIC, 2, onoff }, { "SOUND @FX VOLUME", O_VOICE, 2, onoff }, { "@GAME SPEED", O_SPEED, 3, spd }, { "PLAYER @2", O_P2, 2, p2 }, { "@MAIN MENU", 255, 0, 0 } };
static void demo_match(void)
{
    demo = 1; copyname(names[0], "ANDREW SEAGAL"); copyname(names[1], "PETER PRESSMAN");
    start_match(opt[O_COURT] + 1, 0, 4, 0, 4, sets()); demo = 0;
}
static void friendly(void)
{
    if (!ask_name(0) || (opt[O_P2] && !ask_name(1))) return;
    copyname(names[0], save.me[0]);
    if (opt[O_P2]) copyname(names[1], save.me[1]);
    else { rc_to = names[1]; rc_off = (u16)(u8)rnd(63) * 18; rc_bank = NAMEBANK; rc_len = 18; romcopy(); names[1][18] = 0; for (j = 18; j && names[1][j - 1] == ' '; ) names[1][--j] = 0; }
    start_match(opt[O_COURT] + 1, 1, 1, opt[O_P2], opt[O_P2] ? 1 : opt[O_LEVEL] + 1, sets());
    if (!g_quit) hof_run(1, 0, 0);
}
static void tune(void) { if (!musicon && opt[O_MUSIC]) music_set(1); }
static void play_menu(void)
{
    static u8 k, at_; at_ = 0;
    for (;;) {
        tune(); showpic(PIC_PLAY); cur = at_; k = form(m_play, 8, 7, 5, 26); at_ = cur;
        if (k == 255 || k == 7) return;
        if (!k) friendly(); else if (k == 6) hof_run(0, 0, 0);
        else if (k == 1) { showpic(PIC_TOUR); cur = 0; k = pick(m_tour, 14, 12, 1, 1, 0); if (k < 12) begin_event(k + 1, 0); else if (k == 12) load_event(12, 13); }
        else { showpic(PIC_SEASON); cur = 0; k = pick(m_season, 3, 12, 12, 2, 0); if (!k) begin_event(1, 1); else if (k == 1) load_event(12, 14); }
    }
}
/* the twelve strokes of the ball machine: left/right changes the letter */
static u8 shot_menu(void)
{
    static u8 i, s; s = 0; showpic(PIC_MACH); release();
    for (;;) {
        for (i = 0; i < 14; ++i) {
            if (i == 12) item(1, 14, "C@ONTINUE", s == 12); else if (i == 13) item(1, 15, "@CANCEL", s == 13);
            else { item(1, 1 + i, "SHOT ", s == i); num(i + 1, 2); puts_("  "); chr('A' + shots[i]); }
        }
        do { j = pad(); if (stopkey()) { release(); return 0; } } while (!j);
        if (j & 1) s = s ? s - 1 : 13; else if (j & 2) s = s < 13 ? s + 1 : 0;
        else if (s > 11) { if (j & 16) { release(); return s == 12; } }
        else if (j & 4) shots[s] = shots[s] ? shots[s] - 1 : 11; else shots[s] = shots[s] < 11 ? shots[s] + 1 : 0;
        step();
    }
}
static void train_menu(void)
{
    static u8 k, at_, rot; at_ = rot = 0;
    for (;;) {
        tune(); showpic(PIC_TRAIN); if (rot) item(7, 14, "SERVE P@OSITION: ROTATIVE", 0); cur = at_; k = form(m_train, 6, 7, 6, 26); at_ = cur;
        if (k == 255 || k == 5) return;
        if (k == 4) { rot ^= 1; continue; }
        fixpos = rot ? 1 : 2; if (!k) serve_training(); else if (shot_menu()) machine_training();
        fixpos = 0;
    }
}
static void intro(void)
{
    static u8 p;
    for (p = PIC_LOGO; p <= PIC_BY; ++p) { showpic(p); for (t = 0; t < 180; ++t) { wait(1); rnd(2); if (pad() & 16) { release(); return; } } }
}
void menus(void)
{
    static u8 k, i;
    for (i = 0; i < 12; ++i) shots[i] = i;
    for (;;) {
        intro(); i = 0;
        for (;;) {
            tune(); showpic(PIC_MAIN); cur = i; k = pick(m_main, 6, 16, 12, 2, 1); i = cur;
            if (k == 255 || k == 5) break;
            if (!k) play_menu();
            else if (k == 1 || k == 254) demo_match();
            else if (k == 2) train_menu();
            else if (k == 3) { showpic(PIC_OPTIONS); cur = 0; form(m_opt, 5, 8, 5, 26); }
            else { showpic(PIC_CREDITS); text(13, 7, COL(14,0), "PORTING BY STEFANO BASILE"); anykey(); }
        }
        music_set(0);
    }
}
