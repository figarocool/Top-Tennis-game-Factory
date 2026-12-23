#include <stdio.h>
#include "../src/core.h"
#include "autotest.h"
void sound(u8 i){} void frame(void){ at_frame(); }
int main(void){ autotest(); if(ATP<255) for(int i=0;i<8000;i++) fprintf(stderr,"%d\n",(int)LOGBASE[i]); for(int i=0;i<24;i++) printf("%04x %d\n",at_sum[i],at_n[i]); }
