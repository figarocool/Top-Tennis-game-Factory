/* Match rules of Top Tennis in 8/16-bit C. Same results, frame by frame, as ../src (see tests/test_core.c). */
#include "core.h"
#include "../build/tables.h"
u8 p_anim[2], p_frame[2], p_tick[2], p_pos[2], p_cpu[2], p_human[2], p_id[2], p_spr[2], p_input[2], p_show[2];
u16 p_ta[2], p_tb[2];
s16 p_x[2], p_y[2];
s16 b_x, b_y, b_h; u8 b_bounces, b_dir, b_alive, b_show;
s16 d_x, d_y, d_sy;
s16 g_x, g_y, g_h, g_bounce_x, g_bounce_y;
u8 g_court, g_rally, g_outflag, g_first, g_quit, o_sign;
u16 g_now; u8 lim_a = 21, lim_b = 42; u32 g_seed = 1;
static s16 b_x0, b_y0, b_x1, b_y1, b_dx, b_dy, b_ypred;
static u8 b_amp, b_speed, b_t, b_xmajor, b_modeb, b_apex, b_sx, b_sy;
static u16 b_major, b_minor, b_err, b_steps, b_acc, b_acci, b_inc, b_inci;     /* acc = acci.acc in 16.16 */
static s32 b_slope; static u16 b_id;                 /* b_id: number of the current arc */
static s16 g_y1, g_first_x1, g_ypred; static u8 g_amp;

enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, SHOT = 16 };
enum { WAIT_SERVE = 21, TOSS = 22, IDLE = 24 };

u16 rnd(u8 n) { g_seed = g_seed * 134775813UL + 1; return (u16)(((g_seed >> 16) * n) >> 16); }
void set_speed(u8 fps) { lim_a = fps == 45 ? 15 : fps == 63 ? 21 : fps == 80 ? 27 : 33; lim_b = fps == 45 ? 30 : fps == 63 ? 42 : fps == 80 ? 53 : 66; }

