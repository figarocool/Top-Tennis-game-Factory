; Top Tennis C64 - system layer. RAM $0800-$7FFF program, $8000 cartridge window, VIC bank $C000-$FFFF.
.setcpu "6502"
BANK=$de00
SCREEN=$c000
SPRBUF=$c400
BITMAP=$e000
PTRS=SCREEN+$3f8
.include "../build/layout.inc"
.import _main,__BSS_RUN__,__BSS_SIZE__,__STACKTOP__
.importzp sp
.import incsp1,popa
.import _p_anim,_p_spr,_p_id,_p_show,_p_x,_p_y,_d_x,_d_y,_d_sy,_b_show
.export _b_mulamp:zeropage
.export _arc,_render,_frm,_drops,_showpic,_restore,_chr,_tx,_ty,_tc,_joy,_keyrow,_spron,_hudon,_musicon,_say,_saying,_sfx,_quiet,_music_set,_romcopy,_pal,_blank,_ksave,_kload,_scrub,_ready,_lastpic,_tiny,_px,_py,_fontpg,_z0,_z1
.export __STARTUP__:absolute=1
.zeropage
_b_mulamp: .res 1
_tx: .res 1
_ty: .res 1
_tc: .res 1
_frm: .res 1
_drops: .res 2
_ready: .res 1
curbank: .res 1
src: .res 2
dst: .res 2
mus: .res 2
t0: .res 1
t1: .res 1
t2: .res 1
pl: .res 1
base: .res 1
idx: .res 1
cur: .res 1
bx0: .res 2
py0: .res 2
nk: .res 1
_spron: .res 1
_hudon: .res 1
_musicon: .res 1
_saying: .res 1
recp: .res 2
barf: .res 1
zph: .res 1
d16: .res 1
hs: .res 1
_ktim: .res 1
.exportzp _ktim
.export _timer_init
_homebank: .res 1
_rec_n: .res 2
.exportzp _homebank,_rec_n

.segment "CODE"
start: lda #$7f
 sta $dc0d
 sta $dd0d
 lda $dc0d
 lda $dd0d
 lda $dd02
 ora #3
 sta $dd02
 lda $dd00
 and #$fc
 sta $dd00
 lda #$0b
 sta $d011
 lda #<__BSS_RUN__
 sta dst
 lda #>__BSS_RUN__
 sta dst+1
 ldx #>(__BSS_SIZE__+255)
 lda #0
 tay
:sta (dst),y
 iny
 bne :-
 inc dst+1
 dex
 bne :-
 lda #<__STACKTOP__
 sta sp
 lda #>__STACKTOP__
 sta sp+1
 ldx #0            ; order[] = 0..11, lists empty
:txa
 sta order,x
 lda #255
 sta v_y,x
 sta m_y,x
 sta m_y+12,x
 inx
 cpx #12
 bne :-
 ldx #127
:lda balldata,x
 sta SPRBUF+24*64,x
 dex
 bpl :-
 lda #255
 sta lastid
 sta lastid+1
; PAL or NTSC: highest raster line
@v: lda $d011
 bpl @v
@v2: lda $d012
 cmp t0
 bcc :+
 sta t0
:bit $d011
 bmi @v2
 lda t0
 cmp #20
 bcs :+
 lda #0
:sta _pal
 jsr _quiet
 lda #<irqa
 sta $0314
 lda #>irqa
 sta $0315
 lda #<nmi
 sta $0318
 lda #>nmi
 sta $0319
 ldx #5
:lda rvec,x
 sta $fffa,x
 dex
 bpl :-
 lda #>BITMAP
 sta _bmhi
 lda #>SCREEN
 sta _mxhi
 lda #251
 sta $d012
 lda #0
 sta $d015
 sta $d017
 sta $d01b
 sta $d01c
 sta $d01d
 lda #$08
 sta $d018
 sta $d016
 lda #1
 sta $d01a
 sta $d019
 lda #MENUBANK
 sta _homebank
 jsr home
 lda #>FONT1
 sta _fontpg
 cli
 jsr _main
 jmp *

.macro SETBANK
 sta curbank
 sta BANK
.endmacro

; the cartridge window always goes back to the bank with the menus' code
home: lda _homebank
 SETBANK
 rts

; ---- 8 x 16 bit product, rounded to the integer part: h = amp * sin(t)
_arc: cmp #90
 bne :+
 lda _b_mulamp
 ldx #0
 rts
:tay
 lda sinlo,y
 sta t0
 lda sinhi,y
 sta t1
 lda _b_mulamp
 sta t2
 lda #0
 tax
 ldy #8
@l: asl a             ; 24-bit product in x? : result X:A:t3
 rol t3
 rol t4
 asl t2
 bcc @n
 clc
 adc t0
 pha
 lda t3
 adc t1
 sta t3
 bcc :+
 inc t4
:pla
@n: dey
 bne @l
 lda t3
 asl a
 lda t4
 adc #0
 ldx #0
 stx t3
 stx t4
 rts

