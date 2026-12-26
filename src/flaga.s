; (3.79) drapeaux des supporters, 16 x 16 px en 3 sprites (train.c,
; flags_draw : tests du lieu et du moment en C, dessin ici, en assembleur :
; en C, la banque 20 débordait). A = jeu de positions (0 stade et salle,
; 1 club et parc, 2 château).
;   tuiles $F6/$F7 : moitié gauche de l'étoffe, $F8/$F9 : moitié droite,
;   $FB : bas de la hampe et poing (tools/gen_assets.py) ; les deux
;   moitiés changent tour à tour (code de Gray) : l'étoffe ondule.
;   Hauteurs toutes différentes d'une tribune à l'autre : au plus 3 sprites
;   de drapeau sur une ligne de l'écran (8 au plus par ligne : pas de
;   clignotement avec les joueurs). y 0 : pas de drapeau.
.export _flags_a
.importzp _oam_i, _frame_cnt, tmp1, tmp2, tmp3, tmp4, ptr1
.import _oam_buf

.segment "BANK20"
fl_x: .byte 8, 16, 8, 232, 224, 232
fl_y: .byte 40, 96, 152, 68, 124, 176      ; stade, salle (bas du plus bas : ligne 191, au-dessus du bandeau)
      .byte 44, 100, 156, 52, 108, 164     ; club, parc : le poing sur un banc
      .byte 92, 156, 0, 100, 164, 0        ; château : sur les balcons
fl_g: .byte 0, 1, 3, 2

_flags_a:
        sta tmp1                ; k * 6 : début de la rangée de fl_y
        asl a
        adc tmp1
        asl a
        sta ptr1                ; index dans fl_y
        lda #0
        sta ptr1+1              ; i (0 à 5)
@loop:  ldx ptr1
        lda fl_y,x
        beq @next
        sec
        sbc #1                  ; (l'écran affiche le sprite une ligne plus bas)
        sta tmp2
        lda _frame_cnt
        lsr a
        lsr a
        lsr a
        clc
        adc ptr1+1
        and #3
        tax
        lda fl_g,x
        tay
        and #1
        ora #$F6
        sta tmp3                ; moitié gauche
        tya
        lsr a
        ora #$F8
        sta tmp4                ; moitié droite
        ldx _oam_i
        cpx #241
        bcs @done
        ldy ptr1+1
        lda fl_x,y
        sta _oam_buf+3,x        ; sprite 1 : x
        clc
        adc #8
        sta _oam_buf+7,x        ; sprite 2 : x + 8
        lda tmp2
        sta _oam_buf,x
        sta _oam_buf+4,x
        adc #8
        sta _oam_buf+8,x        ; sprite 3 (hampe) : y + 8
        lda #$FB
        sta _oam_buf+9,x
        cpy #3
        bcs @right
        lda tmp3                ; tribune de gauche : palette 0, hampe à gauche
        sta _oam_buf+1,x
        lda tmp4
        sta _oam_buf+5,x
        lda fl_x,y
        sta _oam_buf+11,x
        lda #0
        beq @attr
@right: lda tmp4                ; de droite : palette 1, retourné, hampe côté court
        sta _oam_buf+1,x
        lda tmp3
        sta _oam_buf+5,x
        lda _oam_buf+7,x
        sta _oam_buf+11,x
        lda #$41
@attr:  sta _oam_buf+2,x
        sta _oam_buf+6,x
        sta _oam_buf+10,x
        txa
        clc
        adc #12
        sta _oam_i
@next:  inc ptr1
        inc ptr1+1
        lda ptr1+1
        cmp #6
        bcs @done
        jmp @loop
@done:  rts
