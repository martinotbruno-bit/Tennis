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
.importzp ptr1, ptr2, ptr3, ptr4, tmp1, tmp2, tmp3, tmp4, sreg
.import _vram_buf, _vbuf_reset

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
        asl tmp1
        bne :+
        jsr refill
:       bcs @new
        jsr gam
        jsr adv                 ; destination += n ; X, tmp4 : compte
        ldy ptr1                ; (Y : octet bas, ptr1 aligné : iny passe la page)
        lda #0
        sta ptr1
@ll:    lda (ptr1),y
        sta PPUDATA
        iny
        bne :+
        jsr pagex
:       dex
        bne @ll
        dec tmp4
        bne @ll
        sty ptr1
        ldy #0
        jsr bit1                ; après des littéraux : 0 dernier décalage, 1 nouveau
        bcs @new
        jsr gam
        jmp @cpy
@new:   jsr get
        cmp #$7F
        bne :+
        jmp @end
:       bcs @long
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
        lsr a
        sta ptr2+1
        lda #0
        ror a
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
@cpy:                           ; copie par blocs (au plus 128 octets, et pas plus que le décalage) :
        lda ptr3                ; relus en ptr3 - ptr2 dans vram_buf, puis écrits en ptr3
        sec
        sbc ptr2
        sta ptr4
        tax
        lda ptr3+1
        sbc ptr2+1
        sta ptr4+1
        ldy tmp4                ; cas courant, une seule passe : au plus 127 octets
        bne @blk                ; et pas plus que le décalage
        ldy tmp3
        bmi @blk
        ldy ptr2+1
        bne @one
        ldy ptr2
        cpy tmp3
        bcc @blk
@one:   sta PPUADDR
        stx PPUADDR
        lda PPUDATA
        ldx tmp3
:       lda PPUDATA
        sta _vram_buf-1,x
        dex
        bne :-
        lda ptr3+1
        sta PPUADDR
        lda ptr3
        sta PPUADDR
        ldx tmp3
:       lda _vram_buf-1,x
        sta PPUDATA
        dex
        bne :-
        ldy #0
        lda tmp3
        clc
        adc ptr3
        sta ptr3
        bcc :+
        inc ptr3+1
:       jmp @am
@blk:   lda #128                ; taille du bloc -> sreg
        ldx ptr2+1
        bne :+
        cmp ptr2
        bcc :+
        lda ptr2
:       ldx tmp4
        bne :+
        cmp tmp3
        bcc :+
        lda tmp3
:       sta sreg
        lda ptr4+1
        sta PPUADDR
        lda ptr4
        sta PPUADDR
        lda PPUDATA             ; (lecture tamponnée : la première est l'ancienne)
        ldx sreg                ; (à rebours : le premier octet en vram_buf[n - 1])
:       lda PPUDATA
        sta _vram_buf-1,x
        dex
        bne :-
        jsr seek
        ldx sreg
:       lda _vram_buf-1,x
        sta PPUDATA
        dex
        bne :-
        lda sreg                ; source, destination += bloc ; compte -= bloc
        clc
        adc ptr4
        sta ptr4
        bcc :+
        inc ptr4+1
:       lda sreg
        clc
        adc ptr3
        sta ptr3
        bcc :+
        inc ptr3+1
:       lda tmp3
        sec
        sbc sreg
        sta tmp3
        bcs :+
        dec tmp4
:       ora tmp4
        bne @blk
        ldy #0
        jmp @am
@end:   lda #6                  ; rendre $8000 à la banque 25 (far_call la remet ensuite)
        sta MMC3_SEL
        lda _cur_bank
        asl a
        sta MMC3_DATA
        jmp _vbuf_reset         ; (vram_buf a servi de tampon)

seek:   lda ptr3+1
        sta PPUADDR
        lda ptr3
        sta PPUADDR
        rts
adv:    lda tmp3                ; destination += compte ; X = octet bas, tmp4 = passes
        clc
        adc ptr3
        sta ptr3
        lda tmp4
        adc ptr3+1
        sta ptr3+1
        ldx tmp3
        beq :+
        inc tmp4
:       rts
gam:    lda #1                  ; gamma d'Elias entrelacé -> tmp3, tmp4 (bits lus en ligne)
        sta tmp3
        lsr a
        sta tmp4
@gl:    asl tmp1
        bne :+
        jsr refill
:       bcc @gr
        asl tmp1
        bne :+
        jsr refill
:       rol tmp3
        rol tmp4
        jmp @gl
@gr:    rts
bit1:   asl tmp1                ; bit suivant -> C
        bne brt
refill: jsr get                 ; octet de bits suivant (sentinelle en bas)
        sec
        rol a
        sta tmp1
brt:    rts
get:    lda (ptr1),y            ; (Y = 0)
        inc ptr1
        bne @g1
        pha
        jsr pagex
        pla
@g1:    rts
pagex:  inc ptr1+1              ; fin de la page : la suivante, de nouveau en $8000
        lda ptr1+1
        cmp #$A0
        bne pxr
        lda #$80
        sta ptr1+1
        inc tmp2
map:    lda #6
        sta MMC3_SEL
        lda tmp2
        sta MMC3_DATA
pxr:    rts
