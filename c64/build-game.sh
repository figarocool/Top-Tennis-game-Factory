#!/bin/bash
# Builds build/toptennis.crt. usage: build-game.sh [--data] (--data also rebuilds the ROM data from ../data)
set -e
cd "$(dirname "$0")"; export PATH=$HOME/.local/opt/usr/bin:$PATH CC65_HOME=$HOME/.local/opt/usr/share/cc65 OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
[ "$1" = --data -o ! -f build/banks.pkl ] && python3 tools/pack.py
for f in core game menu hof; do cc65 -g -t none -Oirs -Cl $CDEFS -o build/$f.s src/$f.c; ca65 -g -t none -o build/$f.o build/$f.s; done
ca65 -g -t none -o build/sys.o src/sys.s; ca65 -o build/boot.o src/boot.s; ld65 -t none -o build/boot.bin build/boot.o 2>/dev/null || ld65 -C raw.cfg -o build/boot.bin build/boot.o
ld65 -C game.cfg -Ln build/game.lbl -m build/game.map -o build/game.bin build/sys.o build/core.o build/game.o build/menu.o build/hof.o $CC65_HOME/lib/none.lib
OUT=${OUT:-build/toptennis.crt} python3 tools/mkcrt.py
awk '/^(CODE|RODATA|DATA|BSS|MENU|MENU2|STARTUP|ZEROPAGE) /{print}' build/game.map