/* ------------------------------------------------------------------ ball */
#ifdef __CC65__
u8 __fastcall__ arc(u8 t);                        /* asm: round(b_mulamp * sin(t)) */
extern u8 b_mulamp;
#pragma zpsym("b_mulamp")
#else
static u8 b_mulamp;
static u8 arc(u8 t) { return t == 90 ? b_mulamp : (u8)(((u32)b_mulamp * t_sin[t] + 32768u) >> 16); }
#endif
static u16 absw(s16 v) { return v < 0 ? -v : v; }
void ball_throw(u8 kind, s16 height, s16 amp, s16 y1, s16 x1, s16 y0, s16 x0)
{
    static u16 ax, ay, dist, ratio; static u8 phase, dur, lo, hi, mid; static u32 q;
    ++b_id; b_x0 = b_x = x0; b_y0 = b_y = y0; b_x1 = x1; b_y1 = y1;
    b_dx = x1 - x0; b_dy = y1 - y0; b_ypred = ((b_dy + 1) >> 1) + y1;
    ax = absw(b_dx); ay = absw(b_dy); b_sx = b_dx < 0; b_sy = b_dy < 0;
    b_xmajor = ax >= ay;
    if (b_xmajor) { b_major = ax; b_minor = ay; } else { b_major = ay; b_minor = ax; }
    b_err = b_major >> 1;
    b_speed = kind; b_bounces = 0; b_h = 0; b_amp = (u8)amp;
    phase = 90;
    if (height < amp) {
        q = (((u32)(u16)height << 16) + ((u8)amp >> 1)) / (u8)amp; phase = 0;
        if (q) {
            ratio = (u16)q; lo = 0; hi = 90;
            while (lo < hi) { mid = (u8)(lo + hi) >> 1; if (mid != 90 && t_sin[mid] < ratio) lo = mid + 1; else hi = mid; }
            phase = lo;
        }
    }
    dur = 180 - phase; dist = b_major + 1;
    b_modeb = dist < dur; b_steps = 0; b_t = phase; b_apex = phase > 90;
    b_acc = 0; b_acci = b_modeb ? 0 : phase;
    q = b_modeb ? (((u32)dist << 16) + (dur >> 1)) / dur : (((u32)dur << 16) + (dist >> 1)) / dist;
    b_inc = (u16)q; b_inci = (u16)(q >> 16);
    b_slope = b_dy ? ((s32)b_dx * 65536L) / b_dy : (s32)b_dx * 65536L;
}
static void ball_hit(u8 kind, s16 amp, s16 y1, s16 x1) { ball_throw(kind, b_h, amp, y1, x1, b_y, b_x); }
static void minor_step(void)
{
    b_err += b_minor;
    if (b_err >= b_major) {
        b_err -= b_major;
        if (b_xmajor) { if (b_sy) --b_y; else ++b_y; } else { if (b_sx) --b_x; else ++b_x; }
    }
}
static u16 divq(s16 v, u32 d) { return (u16)((((u32)absw(v) << 16) + (d >> 1)) / d); }
static void bounce(u8 live)
{
    static u8 count; static u32 dl, hl; static s16 x, y; static u8 h;
    count = b_bounces + 1;
    g_bounce_x = b_x + 3; g_bounce_y = b_y - 1;
    dl = g_rally && !b_dir ? 72090UL : g_court >= 2 ? 91750UL : 98304UL;
    hl = !live ? 65536UL : g_rally && b_dir ? 144179UL : g_court == 2 || g_court == 4 ? 117965UL : 131072UL;
    x = divq(b_dx, dl); if (b_sx) x = -x;
    y = divq(b_dy, dl); if (b_sy) y = -y;
    h = (u8)divq(b_amp, hl);
    ball_hit(b_speed + 1, h, b_y + y, b_x + x); b_bounces = count; sound(2);
}
u8 ball_step(u8 live)
{
    static u8 running, k, tc, ground; static s16 sy; static u16 r;
    running = 0;
    if (b_t > 180) {
        if (b_amp < 2) b_alive = 0; else { bounce(live); running = 1; }
    } else {
        b_mulamp = b_amp; b_h = arc(b_t);
        sy = b_y - b_h;
        if (b_x >= 10 && b_x <= 405 && b_y >= 10 && b_y <= 288 && sy >= 10 && sy <= 288 && b_bounces <= 2) {
            d_x = b_x; d_y = sy; d_sy = b_y; running = 1;
            for (k = 0; k < b_speed; ++k) {
                tc = b_t;
                b_acc += b_inc; if (b_acc < b_inc) ++b_acci; b_acci += b_inci;
                ground = 1;
                if (!b_modeb) { b_t = (u8)b_acci; if (b_acc & 0x8000) ++b_t; }
                else { ++b_t; r = b_acci; if (b_acc & 0x8000) ++r; ground = r > b_steps; if (ground) ++b_steps; }
                if (b_t > 180) { b_apex = 1; break; }
                if (ground) {
                    if (b_xmajor) { if (b_sx) --b_x; else if (b_major) ++b_x; } else if (b_sy) --b_y; else ++b_y;
                    if (b_minor) minor_step();
                }
            }
            b_apex = b_t > 90;
            if (tc != b_t || k) b_h = arc(tc);
        } else { if (b_bounces < 2) b_bounces = 2; b_alive = 0; }
    }
    g_x = b_x; g_y = b_y; g_h = b_h; g_amp = b_amp; g_y1 = b_y1;
    if (!b_bounces) g_first_x1 = b_x1;
    g_ypred = b_ypred;
    return running;
}
static u8 me;
static s16 x_at(s16 y)
{
    static s32 v; static s16 last[2]; static u16 of[2]; static s16 val[2];
    if (of[me] == b_id && last[me] == y) return val[me];          /* a 32-bit product is too slow for every frame */
    v = (s32)(y - b_y0) * b_slope + 32768L;
    of[me] = b_id; last[me] = y; val[me] = b_x0 + (s16)(v >> 16); return val[me];
}
void ball_net(void)
{
    if (b_alive || g_h >= 20) return;
    if (b_dir ? (g_y <= 151 || g_y >= 156) : (g_y <= 148 || g_y >= 153)) return;
    b_alive = 1; ball_hit(5, g_h, b_dir ? 155 : 149, g_x); sound(1);
}
u8 ball_out(void)
{
    static u8 in; static s16 w;
    in = b_dir ? g_bounce_y > (g_rally ? 119 : 92) : g_bounce_y < (g_rally ? 191 : 232);
    if (in) {
        w = g_bounce_y + 7; w = w < 0 ? t_line[0] : t_line[(u8)w];
        in = g_bounce_x < 209 ? g_bounce_x >= 129 - w : g_bounce_x <= 291 + w;
    }
    if (!in) sound(5);
    return !in;
}

