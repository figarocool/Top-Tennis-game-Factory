#ifndef SYS_H
#define SYS_H
#include "core.h"
extern u16 drops; extern u8 tx, ty, tc, frm, spron, hudon, musicon, saying, ready;
#pragma zpsym("tx") 
#pragma zpsym("ty")
#pragma zpsym("tc")
#pragma zpsym("frm")
#pragma zpsym("drops")
#pragma zpsym("spron")
#pragma zpsym("hudon")
#pragma zpsym("musicon")
#pragma zpsym("saying")
#pragma zpsym("ready")
extern u8 homebank; extern u16 rec_n; extern u8 rb[10];
#pragma zpsym("homebank")
#pragma zpsym("rec_n")
void rec_start(void); void rec_add(void); void __fastcall__ rec_get(u8 *at);
#define RECMAX 816
void timer_init(void); extern u8 barbusy, bartorn, barend, barblank[4], hudlim, bar_m, bmhi, mxhi; void __fastcall__ barrow(u8 row);
extern u8 kfile, pal, lastpic, z0, z1[2], py, fontpg, fillch; extern u16 px;
void render(void); void blank(void);
void __fastcall__ showpic(u8 n); void __fastcall__ restore(u8 n); void __fastcall__ chr(u8 c); void __fastcall__ tiny(u8 c); void __fastcall__ scrub(u8 n);
u8 __fastcall__ joy(u8 port); u8 __fastcall__ keyrow(u8 sel);
void __fastcall__ say(u8 id); void __fastcall__ sfx(u8 id); void quiet(void); void __fastcall__ music_set(u8 n);
extern void *rc_to; extern u16 rc_off; extern u8 rc_bank, rc_len; void romcopy(void);
u8 ksave(void); u8 kload(void);
enum { PIC_MAIN, PIC_COURT = 0, PIC_CITY = 4, PIC_WIN = 17, PIC_PLAY, PIC_TOUR, PIC_SEASON, PIC_TRAIN, PIC_OPTIONS, PIC_CREDITS, PIC_LOGO, PIC_BY, PIC_VS = 25, PIC_RANK = 38, PIC_DRAW, PIC_MACH, PIC_HOF };
#define F_TEXT 0x86
#define F_SCORE 0x89
#endif