; ---- draw the players: copy new frames, build and sort the 12 virtual sprites
_render: lda _ready
 bne _render
 lda #1
 sta pl
r_pl: ldx pl
 lda baseidx,x
 sta base
 lda _p_show,x
 bne r_on
 ldy base
 ldx #6
 lda #255
:sta v_y,y
 iny
 dex
 bne :-
 jmp r_nxt
r_on: ldy _p_spr,x
 lda fslot,y
 sta t1
 lda _p_id,x
 cmp #2
 lda fbank,y
 bcc :+
 adc #11            ; carry set: +12
:SETBANK
 sta t0
 ldy t1
 lda sloto,y
 sta src
 lda sloth,y
 sta src+1
 lda t0
 cmp lastid,x
 bne r_new
 tya
 cmp lastslot,x
 bne r_new
 jmp r_same
r_new: lda t0
 sta lastid,x
 tya
 sta lastslot,x
 lda buf,x
 eor #1
 sta buf,x
 asl a
 adc buf,x
 asl a               ; buf*6
 adc sprbase,x
 sta firstptr,x
 ; destination address = SPRBUF + (ptr-16)*64
 sec
 sbc #16
 sta t2
 lsr a
 lsr a
 clc
 adc #>SPRBUF
 tax
 lda t2
 lsr a
 ror a
 ror a
 and #$c0
.repeat 6,I
 sta cp+I*6+4
 pha
 txa
 sta cp+I*6+5
 pla
.if I<5
 clc
 adc #64
 bne *+3
 inx
.endif
.endrepeat
 lda src
 ldx src+1
.repeat 6,I
 sta cp+I*6+1
 pha
 txa
 sta cp+I*6+2
 pla
.if I<5
 clc
 adc #64
 bcc *+3
 inx
.endif
.endrepeat
 ldx #62
cp:
.repeat 6
 lda $ffff,x
 sta $ffff,x
.endrepeat
 dex
 bmi r_same
 jmp cp
r_same: lda src
 clc
 adc #$80
 sta src
 lda src+1
 adc #1
 sta src+1
 lda pl
 asl a
 tax
 lda _p_x,x
 sec
 sbc #26
 sta bx0
 lda _p_x+1,x
 sbc #0
 sta bx0+1
 lda _p_y,x
 clc
 adc #12
 sta py0
 lda _p_y+1,x
 adc #0
 sta py0+1
 ldx pl
 lda firstptr,x
 sta t2
 ldx base
 ldy #0
r_bx: lda (src),y
 iny
 clc
 adc bx0
 sta v_x,x
 lda bx0+1
 adc #0
 sta v_h,x
 beq r_xok
 bmi r_hide
 lda v_x,x
 cmp #88
 bcs r_hide
r_xok: lda py0
 sec
 sbc (src),y
 sta v_y,x
 lda py0+1
 sbc #0
 bne r_hide
 lda v_y,x
 cmp #250
 bcc r_yok
r_hide: lda #255
 sta v_y,x
r_yok: iny
 lda (src),y
 sta v_c,x
 iny
 lda t2
 sta v_p,x
 inc t2
 inx
 cpy #18
 bne r_bx
r_nxt: dec pl
 bmi :+
 jmp r_pl
:jsr home
; insertion sort of order[] by v_y (nearly sorted already)
 ldx #1
r_s1: ldy order,x
 sty t0
 lda v_y,y
 sta t1
 stx t2
r_s2: ldy order-1,x
 lda v_y,y
 cmp t1
 bcc r_ins
 beq r_ins
 tya
 sta order,x
 dex
 bne r_s2
r_ins: lda t0
 sta order,x
 ldx t2
 inx
 cpx #12
 bne r_s1
; copy to the hidden list
 lda cur
 eor #12
 tax
 ldy #0
r_o: sty nk
 lda order,y
 tay
 lda v_y,y
 sta m_y,x
 lda v_x,y
 sta m_x,x
 lda v_c,y
 sta m_c,x
 lda v_p,y
 sta m_p,x
 lda v_h,y
 beq :+
 ldy nk
 lda bits,y
:sta m_h,x
 inx
 ldy nk
 iny
 cpy #12
 bne r_o
; ball and shadow
 lda #255
 sta n_by
 sta n_sy
 lda #0
 sta n_bh
 lda _b_show
 beq r_nob
 lda _d_x
 sec
 sbc #26
 sta n_bx
 lda _d_x+1
 sbc #0
 beq r_bxok
 bmi r_nob
 lda n_bx
 cmp #88
 bcs r_nob
 lda #$81
 sta n_bh
r_bxok: lda _d_y
 clc
 adc #7
 bcs :+
 ldx _d_y+1
 bne :+
 cmp #250
 bcs :+
 sta n_by
:lda _d_sy
 clc
 adc #7
 bcs r_nob
 ldx _d_sy+1
 bne r_nob
 cmp #250
 bcs r_nob
 sta n_sy
