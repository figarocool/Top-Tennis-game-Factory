#include "../src/sys.h"
#include "autotest.h"
u8 save[8], hof[8];
void sound(u8 i) { }
void frame(void) { at_frame(); }
void main(void) { autotest(); for (;;) ; }