/* ------------------------------------------------------------------ strokes */
enum { F_NONE, F_SERVE, F_DRIVE, F_LOB, F_DROP, F_SMASH, F_VOLLEY };
enum { NATURAL, CROSS, WIDE };
/* cc65 rounds negative halves down, the original towards zero */
static s16 half(s16 v) { return v < 0 ? -(s16)((u16)-v >> 1) : (s16)((u16)v >> 1); }
static s16 third(s16 v) { return v < 0 ? -(s16)((u16)-v / 3) : (s16)((u16)v / 3); }
void ball_shot(u8 a)
{
    static u8 fam, aim, back, power, up, lefth, speed; static s16 x, y, h, cross, wide, depth, c;
    fam = F_NONE; aim = NATURAL; back = power = 0;
    if (a == 23 || (a >= 29 && a <= 33)) {
        fam = F_SERVE; power = a >= 31; aim = a == 29 || a == 31 ? CROSS : a == 30 || a == 33 ? WIDE : NATURAL;
    } else if (a == 18 || a == 20 || (a >= 25 && a <= 28) || (a >= 58 && a <= 63)) {
        fam = F_DRIVE; power = a >= 58; back = a == 20 || a == 27 || a == 28 || a >= 61;
        if (power) aim = (u8)(a - 58) % 3; else if (a >= 25) aim = a & 1 ? CROSS : WIDE;
    } else if (a >= 34 && a <= 39) {
        fam = F_LOB; a -= 34; back = a >= 3; aim = a % 3; aim = aim == 1 ? NATURAL : aim == 0 ? CROSS : WIDE;
    } else if (a >= 40 && a <= 45) { fam = F_DROP; a -= 40; back = a >= 3; aim = a % 3; }
    else if (a >= 47 && a <= 49) { fam = F_SMASH; aim = a - 47; }
    else if (a >= 51 && a <= 53) { fam = F_VOLLEY; aim = a - 51; }
    else if (a >= 55 && a <= 57) { fam = F_VOLLEY; back = 1; aim = a - 55; }
    if (fam == F_NONE) return;
    up = !b_dir; x = b_x; lefth = x < 209;
    cross = up ? 209 + half(209 - x) : 418 - x;
    wide = up ? (x > 209 ? 280 : 140) : (x > 209 ? 310 : 110);
    depth = up ? third(g_y - 226) : half(g_y - 93);
    if (fam == F_SERVE) {
        c = (s16)g_amp - 5 - b_h; c = power ? c * 2 : half(c);
        if (c < -20) c = -20; if (c > 20) c = 20;
        if (up) { x = aim == CROSS ? 140 : aim == WIDE ? 200 : 165; if (lefth) x += 80; y = 122 + c; }
        else {
            if (aim == CROSS) x = lefth ? 215 : 120; else if (aim == WIDE) x = lefth ? 285 : 200; else x = lefth ? 250 : 160;
            y = 185 - c;
        }
        h = b_h; speed = power ? 3 : 2;
    } else {
        speed = fam >= F_SMASH ? 4 : power ? 3 : 2;
        h = fam == F_LOB ? 85 : fam == F_DROP ? (up ? 43 : 40) : fam == F_DRIVE ? 35 : b_h;
        if (fam == F_DROP) y = up ? 135 : 170;
        else if (fam >= F_SMASH) y = up ? 110 : 210;
        else y = depth + (fam == F_LOB ? (up ? 110 : 210) : (up ? 115 : 200));
        if (fam == F_DROP && !up) wide = b_x > 209 ? 305 : 115;
        if (aim == CROSS) x = cross;
        else if (aim == WIDE) x = wide;
        else if (fam != F_SMASH) {
            c = back ? 40 : -40;
            if (up && back && (fam == F_LOB || fam == F_DROP)) c = 50;
            if (!up) c = back ? -40 : 40;
            x += c;
            if (up && fam == F_DRIVE) {
                if (!back) { if (b_x > 240) x -= 20; }
                else { if (b_x > 220) x -= 20; if (b_x < 180) x += 20; }
            }
        }
    }
    b_dir = up; ball_hit(speed, h, y, x);
    sound(power || fam == F_SMASH ? 4 : 3);
}

