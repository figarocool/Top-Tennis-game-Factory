#include "../src/core.h"
#include <string.h>
typedef struct { short v[24]; } St; St core_log[40001]; int core_n; static const unsigned char *inp;
extern unsigned short core_ids[];
static int id_of(int side){ return core_ids[p_spr[side]]+400*(p_id[side]-1); }
void sound(u8 i){}
void frame(void){ short*o=core_log[core_n].v; memset(o,0,48); o[0]=p_x[0];o[1]=p_y[0];o[2]=p_anim[0];o[3]=p_frame[0];o[4]=p_x[1];o[5]=p_y[1];o[6]=p_anim[1];o[7]=p_frame[1];o[8]=d_x;o[9]=d_y;o[10]=d_sy;o[11]=b_bounces;o[12]=b_dir;o[13]=b_h;o[14]=g_y;o[15]=o_sign;o[16]=id_of(0);o[17]=id_of(1);
  core_n++; g_now++; for(int s=0;s<2;s++) p_input[s]=inp[core_n*2+p_id[s]-1]; if(core_n>=40000) g_quit=1; }
void core_speed(int f){ set_speed(f); }
void core_start(int c,int ln,int lf,int hn,int hf,int bo3){ g_court=c; score_init(bo3); match_begin(hn,ln,hf,lf); }
int core_point(unsigned seed,const unsigned char*in){ g_seed=seed; core_n=0; inp=in; for(int s=0;s<2;s++) p_input[s]=in[p_id[s]-1]; return play_point(); }
void core_score(int*o){ o[0]=s_pts[0];o[1]=s_pts[1];o[2]=s_sets[0];o[3]=s_sets[1];o[4]=s_tb;o[5]=score_announce(); }
void core_after(int r){ after_point(r); }