r_nob: lda #1
 sta _ready
 rts

; ---- interrupts taken while $01 = $34 come through the RAM vectors
rvec: .word nmir,start,irqr
nmir: pha
 lda $01
 pha
 lda #$37
 sta $01
 lda #>nmit
 pha
 lda #<nmit
 pha
 php
 jmp nmi
nmit: pla
 sta $01
 pla
 rti
irqr: pha
 txa
 pha
 tya
 pha
 lda $01
 pha
 lda #$37
 sta $01
 lda #>irqt
 pha
 lda #<irqt
 pha
 php
 pha
 pha
 pha
 jmp ($0314)
irqt: pla
 sta $01
 pla
 tay
 pla
 tax
 pla
 rti

; ---- replay: 10 bytes for every frame shown, in the RAM under BASIC ($A000), the last RECMAX frames
; rec_n = frames since the start of the point; write pointer recp
.export _rec_start,_rec_add,_rec_get,_rb
RECMAX=816
_rec_start: lda #0
 sta _rec_n
 sta _rec_n+1
 sta recp
 lda #$a0
 sta recp+1
 rts
_rec_add: ldy #0
.macro PUT adr
 lda adr
 sta (recp),y
 iny
.endmacro
 PUT _p_x
 PUT _p_x+2
 PUT _p_y
 PUT _p_y+2
 PUT _p_spr
 PUT _p_spr+1
 PUT _d_x
 PUT _d_y
 PUT _d_sy
 lda _p_x+1          ; the high bits: x0 x1 y0 y1 ballx, then ball out of view above or below
 lsr a
 rol t0
 lda _p_x+3
 lsr a
 rol t0
 lda _p_y+1
 lsr a
 rol t0
 lda _p_y+3
 lsr a
 rol t0
 lda _d_x+1
 lsr a
 rol t0
 lda _d_y+1
 cmp #1
 rol t0
 lda _d_sy+1
 cmp #1
 rol t0
 lda t0
 sta (recp),y
 inc _rec_n
 bne :+
 inc _rec_n+1
:lda recp
 clc
 adc #10
 sta recp
 bcc :+
 inc recp+1
:lda recp+1
 cmp #>($a000+RECMAX*10)
 bcc @r
 lda recp
 cmp #<($a000+RECMAX*10)
 bcc @r
 lda #0
 sta recp
 lda #$a0
 sta recp+1
@r: rts
; void __fastcall__ rec_get(u8 *at): 10 bytes from RAM under the ROM to rb
_rec_get: sta src
 stx src+1
 ldy #9
 lda #$34
 sta $01
:lda (src),y
 sta _rb,y
 dey
 bpl :-
 lda #$37
 sta $01
 rts

; ---- status bar: lives in a second bitmap ($C000, RAM under the I/O) and matrix ($CC00), rows 21-24.
; void __fastcall__ barrow(u8 row): row bar_m of the prepared bar -> screen row
.export _barrow,_bar_m
BARBUF=$7900
BARCOL=$7e00
_barrow: sta t0
 tay
 lda #$01             ; a voice waits these few ms: with it the copy would not be ready in time
 sta $dd0d
 lda rowlo,y
 clc
 adc #<$cc00
 sta bm2+1
 lda rowhi,y
 adc #>$cc00
 sta bm2+2
 ldy _bar_m
 lda rowlo,y
 clc
 adc #<BARCOL
 sta bm1+1
 lda #>BARCOL
 sta bm1+2
 lda r320lo,y
 sta src
 lda r320hi,y
 clc
 adc #>BARBUF
 sta src+1
 lda t0
 sec
 sbc #21
 tay
 lda b320lo,y
 sta dst
 lda b320hi,y
 sta dst+1
.repeat 4,I
 lda src
 sta bcp+I*6+1
 lda src+1
 sta bcp+I*6+2
 lda dst
 sta bcp+I*6+4
 lda dst+1
 sta bcp+I*6+5
.if I<3
 jsr b80
.endif
.endrepeat
 ldx #39
bm1: lda $ffff,x
bm2: sta $ffff,x
 dex
 bpl bm1
 ldy _bar_m
 lda _barblank,y      ; only background in this row: twice as fast
 bne :+
 jmp bcslow
:
.repeat 4,I
 lda bcp+I*6+4
 sta mf0+I*3+1
 clc
 adc #1
 sta mf1+I*3+1
 lda bcp+I*6+5
 sta mf0+I*3+2
 adc #0
 sta mf1+I*3+2
.endrepeat
 ldy #$34
 sty $01
 ldx #78
mfl: lda BARBUF
mf0:
.repeat 4
 sta $ffff,x
.endrepeat
 lda BARBUF+1
mf1:
.repeat 4
 sta $ffff,x
.endrepeat
 dex
 dex
 bpl mfl
 bmi bcend
bcslow: ldx #79
 lda #$34
 sta $01
