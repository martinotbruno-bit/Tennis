; Royal Martinot — (3.65) parade (gmpar.c ; ce code en banque 9, par far_call) :
; balancement du bus, confettis, drapeaux et ballons, en assembleur (en C,
; parx.c, la parade ne tenait plus dans une trame).
;  - par_sway(t) : fly_x[0] = 0 ou 1 (la bande du bus se balance d'un
;    pixel), rendu pour décaler le champion et la coupe ;
;  - par_spr(t), appelé en dernier (si l'OAM est pleine, ce sont ces
;    sprites-là qui manquent, pas les nacelles de la London Eye) :
;    12 confettis tombés des fenêtres (ils suivent les immeubles), 4
;    drapeaux au-dessus du public du premier plan (tuile $FE, 2 px par
;    trame comme la rue), 5 ballons qui montent en ondulant (tuile $FD).
; Tuiles $FD et $FE : écrites par par_x_f (parx.c, banque 23).
.export _par_sway, _par_spr
.import _oam_buf, _confetti_tile
.importzp _oam_i, _fly_x, tmp1, tmp2, tmp3, tmp4, ptr1, ptr2

.segment "BANK9"
sway_t: .byte 0, 0, 1, 1, 1, 1, 0, 0

; u8 __fastcall__ par_sway(u16 t)
_par_sway:
    lsr a
    lsr a
    lsr a
    and #7
    tay
    lda sway_t,y
    sta _fly_x
    ldx #0
    rts

; void __fastcall__ par_spr(u16 t) : A = t (octet bas), X = octet haut
_par_spr:
    sta tmp1                ; t
    stx tmp2
    txa
    lsr a
    lda tmp1
    ror a
    sta tmp3                ; b = (u8)(t >> 1)
    lda tmp2
    sta ptr1+1
    lda tmp1
    lsr ptr1+1
    ror a
    lsr ptr1+1
    ror a
    lsr ptr1+1
    ror a
    sta tmp4                ; (u8)(t >> 3)
    ; --- confettis : y = t + 21 i + (t >> (i & 1)) + 19 i, montrés si < 176
    ;     (OAM : y + 24 - 1) ; x = 37 i + 16 - t + (((t >> 3) + i) & 3)
    lda tmp1
    sta ptr1                ; t + 21 i
    lda #0
    sta ptr1+1              ; 19 i
    sta ptr2+1              ; i
    lda #16
    sec
    sbc tmp1
    sta ptr2                ; 37 i + 16 - t
@cf:
    lda ptr2+1
    lsr a
    lda tmp1
    bcc :+
    lda tmp3
:   clc
    adc ptr1
    clc
    adc ptr1+1
    cmp #176
    bcs @cfn
    adc #23
    ldx _oam_i
    sta _oam_buf,x
    lda tmp4
    clc
    adc ptr2+1
    and #3
    clc
    adc ptr2
    sta _oam_buf+3,x
    lda _confetti_tile
    sta _oam_buf+1,x
    lda ptr2+1
    and #6
    asl a
    asl a
    asl a
    asl a
    asl a
    sta tmp2
    lda ptr2+1
    and #1
    ora #2
    ora tmp2
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    bcc :+
    rts
:
    sta _oam_i
@cfn:
    lda ptr1
    clc
    adc #21
    sta ptr1
    lda ptr1+1
    clc
    adc #19
    sta ptr1+1
    lda ptr2
    clc
    adc #37
    sta ptr2
    inc ptr2+1
    lda ptr2+1
    cmp #12
    bne @cf
    ; --- drapeaux : x = 64 i + 24 - 2 t, y = 200 - 2 (((t >> 3) + i) & 1)
    lda tmp1
    asl a
    sta tmp2
    lda #24
    sec
    sbc tmp2
    sta ptr2
    lda #0
    sta ptr2+1
@fl:
    lda tmp4
    clc
    adc ptr2+1
    and #1
    asl a
    sta tmp2
    lda #199
    sec
    sbc tmp2
    ldx _oam_i
    sta _oam_buf,x
    lda ptr2
    sta _oam_buf+3,x
    lda #$FE
    sta _oam_buf+1,x
    lda ptr2+1
    and #1
    ora #2
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    bcs @full
    sta _oam_i
    lda ptr2
    clc
    adc #64
    sta ptr2
    inc ptr2+1
    lda ptr2+1
    cmp #4
    bne @fl
    ; --- ballons : y = 180 - (b + 51 i), montrés de 8 à 179 ;
    ;     x = 53 i + 20 - b + ((y >> 4) & 1)
    lda tmp3
    sta ptr1                ; b + 51 i
    lda #20
    sec
    sbc tmp3
    sta ptr2                ; 53 i + 20 - b
    lda #0
    sta ptr2+1
@bl:
    lda #180
    sec
    sbc ptr1
    cmp #180
    bcs @bln
    cmp #8
    bcc @bln
    sta tmp2
    sbc #1                  ; (retenue mise : y >= 8)
    ldx _oam_i
    sta _oam_buf,x
    lda tmp2
    lsr a
    lsr a
    lsr a
    lsr a
    and #1
    clc
    adc ptr2
    sta _oam_buf+3,x
    lda #$FD
    sta _oam_buf+1,x
    lda ptr2+1
    and #1
    ora #2
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    bcs @full
    sta _oam_i
@bln:
    lda ptr1
    clc
    adc #51
    sta ptr1
    lda ptr2
    clc
    adc #53
    sta ptr2
    inc ptr2+1
    lda ptr2+1
    cmp #5
    bne @bl
@full:
    rts
