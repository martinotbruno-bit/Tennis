; Royal Martinot — (3.98) poignée de main au filet (cut_build, highlight.c,
; image TZ_HANDSHAKE) : sous la bande du filet, le fond de l'image était uni
; (tuile 0, palette de la peau, sans blanc) : les mailles ne se voyaient que
; sur le joueur. Les cases vides sous la bande (tuiles $00, $F8, $FB)
; prennent la tuile $FD (mailles en couleur 3) ; les blocs de couleurs qui
; n'ont que des mailles passent en palette 3 (blanc en couleur 3, comme la
; bande). A : première rangée du sol. Écran coupé. Tampons : ceux du zoom
; (inutilisés à la fin du match). Banque 11.
.export _net_mesh_f
.import _zb_nt, _zb_at
.importzp tmp1, tmp2, tmp3, tmp4
ROWS = _zb_nt                   ; deux rangées (64 octets)
AT   = _zb_at
NM_T = $FD
.segment "BANK11"
_net_mesh_f:
    cmp #30
    bcc :+
    lda #29
:   sta tmp4                    ; d (rangée du sol)
    lda #$0F
    ldx #NM_T << 4 & $FF
    jsr setadr
    ldy #0
@t: tya
    and #7
    tax
    lda mesh,x
    sta $2007
    iny
    cpy #16
    bne @t
    lda #$23
    ldx #$C0
    jsr setadr
    lda $2007
    ldx #0
@a: lda $2007
    sta AT,x
    inx
    cpx #64
    bne @a
    lda #6                      ; la bande : première rangée sans case vide
    sta tmp1
@f: lda tmp1
    cmp tmp4
    bcc :+
    jmp @end
:
    jsr rowadr
    lda $2007
    ldx #32
    ldy #0
@fr: lda $2007
    jsr isbg
    bne :+
    iny
:   dex
    bne @fr
    tya
    beq @found
    inc tmp1
    bne @f
@found:
    lda tmp1
    and #$FE                    ; (paires de rangées alignées sur les blocs de couleurs)
    sta tmp1
@loop:
    lda tmp1
    cmp tmp4
    bcc :+
    jmp @end
:
    jsr rowadr
    lda $2007
    ldx #0
@r: lda $2007
    sta ROWS,x
    inx
    cpx #64
    bne @r
    ldx #63
@p: lda ROWS,x
    jsr isbg
    bne :+
    lda #NM_T
    sta ROWS,x
:   dex
    bpl @p
    ldx #0                      ; x = 2 x numéro du bloc
@j: lda ROWS,x
    and ROWS+1,x
    and ROWS+32,x
    and ROWS+33,x
    cmp #NM_T                   ; (seule $FD, ou $FF absente, donne $FD)
    bne @nj
    stx tmp2
    txa
    lsr a
    and #1
    sta tmp3
    lda tmp1
    and #2
    ora tmp3
    tay                         ; quart du bloc d'attributs
    lda tmp1
    and #$FC
    asl a
    sta tmp3
    txa
    lsr a
    lsr a
    clc
    adc tmp3
    tax
    lda AT,x
    ora m3,y
    sta AT,x
    ldx tmp2
@nj: inx
    inx
    cpx #32
    bne @j
    jsr rowadr
    ldx #0
@w: lda ROWS,x
    sta $2007
    inx
    cpx #64
    bne @w
    inc tmp1
    inc tmp1
    jmp @loop
@end:
    lda #$23
    ldx #$C0
    jsr setadr
    ldx #0
@wa: lda AT,x
    sta $2007
    inx
    cpx #64
    bne @wa
    lda #0
    tax
    rts
rowadr:
    lda tmp1
    lsr a
    lsr a
    lsr a
    ora #$20
    pha
    lda tmp1
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    pla
setadr:
    bit $2002
    sta $2006
    stx $2006
    rts
isbg:
    cmp #0
    beq :+
    cmp #$F8
    beq :+
    cmp #$FB
:   rts
mesh: .byte $80, $41, $22, $14, $08, $14, $22, $41
m3:   .byte $03, $0C, $30, $C0