bcp:
.repeat 4
 lda $ffff,x
 sta $ffff,x
.endrepeat
 dex
 bpl bcp
bcend: lda #$37
 sta $01
 lda _saying
 beq :+
 lda #$81
 sta $dd0d
:rts
b80: lda src
 clc
 adc #80
 sta src
 bcc :+
 inc src+1
:lda dst
 clc
 adc #80
 sta dst
 bcc :+
 inc dst+1
:rts
r320lo: .byte <0,<320,<640,<960
r320hi: .byte >0,>320,>640,>960
b320lo: .byte <($c000+21*320),<($c000+22*320),<($c000+23*320),<($c000+24*320)
b320hi: .byte >($c000+21*320),>($c000+22*320),>($c000+23*320),>($c000+24*320)

; ---- raster interrupts
irqa: lda barf             ; back to the picture after the status bar
 beq :+
 lda #$3b
 sta $d011
 lda #$08
 sta $d018
 lda #0
 sta barf
:ldx _z0             ; top of the screen: multicolour or not; changes at text rows z1, z2
 stx $d016
 stx d16
 lda #0
 sta zph
 lda _ready
 beq @no
 lda cur
 eor #12
 sta cur
 lda n_bx
 sta c_bx
 lda n_by
 sta c_by
 lda n_sy
 sta c_sy
 lda n_bh
 sta c_bh
 lda #0
 sta _ready
 beq @wr
@no: lda _spron
 beq @wr
 inc _drops
 bne @wr
 inc _drops+1
@wr: ldx cur
 lda c_bx
 sta $d000
 sta $d00e
 lda c_by
 sta $d001
 lda c_sy
 sta $d00f
 lda c_bh
.repeat 6,I
 ora m_h+I,x
.endrepeat
 sta $d010
 sta d010
.repeat 6,I
 lda m_y+I,x
 sta $d003+I*2
 lda m_x+I,x
 sta $d002+I*2
 lda m_p+I,x
 sta PTRS+1+I
 lda m_c+I,x
 sta $d028+I
.endrepeat
 lda #7
 sta $d027
 lda #0
 sta $d02e
 lda #40
 sta PTRS
 lda #41
 sta PTRS+7
 lda _spron
 sta $d015
 txa
 clc
 adc #6
 sta idx
 lda #6
 sta left
 jsr sfxrun
 jsr music
 inc _frm
 jmp sched

irqm: ldx idx
@p: ldy left
 lda mclr-1,y
 and d010
 ora m_h,x
 sta d010
 lda hwreg-1,y
 tay
 lda m_y,x
 sta $d001,y
 lda m_x,x
 sta $d000,y
 lda d010
 sta $d010
 tya
 lsr a
 tay
 lda m_p,x
 sta PTRS,y
 lda m_c,x
 sta $d027,y
 inc idx
 dec left
sched: lda left
 beq @end
 lda _spron
 beq @end
 ldx idx
 lda m_y,x
 cmp #248
 bcs @end
 lda m_y-6,x
 clc
 adc #22
 ldy _hudon
 beq :+
 cmp hudlim
 bcs @end
:tay
 lda $d012
 cmp #250
 bcs @set           ; still in the lower border
 bit $d011
 bmi @set
 adc #2             ; carry clear
 sty t9
 cmp t9
 bcs irqm
@set: tya
 ldx #<irqm
 ldy #>irqm
 bne irqx
@end: lda _hudon
 beq @a
 sec
 sbc #11
 ldx #<irqc
 ldy #>irqc
 bne irqx
@a:
zone: ldx zph
 cpx #2
 beq @a2
 lda _z1,x
 cmp #25
 bcs @a2
 asl a
 asl a
 asl a
 adc #49
 ldx #<irqs
 ldy #>irqs
 bne irqx
@a2: lda #251
 ldx #<irqa
 ldy #>irqa
irqx: sta $d012
 stx $0314
 sty $0315
 lda #$ff
 sta $d019
 pla
 tay
 pla
 tax
 pla
 rti
irqs: ldx #16             ; no sprites on these screens: wait for the right border of the line before
:dex
 bne :-
 lda d16
 eor #$10
 sta d16
 sta $d016
 inc zph
 jmp zone
; hide everything behind the status bar
irqc: lda #$01          ; no voice sample until the switch is made: it is played right after
 sta $dd0d
 lda _barbusy         ; rows still being copied when they are shown: must never happen (tests read bartorn)
 beq :+
 inc _bartorn
:ldx _hudon           ; first line of the bar: a new text row is forced to start there
 dex
 stx hs
 lda $d012            ; the row can be asked for on any of the 7 lines above: too late only from hudon on
 cmp _hudon
 bcc :+
 sta hs
 inc hs
