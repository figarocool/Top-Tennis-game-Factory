/* Differential test: whole matches played by the reference engine (../src) and by core.c, compared every frame. */
#include "../../src/gamecfg.h"
#include "../../src/dsimg.h"
#include "../../src/options.h"
#include "../../src/ui.h"
#include "../../src/matchflow.h"
#include "../../src/match.h"
#include "../../src/platform.h"
#include "../../src/video.h"
#include "../../src/player.h"
#include "../../src/sprites.h"
#include "../../src/pak.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { short v[24]; } St;
void core_start(int court,int ln,int lf,int hn,int hf,int bo3); int core_point(unsigned seed,const unsigned char *in); extern St core_log[]; extern int core_n;
void core_after(int r); void core_newgame(int r); void core_score(int *o); void core_speed(int);
static St ref[40000]; static unsigned char in[80000]; static int nref, inpoint, npoints, bad; static unsigned vt; static unsigned tst[32]; static unsigned seed=1, seed0, hseed=99; static int hum[2], maxp, frames, fpsv; static unsigned char cur[2];
uint16_t __wrap_rnd(uint16_t n){ seed=seed*134775813u+1; return (uint16_t)(((uint64_t)(seed>>16)*n)>>16); }
void __wrap_timer_start(int id){ tst[id]=vt; }
static void end_frame(void); static void setkeys(void){ for(int t=0;t<2;t++) for(int k=0;k<5;k++) keys[200+t*8+k]=(cur[t]>>k)&1; }
uint32_t __wrap_timer_elapsed(int id){ if(id==g_frame_timer){ end_frame(); return 0xffffffu; } return (vt-tst[id])*g_frame_period; }
static unsigned tt; uint32_t __wrap_timer_ticks(void){ return tt+=400000; }
void __wrap_video_wait_vsync(void){} void __wrap_plat_poll(void){} void __wrap_plat_sleep_ms(int m){}
int __wrap_snd_busy(void){return 0;} void __wrap_snd_play(int i){}
void __wrap_spr_render(int a,int b){} void __wrap_video_split_slide(int a,int b,int c){} void __wrap_video_fade_in(const Palette*p,int s){} void __wrap_video_fade_out(int s){}
static void roll(void){ for(int k=0;k<2;k++) if(hum[k]){ hseed=hseed*1103515245u+12345; if((hseed>>16)%9==0) cur[k]=(hseed>>20)&31; if((hseed>>24)%5==0) cur[k]&=~16; } }
static void end_frame(void){ if(inpoint){ TPlayer*a=pl_near[0],*b=pl_far[0]; short *o=ref[nref].v; memset(o,0,48);
   o[0]=spr[a->spr].x;o[1]=spr[a->spr].y;o[2]=a->anim;o[3]=a->frame;o[4]=spr[b->spr].x;o[5]=spr[b->spr].y;o[6]=b->anim;o[7]=b->frame;o[8]=spr[6].x;o[9]=spr[6].y;o[10]=spr[5].y;o[11]=ball.bounces;o[12]=ball.dir;o[13]=ball.h;o[14]=g_y;o[15]=spr[10].hidden?0:1;
   o[16]=spr[a->spr].id; o[17]=spr[b->spr].id; nref++; }
   vt++; roll(); setkeys(); in[nref*2]=cur[0]; in[nref*2+1]=cur[1]; if(nref>39990) exit(9); }
int __real_play_point(void);
int __real_score_award(TScore*s,int id);
static int lastr;
int __wrap_score_award(TScore *s,int id){ int r=lastr=__real_score_award(s,id);
   int cr=core_point(seed0,in); int o[20]; core_score(o); int ok=cr==r&&core_n==nref&&o[0]==s->pts[0]&&o[1]==s->pts[1]&&o[2]==s->sets[0]&&o[3]==s->sets[1]&&o[4]==s->tiebreak&&o[5]==score_announce_id(s);
   int n=core_n<nref?core_n:nref; for(int i=0;i<n;i++) if(memcmp(&ref[i],&core_log[i],36)){ ok=0; printf("DIFF point %d frame %d\n ref ",npoints,i); for(int j=0;j<18;j++)printf("%d ",ref[i].v[j]); printf("\n core"); for(int j=0;j<18;j++)printf("%d ",core_log[i].v[j]); puts(""); break; }
   if(getenv("VB")&&npoints>=atoi(getenv("VB"))) printf("p%d id%d r%d/%d pts %d-%d games %d-%d %d-%d %d-%d sets %d-%d set %d tb %d last-set core %d %d\n",npoints,id,r,cr,s->pts[0],s->pts[1],s->games[0][0],s->games[1][0],s->games[0][1],s->games[1][1],s->games[0][2],s->games[1][2],s->sets[0],s->sets[1],s->set,s->tiebreak,o[2],o[3]);
   if(!ok){ printf("BAD point %d r %d/%d frames %d/%d ann %d/%d\n",npoints,r,cr,nref,core_n,score_announce_id(s),o[5]); if(++bad>2) exit(1); }
   frames+=nref; core_after(r); if(++npoints>=maxp){ printf("OK points %d frames %d bad %d\n",npoints,frames,bad); exit(bad!=0); }
   inpoint=0; nref=0; return r; }
void __real_players_apply_pos(int a,int b);
static int first=1;
void __wrap_players_reset_all(void); void __real_players_reset_all(void);
/* serve_side starts a point: camera frames before it belong to the score display */
void begin_point(void);
void __real_spr_hide(int h);
void __wrap_spr_hide(int h){ __real_spr_hide(h); if(h==10&&pl_near[0]&&pl_far[0]&&nref==0) begin_point(); }
void __wrap_video_black(void){}
void begin_point(void){ nref=0; inpoint=1; for(int i=0;i<2;i++){ TPlayer*p=i?pl_far[0]:pl_near[0]; p->joy=0;p->nkeys=5; for(int k=0;k<5;k++) p->keys[k+1]=200+(p->id-1)*8+k; } setkeys(); seed0=seed; in[0]=cur[0]; in[1]=cur[1]; }
int main(int c,char**v){ int sd=atoi(v[2]),court=atoi(v[3]),l1=atoi(v[4]),l2=atoi(v[5]); hum[0]=atoi(v[6]);hum[1]=atoi(v[7]); maxp=atoi(v[8]); int bo3=atoi(v[9]); int sp=atoi(v[10]);
  snprintf(data_dir,512,"%s",v[1]); if(game_boot(v[1]))return 1; cursor_init();opt_defaults();ui_build();game_make_sprites(); seed=sd;hseed=sd*7+1;
  for(;;){ MatchSetup s; memset(&s,0,sizeof s); for(int i=0;i<4;i++){s.ctrl[i]=CTRL_CPU;s.cpu_level[i]=1;} s.cpu_level[0]=l1;s.cpu_level[1]=l2;s.human[0]=hum[0];s.human[1]=hum[1];
   s.court=court;s.best_of_3=bo3;s.speed=sp;strcpy(s.name1,"A");strcpy(s.name2,"B"); core_speed(sp==1?45:sp==3?100:63); core_start(court,l1,l2,hum[0],hum[1],bo3); matchflow_play(&s,0); }
}
