/* shared by game.c (matches, in RAM) and menu.c (menus, in a cartridge bank at $8000) */
#ifndef GAME_H
#define GAME_H
#include "sys.h"
#include "../build/rom.h"
#define COL(f,b) ((f) << 4 | (b))
#define MESH COL(3,11)
enum { YEL = COL(7,0), WHT = COL(1,0), GRY = COL(12,0), GRN = COL(13,0), RED = COL(10,0), CYN = COL(3,0) };
typedef struct { u16 pts; u8 name, level, ctrl; } Db;
typedef struct { u8 magic, id, round, season; Db db[65]; u8 br[65]; char me[2][19]; u8 opt[8]; u8 hist[62]; } Save;
extern Save save;
#define db save.db
#define br save.br
#define opt save.opt
enum { O_COURT, O_LEVEL, O_SETS, O_SPEED, O_MUSIC, O_VOICE, O_P2, O_DELAY };
typedef const char *Str;
extern char names[2][20]; extern u8 demo, fixpos, shots[12];
void at(u8 x, u8 y); void puts_(const char *s); void text(u8 x, u8 y, u8 c, const char *s); void num(u8 n, u8 w);
void box(u8 x, u8 y, u8 w, u8 h); void mesh(u8 x, u8 y, u8 w, u8 h); void wait(u8 n);
u8 stopkey(void); u8 pad(void); void release(void); void step(void); u8 anykey(void);
u8 start_match(u8 court, u8 h1, u8 l1, u8 h2, u8 l2, u8 sets);
void serve_training(void); void machine_training(void);
void menus(void);
void small(u16 x, u8 y, Str s, u8 n);
void hof_run(u8 what, u8 id, u8 round); void hof_main(u8 what, u8 id, u8 round);
#endif