:ldy hs
 dey
 dey                 ; never a line where a text row of the court starts (see slide): no time there with sprites
 ldx #$7b            ; no legal mode: black from the next line on, 4 lines. The scroll stays: a write that slips
 jsr edge            ; into the first cycles of a text row would make the chip skip that row
 lda #$30             ; (the sprite pointers of this screen are all the empty sprite)
 sta $d018
 lda #$08
 sta $d016
 sta barf
 ldx hs
 inx
 txa
 and #7
 ora #$78
 tax
:lda $d012            ; the line above the bar: now ask for a text row on the next one
 cmp hs
 bcc :-
 stx $d011
 txa
 and #$3f
 tax
 ldy hs
 iny
 iny
 jsr edge             ; bar from the third black line on
 lda _saying
 beq :+
 lda #$81
 sta $dd0d
:
 bit $d011            ; bar near the bottom: the next interrupt may already be due
 bmi @late
 lda $d012
 cmp #248
 bcc @ok
:lda $d012
 cmp #251
 bcc :-
@late: jmp irqa
@ok:
 lda #251
 ldx #<irqa
 ldy #>irqa
 jmp irqx

; $d011 = X in the border at the end of line Y, whatever the sprites steal: timer B of CIA 1 runs in step with the lines
edge: cpy $d012
 beq :+
 bcs edge
:lda $dc06
 sec
 sbc _ktim
:sbc #5
 bcs :-
 stx $d011
 rts

.segment "MENU"
; once, at the start: timer B counts the cycles of a line; ktim = its value about 41 cycles after a line begins
_timer_init: php
 sei
 lda #$0b
 sta $d011
 lda #0
 sta $d015
 sta $dc07
 ldx #62
 lda _pal
 bne :+
 ldx #64
:stx $dc06
 ldy #3               ; screen off for sure
:lda $d011
 bpl :-
:lda $d011
 bmi :-
 dey
 bne :--
 ldx $d012
 inx
:cpx $d012
 bne :-
 ldy #10
:dey
 bne :-
 lda #$11
 sta $dc0f
 sty t0               ; highest value read just after a line begins = read without delay
 lda #140
 sta t1
@s: lda t1
 and #7
 tay
:dey
 bpl :-
 ldx $d012
 inx
:cpx $d012
 bne :-
 lda $dc06
 cmp t0
 bcc :+
 sta t0
:dec t1
 bne @s
 lda t0
 sec
 sbc #43
 sta _ktim
 ldx #7               ; empty sprite at $d000 (RAM) for the lines under the bar
 lda #64
:sta $cff8,x
 dex
 bpl :-
 jsr empty
 plp
 rts
.segment "CODE"
empty: lda #$34
 sta $01
 ldx #63
 lda #0
:sta $d000,x
 dex
 bpl :-
 lda #$37
 sta $01
 rts                  ; (not from the ROM: it is switched off here)

; ---- sampled voices: one byte per sample (volume register value)
nmi: pha
nb: lda #0
 sta BANK
ns: lda $8000
 sta $d418
 lda curbank
 sta BANK
 inc ns+1
 bne @x
 inc ns+2
 dec _saying
 beq @stop
 lda ns+2
 cmp #$a0
 bne @x
 lda #$80
 sta ns+2
 inc nb+1
@x: bit $dd0d
 pla
 rti
@stop: lda #$7f
 sta $dd0d
 lda #0
 sta $d404
 sta $d40b
 sta $d412
 lda #15
 sta $d418
 bne @x
; void __fastcall__ say(u8 id)
_say: pha
 jsr _quiet
 pla
 tax
 lda voicelen,x
 beq @r
 sta t0
 lda voicebank,x
 sta nb+1
 lda voicepage,x
 sta ns+2
 lda #0
 sta ns+1
 ldy #$ff            ; constant output level, so the volume steps are audible on both SIDs
 sty $d406
 sty $d40d
 sty $d414
 lda #$49
 sta $d404
 sta $d40b
 sta $d412
 lda t0
 sta _saying
 lda #<151
 sta $dd04
 lda #>151
 sta $dd05
 lda #$81
 sta $dd0d
 lda #$11
 sta $dd0e
@r: rts
_quiet: lda #$7f
 sta $dd0d
 lda #0
 sta _saying
 sta sfxt
 ldx #$17
:sta $d400,x
 dex
 bpl :-
 lda #15
 sta $d418
 rts

; ---- synthetic effects: 1 net 2 bounce 3 hit 4 hard hit 9 machine
_sfx: tax
 lda _saying
 bne @r
 lda #$08
 sta $d404
 lda #0
 sta $d400
 sta $d406
 lda s_ad-1,x
 sta $d405
 lda s_f-1,x
 sta $d401
 lda s_c-1,x
 sta $d404
 lda s_t-1,x
 sta sfxt
@r: rts
sfxrun: lda sfxt
 beq :+
 dec sfxt
 bne :+
 lda #$10
 sta $d404
:rts
s_f: .byte 6,10,34,26,0,0,0,0,14
s_c: .byte $81,$11,$81,$81,0,0,0,0,$81
s_ad:.byte $08,$04,$03,$05,0,0,0,0,$06
s_t: .byte 8,5,4,6,0,0,0,0,8

