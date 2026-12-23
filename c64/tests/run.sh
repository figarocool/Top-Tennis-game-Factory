#!/bin/bash
# Differential test against ../src. usage: tests/run.sh data_dir [points]
cd "$(dirname "$0")/.."; D=$1; N=${2:-400}
W=$(for f in rnd timer_start timer_elapsed timer_ticks video_wait_vsync plat_poll plat_sleep_ms snd_busy snd_play spr_render video_split_slide video_fade_in video_fade_out score_award spr_hide video_black; do printf -- '-Wl,--wrap=%s ' $f; done)
gcc -O2 -w -std=gnu11 -c -o build/core_pc.o src/core.c && gcc -O2 -w -std=gnu11 -Dg_x=c_g_x -c -o /dev/null src/core.c
# keep the core's symbols apart from the engine's
nm build/core_pc.o | awk '$2 ~ /[TDBRC]/{print $3" core_"$3}' > build/ren.txt; nm build/core_pc.o | awk '$1=="U"{print $2" core_"$2}' >> build/ren.txt
gcc -O2 -w -std=gnu11 -c -o build/glue.o tests/core_glue.c || exit 1
objcopy --redefine-syms=build/ren.txt build/core_pc.o; grep -v 'core_core_' build/ren.txt > build/ren2.txt; objcopy --redefine-syms=build/ren2.txt build/glue.o
gcc -O2 -w -std=gnu11 $(sdl2-config --cflags) $W -o build/test_core tests/test_core.c build/glue.o build/core_pc.o build/ids.c $(ls ../build/*.o | grep -v 'main.o\|assetview.o') $(sdl2-config --libs) -lm || exit 1
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
#        seed court level level human human bo3 speed
i=0; [ "$N" = build ] && exit; while read a; do timeout 50 build/test_core $D ${a% * *} $N ${a#* * * * * * } > build/t$i.log 2>&1 & i=$((i+1)); done <<'T'
1 1 4 4 0 0 1 2
2 2 4 4 0 0 0 2
3 3 3 4 0 0 1 2
4 4 4 2 0 0 1 2
5 1 1 3 0 0 0 2
6 2 4 4 1 0 1 2
7 3 2 4 0 1 1 2
8 4 4 4 1 1 1 2
9 1 4 3 0 0 1 1
10 2 3 4 1 0 1 3
T
wait; tail -qn4 build/t?.log