/* ------------------------------------------------------------------ players */
static void select_frame(u8 i)
{
    static u8 f; static u16 e;
    e = t_mul10[p_anim[i]] + p_frame[i];
    f = i ? t_far[e] : t_near[e];
    if (f != 255) p_spr[i] = f;
}
static void restart(u8 i) { p_frame[i] = p_tick[i] = 1; p_anim[i] = t_startanim[p_pos[i]]; }
static void move_frame(u8 i)
{
    static s16 v; static u8 a;
    a = p_anim[i];
    v = p_x[i] + t_mx[a]; if (v < 20) v = 20; else if (v > 337) v = 337; p_x[i] = v;
    v = p_y[i] + t_my[a];
    if (i) { if (v > 145) v = 145; else if (v < 65) v = 65; } else { if (v > 280) v = 280; else if (v < 160) v = 160; }
    p_y[i] = v;
}
void player_reset(u8 i) { restart(i); p_x[i] = t_startx[p_pos[i]]; p_y[i] = t_starty[p_pos[i]]; }
void player_set_pos(u8 i, u8 pos) { p_pos[i] = pos; restart(i); select_frame(i); }
static void reset_all(void) { player_reset(1); player_reset(0); }
void swap_sides(void)
{
    static u8 t;
    t = p_pos[0]; p_pos[0] = p_pos[1]; p_pos[1] = t;
    t = p_cpu[0]; p_cpu[0] = p_cpu[1]; p_cpu[1] = t;
    t = p_human[0]; p_human[0] = p_human[1]; p_human[1] = t;
    t = p_id[0]; p_id[0] = p_id[1]; p_id[1] = t;
}
void apply_pos(u8 change_server, u8 change_ends)
{
    static u8 a;
    a = !change_ends ? 1 : change_server ? 3 : 2;
    p_pos[1] = t_swap[p_pos[1] * 3 + a]; p_pos[0] = t_swap[p_pos[0] * 3 + a];
}

