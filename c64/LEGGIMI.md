# Top Tennis per Commodore 64

Cartuccia da 1 MB (Magic Desk) per C64 PAL, ricavata dalla versione in C di `../src`.

    ./make-c64.py CARTELLA     costruisce la cartuccia dai tuoi TENNIS.EXE e TENNIS.DAT (servono cc65, numpy, Pillow)
    ./play.sh                  avvia il gioco in VICE
    ./build-game.sh --data     ricostruisce tutto, dati compresi (build/toptennis.crt)
    ./build-game.sh            ricompila solo il programma
    tests/run.sh [dati] [punti]   confronta la logica con il motore originale
    tests/build-at.sh NOME     programma di prova: stessi punti su C64 e PC

## Comandi (joystick in porta 2; il secondo giocatore usa la porta 1)

- **Servizio**: tieni premuto fuoco per alzare la palla, lascia e scegli la direzione.
- **Colpo**: tieni premuto fuoco per preparare, lascia e scegli la direzione.
- **P** pausa, **RUN/STOP** (Esc in VICE) chiede se uscire: Y sì, N no.
- I nomi si scrivono con la tastiera (INVIO = OK) o con il joystick.
- In VICE, giocatore 1 (porta 2): frecce e spazio. Giocatore 2 (porta 1): tastierino numerico 8 2 4 6, fuoco 0, con BLOC NUM acceso.
- Due giocatori: OPTIONS, PLAYER 2 = JOYSTICK 1, poi PLAY, FRIENDLY MATCH.
- Joystick USB: collegali prima di lanciare `play.sh`, li riconosce da solo. Uno = giocatore 2, due = giocatori 1 e 2. Un solo joystick al giocatore 1: `GIOC1=4 GIOC2=3 ./play.sh`. Le scelte fatte nei menu di VICE valgono solo fino alla chiusura.

I salvataggi (torneo, stagione, Hall of Fame) vanno sul disco nell'unità 8. `play.sh` ne tiene uno in
`~/.local/share/toptennis-c64/salvataggi.d64`. Chiudi VICE normalmente,
altrimenti l'ultimo salvataggio può andare perso.

## Che cosa manca rispetto al PC

Doppio, gioco in rete, salvataggio dei replay e lo scorrimento del campo
(finestra fissa 320x200, pixel 1:1). I giocatori usano un colore per sprite.

## Sorgenti

`src/game.c` partite (in RAM), `src/menu.c` menu (gira dalla cartuccia a $8000), `src/core.c` logica,
`src/sys.s` motore, `tools/screens.py` elenco delle schermate. Banchi usati: 127 su 128.

`build/` contiene grafica e suoni originali convertiti: non va pubblicata.

Replay: F3 mentre si vede il punteggio, sinistra/destra per muoversi nell'ultimo punto (ultimi 816 fotogrammi), RUN/STOP o fuoco per uscire.
