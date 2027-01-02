; Royal Martinot — (3.64) nacelles de la London Eye, dans le ciel de la
; parade (gmpar.c, banque 27 ; ce code en banque 9 depuis la 3.68) : 8 sprites qui
; tournent autour du moyeu (x 468, y 52 dans le décor de 512 px de large,
; défilé à 1 px par trame : x à l'écran = 468 - t), un tour en 256 trames.
; Tuile : le confetti (un point de 2 x 2 au milieu), palette 2 (or).
; (en assembleur : la banque 27 est presque pleine)
.export _eye_draw
.import _oam_buf, _confetti_tile
.importzp _oam_i, tmp1, tmp2, tmp3, tmp4, ptr1

.segment "BANK9"               ; (3.68 : banque 27 pleine ; appel par far_call depuis gmpar.c)
.include "gmeye_tab.inc"           ; eye_cos : 17 cos(angle) + 17, 64 angles

; u16 __fastcall__ eye_draw(u16 t) : A = t (octet bas), X = t (octet haut)
_eye_draw:
    sta tmp1
    stx tmp2
    txa                             ; angle de départ : (u8)(t >> 2)
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta tmp3
    lda tmp1
    lsr a
    lsr a
    ora tmp3
    sta tmp3
    sec                             ; d = 468 - 4 - 17 - t (point au milieu de la tuile, table de 0 à 34)
    lda #<447
    sbc tmp1
    sta ptr1
    lda #>447
    sbc tmp2
    sta ptr1+1
    lda #8
    sta tmp4
@loop:
    lda tmp3
    and #63
    tay
    lda eye_cos,y
    clc
    adc ptr1
    tax                             ; x à l'écran (modulo 512)
    lda ptr1+1
    adc #0
    and #1
    bne @next                       ; (au-delà de 256 : hors de l'écran)
    cpx #249
    bcs @next
    txa
    ldx _oam_i
    sta _oam_buf+3,x
    lda tmp3
    clc
    adc #48                         ; sin = cos (angle - 16)
    and #63
    tay
    lda eye_cos,y
    clc
    adc #52-6-17                    ; y (OAM : une ligne plus haut)
    sta _oam_buf,x
    lda _confetti_tile
    sta _oam_buf+1,x
    lda #2
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    bcs @next                       ; (OAM pleine)
    sta _oam_i
@next:
    lda tmp3
    clc
    adc #8
    sta tmp3
    dec tmp4
    bne @loop
    lda #0
    tax
    rts
