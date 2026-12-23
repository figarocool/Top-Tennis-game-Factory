#!/bin/bash
# usage: tests/build-at.sh NAME [defs]: builds build/NAME.crt + .lbl from tests/at_c64.c in its own directory
set -e; cd "$(dirname "$0")/.."; export PATH=$HOME/.local/opt/usr/bin:$PATH CC65_HOME=$HOME/.local/opt/usr/share/cc65
D=build/$1.d; mkdir -p $D; for f in src/core tests/at_c64; do b=$(basename $f); cc65 -t none -Oirs -Cl $2 -o $D/$b.s $f.c; ca65 -t none -o $D/$b.o $D/$b.s; done
ld65 -C tests/at.cfg -Ln build/$1.lbl -o $D/game.bin build/sys.o $D/core.o $D/at_c64.o $CC65_HOME/lib/none.lib
OUT=build/$1.crt GAME=$D/game.bin python3 tools/mkcrt.py
