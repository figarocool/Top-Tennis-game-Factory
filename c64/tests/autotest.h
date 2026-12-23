/* The same points are played by the 6510 and by the PC; 16-bit checksums of every frame must match. */
u8 at_on = 0; u16 at_sum[24]; u16 at_n[24]; u8 at_done = 0; static u16 as, an; static u8 at_h; static u16 ai;
#ifdef __CC65__
#define LOGBASE ((s16 *)0x8000)
#else
s16 LOGBASE[8192];
#endif
#ifndef ATP
#define ATP 255
#endif
static s16 *lp;
void at_frame(void)
{
    if (at_done == ATP && an < 1000) { if (!an) lp = LOGBASE; lp[0] = p_x[0] | p_anim[0] << 9; lp[1] = p_y[0]; lp[2] = p_x[1] | p_anim[1] << 9; lp[3] = p_y[1]; lp[4] = d_x; lp[5] = d_y; lp[6] = d_sy; lp[7] = b_h; lp += 8; }
    ++g_now; ++an;
    as = (u16)(as << 1 | as >> 15) + p_x[0]; as ^= p_y[0]; as = (u16)(as << 1 | as >> 15) + p_x[1]; as ^= (u16)p_y[1] << 3;
    as += d_x; as ^= (u16)d_y << 5; as += d_sy; as ^= (u16)b_h << 7; as += p_spr[0]; as ^= (u16)p_spr[1] << 6; as += p_anim[0] + p_anim[1];
    if (at_h) { if (!(an & 7)) { ai = ai * 25173u + 13849u; p_input[0] = (u8)(ai >> 9) & 31; p_input[1] = (u8)(ai >> 4) & 31; } }
}
static void autotest(void)
{
    static u8 m, p, r, k;
    at_on = 1; k = 0;
    for (m = 0; m < 4; ++m) {
        g_seed = 1000 + m; g_now = 0; ai = 77 + m; at_h = m == 3; g_court = m + 1; set_speed(63); p_input[0] = p_input[1] = 0; g_quit = 0;
        score_init(1); match_begin(at_h, m == 1 ? 2 : 4, at_h, 4);
        for (p = 0; p < 6; ++p) { as = an = 0; r = play_point(); at_sum[k] = as + r; at_n[k] = an; ++k; ++at_done; after_point(r); }
    }
    at_on = 0;
}