static u8 c_start;                                  /* second result of the controllers */
static u8 top; static s16 mx, my;     /* player being controlled */
static u8 is_ready(u8 a) { return a == 17 || a == 19 || a == 46 || a == 50 || a == 54 || a == TOSS; }
static u8 old_a(void) { return (u16)(g_now - p_ta[me]) >= lim_a; }
static u8 old_b(void) { return (u16)(g_now - p_tb[me]) >= lim_b; }
static u8 run_side(u8 right)
{
    static u8 walk; walk = right ? 1 : 2;
    if (p_anim[me] == walk + 8) return walk + 8;
    if (p_anim[me] == walk) return old_a() ? walk + 8 : walk;
    p_ta[me] = g_now; return walk;
}
static u8 baseline(void) { return top ? my < 121 : my >= 180; }
static u8 prepare(s16 centre)
{
    static s16 pr; static u8 fore;
    if (g_h >= 61 && (top ? g_y <= 209 : g_y >= 106)) return 46;
    pr = x_at(my); fore = top ? pr < centre : pr > centre;
    if (baseline()) { p_tb[me] = g_now; return fore ? 17 : 19; }
    return fore ? 50 : 54;
}
static u8 group_of(u8 k)
{
    if (k & RIGHT) return g_x < 210 ? 2 : 1;
    if (k & LEFT) return g_x < 209 ? 1 : 2;
    return 0;
}
static u8 human(void)
{
    static u8 k, a, v, g, b, s, right;
    k = p_input[me]; a = p_anim[me]; c_start = 1;
    v = top && (k & DOWN) ? 2 : k & UP ? 1 : k & DOWN ? 2 : 0;
    if (k & SHOT) {
        if (a == WAIT_SERVE) return TOSS;
        if (is_ready(a)) { c_start = 0; return a; }
        return prepare(mx + (p_id[me] == 1 ? t_halfw1[p_spr[me]] : t_halfw2[p_spr[me]]));
    }
    if (a == WAIT_SERVE) { c_start = 0; return a; }
    if (a == TOSS) {
        if (!v) { c_start = 0; return TOSS; }
        s = v == 1 ? 32 : 23;
        if (k & LEFT) s = v == 1 ? 31 : 29; else if (k & RIGHT) s = v == 1 ? 33 : 30;
        return s;
    }
    g = group_of(k);
    if (a == 17 || a == 19) {
        b = a == 19 ? 3 : 0;
        if (v == 2) return 40 + b + (g == 1 ? 2 : g == 2 ? 1 : 0);
        if (v == 1) return g == 1 ? 36 + b : g == 2 ? 34 + b : 35 + b;
        if (old_b()) return 58 + b + (g == 1 ? 2 : g == 2 ? 1 : 0);
        b = b ? 2 : 0;
        return g ? 25 + b + (g == 1) : 18 + b;
    }
    if (is_ready(a)) return a + 1 + (g == 1 ? 2 : g == 2 ? 1 : 0);
    if (!(k & (LEFT | RIGHT))) { if (v) return v == 1 ? 3 : 4; c_start = 0; return IDLE; }
    right = k & RIGHT ? 1 : 0;
    if (!v) return run_side(right);
    return right ? (v == 1 ? 5 : 6) : (v == 1 ? 8 : 7);
}
static u8 cpu_toss(void)
{
    static u8 d;
    if (!b_apex || (u16)((s16)g_amp - 3) <= (u16)g_h) return TOSS;
    if ((p_cpu[me] & 8) && g_first) { d = (u8)rnd(10); return d == 6 ? 31 : d == 5 ? 33 : d == 4 ? 32 : TOSS; }
    if (!(p_cpu[me] & 12)) return 23;
    d = (u8)rnd(3); return d == 2 ? 29 : d == 1 ? 30 : 23;
}
static u8 cpu_release(void)
{
    static u8 a, gr, basic, late, d, hand, aim; static s16 m;
    a = p_anim[me]; gr = a == 17 || a == 19; hand = a == 19;
    basic = gr ? (hand ? 20 : 18) : a + 1; c_start = 1;
    if (g_outflag) return basic;
    d = gr ? (top ? 11 : 15) : a == 46 ? 15 : 12;
    m = top ? g_y - my : my - g_y;                       /* distance still to cover */
    if (m >= 0 && (u16)m >= d) { c_start = 0; return a; }
    if (!(p_cpu[me] & 3)) {
        if (top ? mx > 129 && mx < 281 : mx > 99 && mx < 311) return basic;
        return gr ? (hand ? 28 : 26) : basic + 2;
    }
    if (!gr) { d = (u8)rnd(3); return basic + (d == 2 ? 1 : d == 1 ? 2 : 0); }
    late = (p_cpu[me] & 2) && old_b();
    d = (u8)rnd(15);
    if (d >= 12) return 40 + (hand ? 3 : 0) + (14 - d);
    aim = d >= 8 ? 1 : d >= 4 ? 2 : 0;
    if (late) return 58 + (hand ? 3 : 0) + aim;
    if (hand) return aim ? 26 + aim : 20;
    return aim ? 24 + aim : 18;
}
static u8 recover(void)
{
    static s16 x; static u8 a, band;
    x = 190;
    if (top ? my >= 101 : my < 190) x = g_first_x1 < (top ? 140 : 160) ? 150 : g_first_x1 < (top ? 280 : 250) ? 190 : 220;
    band = top ? my >= 101 && my <= 144 : my > 162 && my < 220;
    a = IDLE;
    x = mx - x;
    if (x < -10) a = band ? (top ? 6 : 5) : 1;
    else if (x > 10) a = band ? (top ? 7 : 8) : 2;
    else if (band || (top ? my < 90 : my > 240)) a = top ? 4 : 3;
    c_start = a != IDLE; return a;
}
static u8 cpu(void)
{
    static u8 a, special, right, base, fore; static s16 dt, dy, d1;
    a = p_anim[me];
    if (a == WAIT_SERVE) { c_start = b_bounces >= 2; return c_start ? TOSS : WAIT_SERVE; }
    if (a == TOSS) { a = cpu_toss(); c_start = a != TOSS; return a; }
    if (is_ready(a)) return cpu_release();
    c_start = 0;
    if (g_outflag) return IDLE;
    if (b_dir != top) return g_rally ? IDLE : recover();
    dy = g_y - my;
    if (top) {
        if (g_y >= 200) return IDLE;
        special = !g_rally && my < 110 && g_y1 > 120 && g_y1 < 150;
    } else {
        if (g_y <= 115) return IDLE;
        special = 0;
        if (!g_rally && g_y1 > 150 && g_y1 < 190) { d1 = g_ypred - my; special = d1 < 0; }
    }
    dt = x_at(my) - mx; right = dt > 5 || mx < 21;
    c_start = 1;
    if (!right || (dt >= 51 && mx <= 336)) {
        if (special) return right ? (top ? 6 : 5) : (top ? 7 : 8);
        return run_side(right);
    }
    if (top ? dy < 40 || (my > 120 && g_y < 190) : dy > -40 || (my < 180 && g_y > 115)) {
        if ((top ? dy >= 0 : dy <= 0) && b_bounces < 2) return prepare(mx + 28);
        c_start = 0; return IDLE;
    }
    if (special) return top ? 4 : 3;
    if (top ? g_y >= 190 : g_y <= 150) { c_start = 0; return IDLE; }
    base = baseline(); d1 = g_y1 - my;
    if (base && !b_bounces && (top ? d1 < 10 : d1 > -10)) a = top ? 3 : 4;
    else {
        fore = top ? dt < 28 : dt > 28;
        a = base ? (fore ? 17 : 19) : (fore ? 50 : 54);
        if (base && !top) p_tb[me] = g_now;
    }
    if (top) p_tb[me] = g_now;
    return a;
}
void player_update(u8 i)
{
    static u8 a, rep, fin, loco, acc, n;
    a = p_anim[i]; rep = a == 21 || a == 24; fin = p_frame[i] >= 10; loco = a >= 1 && a <= 16; acc = fin || rep || loco;
    if (fin) { if (rep) p_frame[i] = p_tick[i] = 1; }
    else {
        if (++p_tick[i] > t_ticks[a]) { ++p_frame[i]; p_tick[i] = 1; }
        move_frame(i);
    }
    if (acc) {
        me = top = i; mx = p_x[i]; my = p_y[i];
        n = p_human[i] ? human() : cpu();
        if (!loco || a != n || p_frame[i] >= 10) {
            p_anim[i] = n;
            if (c_start) { p_frame[i] = p_tick[i] = 1; move_frame(i); }
        }
    }
    select_frame(i);
}
u8 player_hits(u8 i)
{
    static s16 x, y; static u8 a;
    if (p_frame[i] < 4 || b_alive) return 0;
    x = g_x - p_x[i]; if (x <= 0 || x >= 56) return 0;
    y = g_y - p_y[i]; a = p_anim[i];
    if (g_h <= 5) return 0;
    if (i) return y > -2 && y < 15 && g_h < 55 && (g_h < 40 || (a >= 47 && a <= 49));
    return y > -15 && y < 2 && g_h < 65 && (g_h < 50 || (a >= 47 && a <= 49));
}