; ---- music. void __fastcall__ music_set(u8 tune): 0 off, 1 title, 2 winner
_music_set: pha
 lda #0
 sta _musicon
 jsr _quiet
 pla
 beq @r
 tax
 lda tunelo-1,x
 sta mus
 lda tunehi-1,x
 sta mus+1
 lda tunebank-1,x
 sta musbank
 lda tunelenlo-1,x
 sta rowsleft
 lda tunelenhi-1,x
 sta rowsleft+1
 stx tune
 lda #0
 sta subt
 lda #1
 sta _musicon
@r: rts
music: lda _musicon
 beq @r
 dec subt
 bmi @row
@r: rts
@row: lda #5
 sta subt
 lda rowsleft
 ora rowsleft+1
 bne :+
 ldx tune
 lda tunelo-1,x
 sta mus
 lda tunehi-1,x
 sta mus+1
 lda tunelenlo-1,x
 sta rowsleft
 lda tunelenhi-1,x
 sta rowsleft+1
:lda rowsleft
 bne :+
 dec rowsleft+1
:dec rowsleft
 lda musbank
 sta BANK
 ldy #0
 ldx #0
@v: lda (mus),y
 iny
 sty t8
 cmp #0
 beq @skip
 pha
 lda (mus),y
 tay
 lda #0
 sta $d404,x
 lda i_ad,y
 sta $d405,x
 lda i_sr,y
 sta $d406,x
 lda i_pw,y
 sta $d403,x
 lda i_c,y
 sta t7
 lda i_f,y
 bne @fix
 pla
 tay
 lda freq,y
 sta $d400,x
 lda freq+256,y
 sta $d401,x
 jmp @g
@fix: sta $d401,x
 pla
@g: lda t7
 sta $d404,x
@skip: ldy t8
 iny
 txa
 clc
 adc #7
 tax
 cpx #21
 bne @v
 lda mus
 clc
 adc #6
 sta mus
 bcc :+
 inc mus+1
:lda curbank
 sta BANK
 rts
i_c: .byte $41,$41,$41,$81,$81,$81,$81,$21,$41,$41,$41,$41,$41,$41,$41,$41
i_ad:.byte $09,$09,$08,$05,$07,$06,$06,$0a,$0a,$09,$09,$09,$09,$09,$09,$09
i_sr:.byte $00,$40,$20,$00,$00,$00,$00,$60,$60,$60,$60,$60,$60,$60,$60,$60
i_pw:.byte $08,$06,$03,$08,$08,$08,$08,$08,$04,$08,$08,$08,$08,$08,$08,$08
i_f: .byte 0,0,0,12,120,24,36,0,0,0,0,0,0,0,0,0

; ---- pictures and text
vblank: lda _frm
:cmp _frm
 beq :-
 rts
_blank: lda #0
 sta _spron
 sta _hudon
 jsr vblank
 jsr vblank
 lda #$0b
 sta $d011
 rts
; void __fastcall__ showpic(u8 n)
_showpic: sta _lastpic
 jsr _blank
 ldx _lastpic
 lda #0
 sta $d020
 lda picz0,x
 sta _z0
 lda picz1,x
 sta _z1
 lda picz2,x
 sta _z1+1
 lda picback,x
 sta $d021
 lda #0
 sta src
 sta dst
 lda #>BITMAP
 sta dst+1
 lda #$80
 sta src+1
 lda _lastpic
 clc
 adc #PICBANK
 SETBANK
 ldx #31
 jsr cpages
 ldy #63
:lda (src),y
 sta (dst),y
 dey
 bpl :-
 jsr matrix
 lda #>SCREEN
 sta dst+1
 ldx #3
 jsr cpages
:lda (src),y
 sta (dst),y
 iny
 cpy #232
 bne :-
 lda #CRAMBANK
 jsr matrx2
 lda #$d8
 sta dst+1
 ldx #3
 jsr cpages
:lda (src),y
 sta (dst),y
 iny
 cpy #232
 bne :-
 jsr vblank
 lda #$3b
 sta $d011
 jmp home
matrix: lda #MATBANK
matrx2: sta mxb+1
 lda _lastpic
 lsr a
 lsr a
 lsr a
 clc
mxb: adc #0
 SETBANK
 lda _lastpic
 and #7
 asl a
 asl a
 ora #$80
 sta src+1
 lda #0
 sta src
 rts
cpages: ldy #0
:lda (src),y
 sta (dst),y
 iny
 bne :-
 inc src+1
 inc dst+1
 dex
 bne :-
 rts
; cell address: tx,ty -> dst = bitmap address, t0/t1 = matrix offset
cell: ldy _ty
 lda rowlo,y
 clc
 adc _tx
 sta t0
 lda rowhi,y
 adc #0
 sta t1
 lda t0
 asl a
 sta dst
 lda t1
 rol a
 asl dst
 rol a
 asl dst
 rol a
 clc
 adc _bmhi
 sta dst+1
 rts
