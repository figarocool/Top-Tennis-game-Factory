#ifndef CORE_H
#define CORE_H
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16;
#ifdef __CC65__
typedef unsigned long u32; typedef long s32;
#else
typedef unsigned int u32; typedef int s32;
#endif
/* players are indexed by court side: 0 near, 1 top */
extern u8 p_anim[2], p_frame[2], p_tick[2], p_pos[2], p_cpu[2], p_human[2], p_id[2], p_spr[2], p_input[2], p_show[2];
extern u16 p_ta[2], p_tb[2];
extern s16 p_x[2], p_y[2];
extern s16 b_x, b_y, b_h; extern u8 b_bounces, b_dir, b_alive, b_show;
extern s16 d_x, d_y, d_sy;                       /* what is drawn: ball x, ball y, shadow y */
extern s16 g_x, g_y, g_h, g_bounce_x, g_bounce_y;
extern u8 g_court, g_rally, g_outflag, g_first, g_quit, o_sign;
extern u16 g_now; extern u8 lim_a, lim_b; extern u32 g_seed;
extern u8 s_pts[2], s_games[2][5], s_sets[2], s_set, s_last, s_bo3, s_srv, s_tb;
/* supplied by the platform */
void frame(void);                                /* one 1/63 s logic frame is over */
void sound(u8 id);
/* core */
u16 rnd(u8 n);
void set_speed(u8 fps);
void ball_throw(u8 kind, s16 height, s16 amp, s16 y1, s16 x1, s16 y0, s16 x0);
u8 ball_step(u8 live); void ball_net(void); u8 ball_out(void); void ball_shot(u8 anim);
void player_reset(u8 i); void player_set_pos(u8 i, u8 pos); void player_update(u8 i); u8 player_hits(u8 i);
void apply_pos(u8 change_server, u8 change_ends); void swap_sides(void);
void serve_side(u8 top, u8 practice); u8 play_point(void);
void score_init(u8 bo3); u8 score_change_ends(void); u8 score_odd(void); u8 score_announce(void); u8 score_award(u8 who);
void match_begin(u8 human_near, u8 lev_near, u8 human_far, u8 lev_far);
u8 after_point(u8 r); void machine_throw(u8 shot);
#endif
