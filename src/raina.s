; Royal Martinot — (4.03) pluie : gouttes animées, en assembleur (banque 23)
; (en C, extras.c : le double en perspective perdait 7,6 % de ses images
; sous la pluie, 1,3 % sans). Même rendu : 10 gouttes, 5 px vers le bas et
; 1 vers la gauche par trame, reparties en haut (y 32 à 159, x 40 à 219)
; sous y 24 ou au-delà de y 230 ; une sur deux dessinée par trame (tuile 4,
; attribut 3 : 8 sprites par ligne au plus).
.export _rain_tick, _rain_draw
.import _rand8, _oam_buf
.importzp _oam_i, _frame_cnt, tmp1
ri = tmp1

NRAIN = 10

.segment "WBSS"
rain_x: .res NRAIN
rain_y: .res NRAIN

.segment "BANK23"
_rain_tick:
        ldx #NRAIN-1
@l:     lda rain_y,x
        clc
        adc #5
        sta rain_y,x
        dec rain_x,x
        cmp #231
        bcs @new
        cmp #24
        bcs @n
@new:   stx ri
        jsr _rand8              ; (rend X à 0)
        and #127
        clc
        adc #32
        ldx ri
        sta rain_y,x
        jsr _rand8
        cmp #180                ; x de 40 à 219
        bcc :+
        sbc #128                ; (C = 1)
:       adc #40
        ldx ri
        sta rain_x,x
@n:     dex
        bpl @l
        rts

_rain_draw:
        lda _frame_cnt
        and #1
        tay                     ; goutte : une sur deux
        ldx _oam_i
@l:     lda rain_y,y
        sec
        sbc #1
        sta _oam_buf,x
        lda #4
        sta _oam_buf+1,x
        lda #3
        sta _oam_buf+2,x
        lda rain_x,y
        sta _oam_buf+3,x
        txa
        clc
        adc #4
        bcs @f                  ; (OAM pleine : oam_i reste sur le dernier sprite, comme spr1)
        tax
        iny
        iny
        cpy #NRAIN
        bcc @l
@f:     stx _oam_i
        rts
