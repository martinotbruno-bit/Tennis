; Royal Martinot — (3.65) parade (gmpar.c ; ce code en banque 9, par far_call) :
; balancement du bus, confettis, drapeaux et ballons, en assembleur (en C,
; parx.c, la parade ne tenait plus dans une trame).
;  - par_sway(t) : bus_dy = 0 à 3 et split_l = 135 - bus_dy (le bus rebondit
;    sur les pavés : bandes du mode 7, crt0.s), rendu pour que le champion
;    et la coupe suivent le bus ;
;  - par_spr(t), appelé en dernier (si l'OAM est pleine, ce sont ces
;    sprites-là qui manquent, pas les nacelles de la London Eye) :
;    12 confettis tombés des fenêtres (ils suivent les immeubles), 4
;    drapeaux au-dessus du public du premier plan (tuile $FE, 2 px par
;    trame comme la rue), 5 ballons qui montent en ondulant (tuile $FD).
; Tuiles $FD et $FE : écrites par par_x_f (parx.c, banque 23).
.export _par_sway, _par_spr, _par_cab_f
.import _oam_buf, _confetti_tile, _split_l, _c_dbl
.importzp _oam_i, _fly_x, _bus_dy, tmp1, tmp2, tmp3, tmp4, ptr1, ptr2

.segment "BANK9"
sway_t: .byte 0, 1, 2, 1, 0, 0, 1, 0, 0, 2, 3, 2, 1, 0, 0, 0   ; (cahots : 4 trames par valeur)

; u8 __fastcall__ par_sway(u16 t)
_par_sway:
    lsr a
    lsr a
    and #15
    tay
    lda #0
    sta _fly_x
    lda sway_t,y
    sta _bus_dy
    eor #$FF
    sec
    adc #135
    sta _split_l
    lda _bus_dy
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

; ---------------------------------------------------------------------------
; (3.71) u16 __fastcall__ par_cab_f(u16 d) — banque 26 (23 avant la 4.00) : sprites du bus,
; d = son rebond (0 à 3). Avant couvert de l'impériale ($B2-$B7, 3 x 2),
; rehaussement arrière ($B8-$B9), pneus noirs (carré $FF derrière le décor,
; visible par l'anneau de couleur 0 de chaque roue) et, en simple, morceau
; de rambarde ($BA) devant le champion (appelé avant lui : l'OAM d'abord).
; En C (spr1), la parade ne tenait plus dans une trame.
.segment "RODATA26"
; x, y - 1 (OAM), tuile, attribut ; la rambarde en dernier (pas en double)
cab_t:
    .byte 182, 129, $B2, 3,  190, 129, $B3, 3,  198, 129, $B4, 3
    .byte 182, 137, $B5, 3,  190, 137, $B6, 3,  198, 137, $B7, 3
    .byte  50, 129, $B8, 3,   50, 137, $B9, 3
    .byte  76, 168, $FF, $23,  76, 176, $FF, $23,  164, 168, $FF, $23, 164, 176, $FF, $23
    .byte  84, 168, $FF, $23,  84, 176, $FF, $23,  172, 168, $FF, $23, 172, 176, $FF, $23
    .byte  92, 136, $BA, 3,  100, 136, $BA, 3
CAB_N = 16 * 4                  ; sans la rambarde

.segment "BANK26"
_par_cab_f:
    sta tmp1
    ldy #CAB_N
    lda _c_dbl
    bne :+
    ldy #CAB_N + 8
:   sty tmp2
    ldx _oam_i
    ldy #0
@loop:
    lda cab_t,y
    sta _oam_buf+3,x
    lda cab_t+1,y
    sec
    sbc tmp1
    sta _oam_buf,x
    lda cab_t+2,y
    sta _oam_buf+1,x
    lda cab_t+3,y
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    bcs @done                   ; (OAM pleine : oam_i reste sur le dernier sprite, comme spr1)
    tax
    iny
    iny
    iny
    iny
    cpy tmp2
    bne @loop
@done:
    stx _oam_i
    lda #0
    tax
    rts
