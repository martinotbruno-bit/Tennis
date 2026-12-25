; Royal Martinot — (3.89) décompression à grande fenêtre des tuiles HD
; (images des ralentis et de la bande-annonce ; format : tools/lzv.py,
; encode_w). Les copies relisent la mémoire du PPU (rendu coupé) : elles
; remontent aussi loin qu'il faut, d'où environ 17 % de moins que l'ancien
; format des tuiles (masques, tz_unpack).
;
; Ce code est dans la moitié haute de la banque 25 ($A000 et plus) : la
; moitié basse ($8000-$9FFF, registre R6 du MMC3) sert de fenêtre sur les
; données, page de 8 Ko par page. La NMI ne change pas de banque (musique
; en RAM de cartouche) : rien ne vient défaire R6 pendant le travail.
;
; u16 __fastcall__ unlzw_f(u16 src) : par far_call(25, ...), données dans
; la banque tz_bank ; le flux donne lui-même l'adresse PPU de destination.
; ptr1 : flux (dans la fenêtre $8000) ; tmp2 : page de 8 Ko ; tmp1 : bits ;
; tmp3, tmp4 : compte ; ptr2 : dernier décalage ; ptr3 : destination ;
; ptr4 : source d'une copie.

.export _unlzw_f
.importzp _tz_bank, _cur_bank
.importzp ptr1, ptr2, ptr3, ptr4, tmp1, tmp2, tmp3, tmp4

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007
MMC3_SEL  = $8000
MMC3_DATA = $8001

.segment "LZW25"

_unlzw_f:
        sta ptr1
        txa
        ldy #0
        cmp #$A0                ; moitié haute de sa banque : page impaire
        bcc :+
        sbc #$20                ; (C = 1)
        iny
:       sta ptr1+1
        sty tmp2
        lda _tz_bank
        asl a
        ora tmp2
        sta tmp2
        jsr map
        ldy #0
        lda #$80
        sta tmp1
        bit PPUSTATUS
        jsr get                 ; adresse de destination
        sta ptr3
        jsr get
        sta ptr3+1
        jsr seek
@am:                            ; après une copie : 0 littéraux, 1 nouveau décalage
        jsr bit1
        bcs @new
        jsr gam
@ll:    jsr get
        sta PPUDATA
        jsr step
        jsr dec16
        bne @ll
        jsr bit1                ; après des littéraux : 0 dernier décalage, 1 nouveau
        bcs @new
        jsr gam
        jmp @cpy
@new:   jsr get
        cmp #$7F
        beq @end
        bcs @long
        adc #1                  ; (C = 0) 1 à 127
        sta ptr2
        lda #0
        sta ptr2+1
        beq @len
@long:  and #$7F                ; 128 + ((h - 1) << 7 | bas)
        pha
        jsr gam                 ; h
        lda tmp3
        sec
        sbc #1
        lsr a                   ; (h - 1) << 7 : octet haut = (h - 1) >> 1
        sta ptr2+1
        lda #0
        ror a                   ; bit 0 de h - 1 -> bit 7
        sta ptr2
        pla
        ora ptr2
        clc
        adc #128
        sta ptr2
        bcc @len
        inc ptr2+1
@len:   jsr gam
        inc tmp3                ; longueur - 1 -> longueur
        bne @cpy
        inc tmp4
@cpy:                           ; copie : relire en ptr3 - ptr2, écrire en ptr3
        lda ptr3
        sec
        sbc ptr2
        sta ptr4
        lda ptr3+1
        sbc ptr2+1
        sta ptr4+1
@cl:    lda ptr4+1
        sta PPUADDR
        lda ptr4
        sta PPUADDR
        lda PPUDATA             ; (lecture tamponnée : la première est l'ancienne)
        lda PPUDATA
        pha
        jsr seek
        pla
        sta PPUDATA
        jsr step
        inc ptr4
        bne :+
        inc ptr4+1
:       jsr dec16
        bne @cl
        jmp @am
@end:   lda #6                  ; rendre $8000 à la banque 25 (far_call la remet ensuite)
        sta MMC3_SEL
        lda _cur_bank
        asl a
        sta MMC3_DATA
        rts

seek:   lda ptr3+1
        sta PPUADDR
        lda ptr3
        sta PPUADDR
        rts
step:   inc ptr3
        bne :+
        inc ptr3+1
:       rts
dec16:  lda tmp3                ; compte - 1 ; Z : fini
        bne :+
        dec tmp4
:       dec tmp3
        lda tmp3
        ora tmp4
        rts
gam:    lda #1                  ; gamma d'Elias entrelacé -> tmp3, tmp4
        sta tmp3
        lda #0
        sta tmp4
@gl:    jsr bit1
        bcc @gr
        jsr bit1
        rol tmp3
        rol tmp4
        jmp @gl
@gr:    rts
bit1:   asl tmp1                ; bit suivant -> C
        bne @br
        jsr get
        sec
        rol a
        sta tmp1
@br:    rts
get:    lda (ptr1),y            ; (Y = 0)
        inc ptr1
        bne @g1
        inc ptr1+1
        pha
        lda ptr1+1
        cmp #$A0                ; fin de la page : la suivante, de nouveau en $8000
        bne @g0
        lda #$80
        sta ptr1+1
        inc tmp2
        jsr map
@g0:    pla
@g1:    rts
map:    lda #6
        sta MMC3_SEL
        lda tmp2
        sta MMC3_DATA
        rts
