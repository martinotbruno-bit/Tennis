; Royal Martinot — (3.71) tour d'honneur : l'ola qui suit le champion et le
; salut des virages (gmtour.c, banque 23 pleine ; ici banque 16, far_call ;
; en assembleur : 815 octets en C). Le public : T_FANA assis, T_UP debout,
; T_ARM bras tendus (deux tuiles chacun, en damier). État : gmtour.h (TS).
;
; u16 __fastcall__ tour_ola_f(u16 t)
;  - l'ola : la crête (bras tendus, 3 tranches) se tient au-dessus du
;    champion, une tranche par 2 trames au plus (il en fait une toutes les
;    4), arrêtée quand il s'arrête. Trame paire : la tête se lève, la
;    suivante tend les bras ; trame impaire : la queue baisse les bras, la
;    dernière se rassoit ;
;  - (3.62) le virage salué répond : ses rangées debout ondulent (une
;    rangée toutes les 2 trames, motif inversé toutes les 8 trames).
; Tranches du tour des tribunes, dans le sens du champion : 0-63 le bas de
; gauche à droite, 64-81 le virage droit vers le haut, 82-145 le haut de
; droite à gauche, 146-163 le virage gauche vers le bas.

.export _tour_ola_f
.import _vram_buf, _zb_nt
.importzp _vram_len, tmp1, tmp2, tmp3, tmp4, ptr1

G_X    = _zb_nt + 2
G_Y    = _zb_nt + 4
G_DIR  = _zb_nt + 5
G_KEY  = _zb_nt + 8
G_HOLD = _zb_nt + 9
G_PEND = _zb_nt + 10
G_F    = _zb_nt + 11            ; (G->buf : motif inversé d'une rangée)
G_R1   = _zb_nt + 12            ; (dernière rangée d'une colonne)

OLA_N  = 164
T_FANA = $C0
T_UP   = $D2
T_ARM  = $D4
LANE_T = 134
VBUF_MAX = 96

.segment "BANK16"

_tour_ola_f:
        cpx #0
        bne @go
        cmp #2
        bcc @sal
@go:    and #1
        bne @odd
        jsr target
        clc
        adc #3
        cmp #OLA_N
        bcc :+
        sbc #OLA_N
:       sec
        sbc G_KEY               ; avance restante (modulo OLA_N)
        bcs :+
        adc #OLA_N
:       beq @sal
        cmp #OLA_N / 2
        bcs @sal
        ldx G_KEY
        inx
        cpx #OLA_N
        bcc :+
        ldx #0
:       stx G_KEY
        lda #1
        sta G_PEND
        lda #T_UP               ; la tête se lève
        sta tmp3
        txa
        jsr ola_set
        lda #T_ARM              ; la suivante tend les bras
        sta tmp3
        lda G_KEY
        sec
        sbc #1
        jsr ola_set
        jmp @sal
@odd:   lda G_PEND
        beq @sal
        lda #0
        sta G_PEND
        lda #T_UP               ; la queue baisse les bras
        sta tmp3
        lda G_KEY
        sec
        sbc #4
        jsr ola_set
        lda #T_FANA             ; la dernière se rassoit
        sta tmp3
        lda G_KEY
        sec
        sbc #5
        jsr ola_set
@sal:   lda G_HOLD              ; salut : rangée 10 + hold / 2, trames impaires
        lsr a
        bcc @end
        cmp #18
        bcs @end
        adc #10
        pha
        lda G_HOLD
        lsr a
        lsr a
        lsr a
        and #1
        sta G_F
        lda #T_UP
        sta tmp3
        ldx #0                  ; virage gauche, sauf x > 256
        lda G_X+1
        beq @l
        cmp #2
        bcs @r
        lda G_X
        beq @l
@r:     ldx #58
@l:     pla
        jsr row6
@end:   lda #0
        tax
        rts

; A = tranche la plus proche du champion
target:
        lda G_Y
        lsr a
        lsr a
        lsr a
        sta tmp2                ; rangée
        lda G_DIR
        cmp #1
        bne @t3
        lda #91                 ; virage droit, en montant
        sec
        sbc tmp2
        rts
@t3:    cmp #3
        bne @h
        lda tmp2                ; virage gauche, en descendant
        clc
        adc #136
        rts
@h:     lda G_X+1               ; colonne x / 8
        lsr a
        lda G_X
        ror a
        lsr a
        lsr a
        ldy G_Y
        cpy #LANE_T + 8
        bcs @b
        eor #$FF                ; le haut : 145 - colonne
        sec
        adc #145
@b:     rts

; tranche A (modulo OLA_N, A < 0 compris) en tuiles tmp3
ola_set:
        ldx #0
        stx G_F
        cmp #OLA_N
        bcc @ok
        adc #OLA_N - 1          ; (C = 1)
@ok:    sta tmp4
        cmp #64
        bcs @n1
        sta tmp1                ; le bas : colonne u, rangées 28-29
        ldx #28
        ldy #29
        bne col_rng
@n1:    cmp #82
        bcs @n2
        lda #91                 ; virage droit : rangée 91 - u
        sec
        sbc tmp4
        ldx #58
        bne row6
@n2:    cmp #146
        bcs @n3
        lda #145                ; le haut : colonne 145 - u, rangées 6-9
        sec
        sbc tmp4
        sta tmp1
        ldx #6
        ldy #9
        bne col_rng
@n3:    sec                     ; virage gauche : rangée u - 136
        sbc #136
        ldx #0
        ; (suite : row6)

; rangée A, colonnes X à X + 5, tuiles tmp3 (damier, inversé si G_F)
row6:
        sta tmp2
        stx tmp1
        txa
        eor tmp2
        eor G_F
        and #1
        ora tmp3
        ldx #6
        stx tmp4
        jmp emit

; colonne tmp1, rangées X à Y, tuiles tmp3 (damier)
col_rng:
        stx tmp2
        sty G_R1
@c:     lda tmp1
        eor tmp2
        and #1
        ora tmp3
        ldx #1
        stx tmp4
        jsr emit
        lda tmp2
        inc tmp2
        cmp G_R1
        bne @c
        rts

; tmp4 tuiles en (colonne tmp1, rangée tmp2), la première A, les suivantes
; alternées ; rien si le tampon de la trame est plein
emit:
        sta ptr1
        lda _vram_len
        clc
        adc tmp4
        adc #4
        cmp #VBUF_MAX + 1
        bcs @full
        ldx _vram_len
        lda tmp2
        lsr a
        lsr a
        lsr a
        ora #$20
        ldy tmp1
        cpy #32
        bcc :+
        ora #$04
:       sta _vram_buf,x
        lda tmp2
        asl a
        asl a
        asl a
        asl a
        asl a
        sta ptr1+1
        lda tmp1
        and #31
        ora ptr1+1
        sta _vram_buf+1,x
        lda tmp4
        sta _vram_buf+2,x
        inx
        inx
        inx
        ldy tmp4
        lda ptr1
@lp:    sta _vram_buf,x
        inx
        eor #1
        dey
        bne @lp
        lda #$FF
        sta _vram_buf,x
        stx _vram_len
@full:  rts