/* ------------------------------------------------------------------ point */
void serve_side(u8 f, u8 practice)
{
    static s16 x; static u8 y, idle, op;
    op = !f;
    x = (f ? 170 : 188) + (p_pos[f] == (f ? 3 : 1) ? (f ? 54 : 67) : 0);
    y = f ? 93 : 230; idle = f ? 14 : 17; b_dir = f;
    while (!g_quit) {
        player_reset(f); ball_throw(2, idle, idle + 1, y, x, y, x);
        do {
            if (!ball_step(0)) ball_throw(2, 0, idle + 1, y, x, y, x);
            player_update(f); if (!practice) player_update(op);
            frame();
            if (g_quit) return;
        } while (p_anim[f] != TOSS);
        ball_throw(2, 15, 65, y, x, y, x);
        for (;;) {
            if (!ball_step(1) || b_bounces) break;
            player_update(f); if (!practice) player_update(op);
            if (p_anim[f] != TOSS && p_frame[f] > 4) { ball_shot(p_anim[f]); return; }
            frame();
            if (g_quit) return;
        }
    }
}
/* returns 0 point, 1 game, 2 set, 3 match */
u8 play_point(void)
{
    static u8 attempt, fault, outside, r, clean;
    g_outflag = g_quit = 0; attempt = fault = outside = 0;
    for (;;) {
        o_sign = 0; g_rally = 1; g_first = !attempt;
        serve_side(p_pos[1] == 3 || p_pos[1] == 4, 0);
        if (g_quit) break;
        fault = outside = g_outflag = 0;
        for (;;) {
            if (!ball_step(1)) break;
            ball_net();
            if (!outside && b_bounces == 1) outside = ball_out();
            if (b_alive) g_outflag = 1;
            if (outside) o_sign = 1;
            if (g_rally && (b_alive || outside)) fault = 1;
            if (!fault && !g_rally && !outside && b_bounces < 2 && player_hits(b_dir)) ball_shot(p_anim[b_dir]);
            player_update(1); player_update(0);
            if (b_bounces) g_rally = 0;
            frame();
            if (g_quit) break;
        }
        if (g_quit || !fault || attempt) break;
        reset_all(); ++attempt;
    }
    o_sign = 0;
    if (g_quit) return 0;
    clean = !fault && !outside && !g_outflag;
    r = clean == !b_dir ? 1 : 0;
    r = score_award(p_id[r]);
    sound(clean ? 7 : 8);
    return r;
}

