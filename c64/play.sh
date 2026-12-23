#!/bin/bash
# Avvia Top Tennis per Commodore 64 in VICE. Frecce = joystick in porta 2, SPAZIO = fuoco.
cd "$(dirname "$0")"
D=${XDG_DATA_HOME:-$HOME/.local/share}/toptennis-c64; mkdir -p "$D"
[ -f build/toptennis.crt ] || { echo 'Manca la cartuccia: ./make-c64.py CARTELLA (con i tuoi TENNIS.EXE e TENNIS.DAT) / build it first'; exit 1; }
[ -f "$D/salvataggi.d64" ] || c1541 -format "tennis,01" d64 "$D/salvataggi.d64" >/dev/null
# Joystick veri (USB): riconosciuti all'avvio. Uno solo = giocatore 2 (il giocatore 1 resta sulla tastiera); due = giocatori 1 e 2.
# Per scegliere a mano: GIOC1=.. GIOC2=.. ./play.sh  (2 = frecce e spazio, 3 = tastierino numerico, 4 = primo joystick, 5 = secondo)
N=$(ls /dev/input/js* 2>/dev/null | wc -l)
case $N in 0) A=2 B=3;; 1) A=2 B=4;; *) A=4 B=5;; esac
exec x64sc -default -addconfig "$PWD/tasti.vicerc" -pal -VICIIextpal -VICIIpalette colodore -VICIIfilter 1 -VICIIgamma 2700 -VICIIsaturation 800 \
  -joydev2 "${GIOC1:-$A}" -joydev1 "${GIOC2:-$B}" -8 "$D/salvataggi.d64" "$@" -cartcrt build/toptennis.crt
