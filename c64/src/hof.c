/* Hall of fame: runs from its own cartridge bank at $8000. */
#pragma code-name ("MENU2")
#pragma rodata-name ("MENU2")
#include "game.h"
static const Str city[12] = { "SYDNEY", "MELBOURNE", "SAN FRANCISCO", "TOKYO", "BARCELONA", "PARIS", "LONDON", "MONTREAL", "NEW YORK", "STOCKHOLM", "MOSCOW", "FRANKFURT" };
/* ---------------------------------------------------------------- hall of fame: seven matches, kept on disk */
typedef struct { char n[2][19]; u8 g[10], id, round; } Hof;
Hof hof[7] = { { { "", "" }, { 0 }, 0, 0 } };
static u8 hof_ok = 0; static u8 j;
static const Str hround[7] = { "", "1ST. ROUND", "2ND. ROUND", "3RD. ROUND", "QUARTERFINALS", "SEMIFINALS", "FINAL" };
static void hof_row(u8 i, u8 on)
{
    static u8 y, p, s, v; static Hof *h; static char b[3];
    h = hof + i; y = 2 + i * 3; at(4, y); fillch = ' '; tc = on ? COL(0,7) : COL(3,6); scrub(24); at(4, y + 1); tc = COL(6,15); scrub(24); at(4, y + 2); scrub(24);
    if (!h->g[0] && !h->g[5]) return;
    y *= 8; small(34, y + 1, h->id ? city[h->id - 1] : (Str)"FRIENDLY MATCH", 20); if (h->id) { px += 6; small(px, y + 1, hround[h->round], 20); }
    for (p = 0; p < 2; ++p) {
        small(34, y + 9 + p * 8, h->n[p], 18);
        for (s = 0; s < 5; ++s) { if (s > 1 && !h->g[s] && !h->g[s + 5]) continue; v = h->g[p * 5 + s]; b[0] = v > 9 ? '0' + v / 10 : ' '; b[1] = '0' + v % 10; small(158 + s * 12, y + 9 + p * 8, b, 2); }
    }
}
static void hof_page(void)
{
    static u8 i, p;
    if (!hof_ok) {
        hof_ok = kfile = 1; if (kload()) hof[0].g[0] = hof[0].g[5] = 0; kfile = 0;
        for (i = 0; i < 7; ++i) { if (hof[i].id > 12 || hof[i].round > 6) hof[i].g[0] = hof[i].g[5] = 0; for (p = 0; p < 2; ++p) hof[i].n[p][18] = 0; }
    }
    showpic(PIC_HOF); for (i = 0; i < 7; ++i) hof_row(i, 0);
}
/* after a match won or lost to the end: up/down = line, fire = write it there, stop = no */
static void hof_offer(u8 id, u8 round)
{
    static u8 i, k, l; static Hof *h;
    hof_page(); text(1, 0, GRN, "SAVE RESULT IN HALL OF FAME?"); release(); i = 0;
    for (;;) {
        hof_row(i, 1);
        do { j = pad(); rnd(2); if (stopkey()) { release(); return; } } while (!j);
        if (j & 16) break;
        l = i; if (j & 1) i = i ? i - 1 : 6; else if (j & 2) i = i < 6 ? i + 1 : 0;
        if (l != i) hof_row(l, 0);
        step();
    }
    release(); h = hof + i;
    for (k = 0; k < 19; ++k) { h->n[0][k] = names[0][k]; h->n[1][k] = names[1][k]; }
    h->n[0][18] = h->n[1][18] = 0;
    for (k = 0; k < 5; ++k) { h->g[k] = s_games[0][k]; h->g[k + 5] = s_games[1][k]; }
    h->id = id; h->round = round; hof_row(i, 0);
    kfile = 1; k = ksave(); kfile = 0; text(1, 0, k ? RED : GRN, k ? "DISK ERROR                  " : "SAVED                       "); anykey();
}
void hof_main(u8 what, u8 id, u8 round) { if (what) hof_offer(id, round); else { hof_page(); anykey(); } }