/* ------------------------------------------------------------------ score */
u8 s_pts[2], s_games[2][5], s_sets[2], s_set, s_last, s_bo3, s_srv, s_tb;
void score_init(u8 bo3)
{
    static u8 i;
    for (i = 0; i < 5; ++i) s_games[0][i] = s_games[1][i] = 0;
    s_pts[0] = s_pts[1] = s_sets[0] = s_sets[1] = s_tb = 0; s_set = s_srv = s_last = 1; s_bo3 = bo3;
}
static u8 score_game(u8 w)
{
    static u8 l, set, before, other, won;
    l = w ^ 1; set = s_set - 1; before = s_games[w][set]; other = s_games[l][set];
    ++s_games[w][set]; s_srv = !s_srv; s_pts[0] = s_pts[1] = 0;
    won = before == 5 ? other < 5 : before > 5 && (u8)(before + 1) > (u8)(other + !s_tb);
    if (won) {
        if (before > 5) s_tb = 0;
        ++s_set; return ++s_sets[w] >= (s_bo3 == 1 ? 2 : s_bo3 ? 1 : 3) ? 3 : 2;
    }
    if (before == 5 && other == 6 && (s_bo3 == 2 || s_set < (s_bo3 ? 3 : 5))) s_tb = 1;
    return 1;
}
u8 score_award(u8 who)
{
    static u8 w, l, p;
    s_last = who; w = who - 1; l = w ^ 1; p = s_pts[w];
    if (s_tb) { ++p; s_pts[w] = p; return p >= 7 && p > (u8)(s_pts[l] + 1) ? score_game(w) : 0; }
    if (p < 40) { s_pts[w] = p == 30 ? 40 : p + 15; return 0; }
    if (p == 50) return score_game(w);
    if (s_pts[l] == 50) s_pts[l] = 40; else if (s_pts[l] == 40) s_pts[w] = 50; else return score_game(w);
    return 0;
}
u8 score_change_ends(void)
{
    static u8 n;
    if (s_set < 1 || s_set > 5) return 0;
    if (!s_tb) return (s_games[0][s_set - 1] + s_games[1][s_set - 1]) & 1;
    n = s_pts[0] + s_pts[1]; return n && n % 6 == 0;
}
u8 score_odd(void) { return (s_pts[0] + s_pts[1]) & 1; }
static u8 rank_of(u8 p) { return p == 0 ? 0 : p == 15 ? 1 : p == 30 ? 2 : p == 40 ? 3 : 9; }
u8 score_announce(void)
{
    static u8 a, b;
    a = s_pts[!s_srv]; b = s_pts[s_srv ? 1 : 0];
    if (a == 50 && b == 40) return 25;
    if (a == 40 && b == 50) return 26;
    a = rank_of(a); b = rank_of(b);
    return a == 9 || b == 9 || (!a && !b) ? 0 : 9 + a * 4 + b;
}
static const u8 cpu_flags[5] = { 0, 0, 5, 6, 10 };
void match_begin(u8 hn, u8 ln, u8 hf, u8 lf)
{
    p_human[0] = hn; p_human[1] = hf; p_cpu[0] = cpu_flags[ln]; p_cpu[1] = cpu_flags[lf];
    p_id[0] = 1; p_id[1] = 2; p_show[0] = p_show[1] = 1; b_alive = 0;
    player_set_pos(0, 1); player_set_pos(1, 8); reset_all();
}
/* After a point (r = its result): next service positions. Bit 0 = message CHANGE SIDE, bit 1 = CHANGE SERVE, bit 2 = TIEBREAK. */
u8 after_point(u8 r)
{
    static u8 m, ends;
    ends = score_change_ends(); m = ends && (r || s_tb) ? 1 : 0;
    if (r == 3) return m;
    if (r) {
        if (s_tb) m |= 4;
        apply_pos(ends, 1); if (ends) swap_sides();
    } else if (!s_tb) apply_pos(0, 0);
    else if (!ends) {
        if (!score_odd()) apply_pos(0, 0);
        else { apply_pos(0, 1); apply_pos(0, 0); m |= 2; s_srv ^= 1; }
    } else {
        if (!score_odd()) { apply_pos(1, 1); apply_pos(0, 1); }
        else { apply_pos(1, 1); m |= 2; s_srv ^= 1; }
        swap_sides();
    }
    reset_all(); return m;
}
/* ball machine, player on the near side */
void machine_throw(u8 shot)
{
    static u8 fam, aim; fam = shot / 3; aim = shot % 3;
    b_dir = 0;
    ball_throw(fam == 1 ? 3 : 2, 18, fam == 3 ? 82 : 40, fam == 2 ? 170 : 210,
               !aim ? 212 : aim == 1 ? (fam == 2 ? 130 : 110) : (fam == 2 ? 290 : 310), 93, 212);
}