; void __fastcall__ chr(u8 ascii): draws at tx,ty with colours tc, advances tx
_chr: sec
 sbc #32
 sta src
 lda #0
 asl src
 rol a
 asl src
 rol a
 asl src
 rol a
 adc _fontpg
 sta src+1
 lda #FONTBANK
 SETBANK
 jsr cell
 ldy #7
:lda (src),y
 sta (dst),y
 dey
 bpl :-
 lda t0
 sta dst
 lda t1
 ora _mxhi
 sta dst+1
 lda _tc
 iny
 sta (dst),y
 inc _tx
 jmp home
; void __fastcall__ restore(u8 n): picture cells back at tx,ty, n columns
_restore: sta nk
 jsr cell
 lda dst
 sta src
 lda dst+1
 and #$1f
 ora #$80
 sta src+1
 lda _lastpic
 clc
 adc #PICBANK
 SETBANK
 ldx nk
@c: ldy #7
:lda (src),y
 sta (dst),y
 dey
 bpl :-
 lda src
 clc
 adc #8
 sta src
 sta dst
 bcc :+
 inc src+1
 inc dst+1
:dex
 bne @c
 jsr matrix
 lda t0
 sta src
 sta dst
 lda src+1
 ora t1
 sta src+1
 lda t1
 ora #>SCREEN
 sta dst+1
 jsr rcopy
 lda #CRAMBANK
 jsr matrx2
 lda t0
 sta src
 lda src+1
 ora t1
 sta src+1
 lda t1
 ora #$d8
 sta dst+1
 jsr rcopy
 jmp home
rcopy: ldy nk
:dey
 lda (src),y
 sta (dst),y
 tya
 bne :-
 rts
; void __fastcall__ scrub(u8 n): n blank cells in colour tc
_scrub: sta nk
:lda _fillch
 jsr _chr
 dec nk
 bne :-
 rts
; void __fastcall__ tiny(u8 ascii): 5 x 5 letter at pixel px,py; only sets bits; px += 6
_tiny: sec
 sbc #32
 sta t0
 ldx #0
 stx src+1
 asl a
 rol src+1
 asl a
 rol src+1
 clc
 adc t0
 bcc :+
 inc src+1
:sta src
 lda src+1
 clc
 adc #>FONT3
 sta src+1
 lda #FONTBANK
 SETBANK
 lda _px+1
 lsr a
 lda _px
 ror a
 lsr a
 lsr a
 sta _tx
 lda _py
 lsr a
 lsr a
 lsr a
 sta _ty
 jsr cell
 lda _py
 and #7
 sta t1
 lda #0
 sta t0
 ldy #4              ; letter to RAM first: the drawing below runs with all ROM switched off
:lda (src),y
 sta gl,y
 dey
 bpl :-
 sei
 lda $01
 pha
 lda #$35
 sta $01
@l: ldy t0
 lda gl,y
 ldy #0
 sty t2
 pha
 lda _px
 and #7
 tax
 pla
 cpx #0
 beq @n
:lsr a
 ror t2
 dex
 bne :-
@n: ldy t1
 ora (dst),y
 sta (dst),y
 tya
 clc
 adc #8
 tay
 lda t2
 beq :+
 ora (dst),y
 sta (dst),y
:inc t1
 lda t1
 cmp #8
 bne :+
 lda #0
 sta t1
 lda dst
 clc
 adc #<320
 sta dst
 lda dst+1
 adc #>320
 sta dst+1
:inc t0
 lda t0
 cmp #5
 bne @l
 pla
 sta $01
 cli
 lda _px
 clc
 adc #6
 sta _px
 bcc :+
 inc _px+1
:jmp home

; ---- input
_joy: tax              ; 0 = port 2, 1 = port 1
 lda #$ff
 sta $dc00
 lda $dc00
 cpx #0
 beq :+
 lda $dc01
:eor #$ff
 and #$1f
 ora _fake,x          ; test hook, normally 0
 ldx #0
 rts
; u8 __fastcall__ keyrow(u8 column select): pressed keys, 1 = down
_keyrow: sta $dc00
 lda $dc01
 pha
 lda #$ff
 sta $dc00
 pla
 eor #$ff
 and $dc01            ; the stick in port 1 pulls the same lines whatever the column: those are not keys
 ldx #0
 rts

; ---- ROM data: void romcopy(void *to, u16 off, u8 bank, u8 len) through rc_*
.export _rc_to,_rc_off,_rc_bank,_rc_len
_romcopy: lda _rc_to
 sta dst
 lda _rc_to+1
 sta dst+1
 lda _rc_off
 sta src
 lda _rc_off+1
 ora #$80
 sta src+1
 lda _rc_bank
 SETBANK
 ldy _rc_len
:dey
 lda (src),y
 sta (dst),y
 tya
 bne :-
 jmp home

