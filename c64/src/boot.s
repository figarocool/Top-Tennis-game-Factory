; bank 0: copies the program from banks 1-4 to $0800 and starts it
.setcpu "6502"
 .org $8000
 .word cold,cold
 .byte $c3,$c2,$cd,$38,$30
cold: sei
 cld
 ldx #$ff
 txs
 jsr $fda3
 lda #0
 tax
:sta $02,x
 sta $0200,x
 inx
 cpx #$fe
 bne :-
 jsr $fd15
 lda #$c3          ; keep the KERNAL's disk routines happy (device tables cleared above)
 ldx #0
:lda copier,x
 sta $0400,x
 inx
 cpx #copyend-copier
 bne :-
 jmp $0400
copier:
 lda #1
 sta $02
 lda #0
 sta $03
 sta $05
 lda #$08
 sta $06
cb: lda $02
 sta $de00
 lda #$80
 sta $04
 ldy #0
cp: lda ($03),y
 sta ($05),y
 iny
 bne cp
 inc $06
 inc $04
 lda $06
 cmp #$80
 beq done
 lda $04
 cmp #$a0
 bne cp
 inc $02
 jmp cb-copier+$0400
done: ldx #0
 txa
clr: sta $02,x
 inx
 cpx #$7e
 bne clr
 jmp $0800
copyend:
 .res $a000-*,$ff
