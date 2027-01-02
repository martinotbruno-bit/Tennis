; Royal Martinot — (3.77b) stade en perspective, rangées 4 et 5 : la case de
; la rambarde (public fixe jusqu'à elle, rambarde exacte) devient, quand la
; rangée se lève pour l'ola, la case de public fabriquée (st_edge.inc,
; généré). Appelée par st_row_f (strow.s, far_call) : A = rangée (0 ou 1),
; X = debout ; rend A, X inchangés, ou X = $FF si le tampon de la trame
; est plein (à refaire).

.export _st_edge_f
.import _vram_buf
.importzp _vram_len, tmp1, tmp2, tmp3

.segment "BANK23"                ; (4.01 : 23 de nouveau, place libérée ; 20 en 4.00)

_st_edge_f:
        stx tmp2                ; debout
        sta tmp1                ; rangée
        asl a
        adc tmp1
        asl a                   ; rangée * 6
        tay
        ldx _vram_len
        cpx #96 - 8 + 1
        bcs @full
        lda #2
        sta tmp3
@c:     lda #$20
        sta _vram_buf,x
        lda st_edge,y
        sta _vram_buf+1,x
        lda #1
        sta _vram_buf+2,x
        lda tmp2
        beq @d
        iny                     ; debout : case fabriquée
@d:     lda st_edge+1,y
        sta _vram_buf+3,x
        lda tmp2
        bne @e
        iny
@e:     iny
        iny
        txa
        clc
        adc #4
        tax
        dec tmp3
        bne @c
        lda #$FF
        sta _vram_buf,x
        stx _vram_len
        lda tmp1
        ldx tmp2
        rts
@full:  ldx #$FF
        rts

.include "st_edge.inc"