; ---- disk: save / load SAVELEN bytes at _save. 0 = ok
.import _save
.export _savelen:absolute
_savelen=502
.import _hof
.export _kfile
HOFLEN=350
setname: ldx _kfile       ; file name without "S0:"
 lda fnh,x
 tay
 lda fnl,x
 clc
 adc #3
 bcc :+
 iny
:pha
 lda fnn,x
 sec
 sbc #3
 sta t0
 pla
 tax
 lda t0
 jmp $ffbd
_ksave: lda #0
 sta $9d
 sta $90
 ldx _kfile          ; command channel: S0:name
 lda fnh,x
 tay
 lda fnn,x
 pha
 lda fnl,x
 tax
 pla
 jsr $ffbd
 lda #15
 ldx #8
 ldy #15
 jsr $ffba
 jsr $ffc0
 lda #15
 jsr $ffc3
 lda $90
 bne kerr
 lda #1
 ldx #8
 ldy #0
 jsr $ffba
 jsr setname
 ldx _kfile
 lda fbl,x
 sta src
 lda fbh,x
 sta src+1
 lda feh,x
 tay
 lda fel,x
 tax
 lda #src
 jsr $ffd8
 bcs kerr
 lda $90
 and #$bf
 bne kerr
 jsr $ffcc
 lda #0
 tax
 rts
_kload: lda #0
 sta $9d
 lda #1
 ldx #8
 ldy #0
 jsr $ffba
 jsr setname
 ldx _kfile
 lda fbh,x
 tay
 lda fbl,x
 tax
 lda #0
 jsr $ffd5
 bcs kerr
 lda $90
 and #$bf
 bne kerr
 lda #0
 tax
 rts
kerr: jsr $ffcc
 lda #1
 ldx #0
 rts
f0: .byte "S0:TOPTENNIS"
f1: .byte "S0:HALLOFFAME"
fnl: .byte <f0,<f1
fnh: .byte >f0,>f1
fnn: .byte 12,13
fbl: .byte <_save,<_hof
fbh: .byte >_save,>_hof
fel: .byte <(_save+_savelen),<(_hof+HOFLEN)
feh: .byte >(_save+_savelen),>(_hof+HOFLEN)

.segment "DATA"
_rb: .res 10,0
.export _barbusy,_bartorn
_barbusy: .byte 0
_bartorn: .byte 0
.export _barblank,_barend
_barblank: .res 4,0
_barend: .byte 0          ; lowest line at which a copy was finished (tests)
.segment "RODATA"
baseidx: .byte 0,6
sprbase: .byte 16,28
bits: .byte 2,4,8,16,32,64,2,4,8,16,32,64
mclr: .byte $bf,$df,$ef,$f7,$fb,$fd      ; by sprites left: 6 = hardware sprite 1
hwreg: .byte 12,10,8,6,4,2
rowlo: .repeat 25,I
 .byte <(I*40)
.endrepeat
rowhi: .repeat 25,I
 .byte >(I*40)
.endrepeat
sloto: .repeat 20,I
 .byte <($8000+I*402)
.endrepeat
sloth: .repeat 20,I
 .byte >($8000+I*402)
.endrepeat
fbank: .repeat 240,I
 .byte FRAMEBANK+I/20
.endrepeat
fslot: .repeat 240,I
 .byte I .mod 20
.endrepeat
balldata: .incbin "../build/ball.bin"
freq: .incbin "../build/freq.bin"
sinlo: .incbin "../build/sin.bin",0,181
sinhi: .incbin "../build/sin.bin",181,181
.include "../build/data.inc"

.bss
v_y: .res 12
v_x: .res 12
v_h: .res 12
v_p: .res 12
v_c: .res 12
order: .res 12
m_y: .res 24
m_x: .res 24
m_h: .res 24
m_p: .res 24
m_c: .res 24
lastid: .res 2
lastslot: .res 2
buf: .res 2
firstptr: .res 2
n_bx: .res 1
n_by: .res 1
n_sy: .res 1
n_bh: .res 1
c_bx: .res 1
c_by: .res 1
c_sy: .res 1
c_bh: .res 1
d010: .res 1
left: .res 1
t3: .res 1
t4: .res 1
t7: .res 1
t8: .res 1
t9: .res 1
sfxt: .res 1
subt: .res 1
tune: .res 1
musbank: .res 1
rowsleft: .res 2
_pal: .res 1
_lastpic: .res 1
_rc_to: .res 2
_rc_off: .res 2
_rc_bank: .res 1
_rc_len: .res 1
_fake: .res 2
_z0: .res 1
_z1: .res 2
gl: .res 5
_kfile: .res 1
_px: .res 2
_py: .res 1
_fontpg: .res 1
_fillch: .res 1
_hudlim:
hudlim: .res 1
_bar_m: .res 1
_bmhi: .res 1
_mxhi: .res 1
.export _bmhi,_mxhi,_hudlim
.export _fillch
.export _fake
.segment "STARTUP"
 jmp start
