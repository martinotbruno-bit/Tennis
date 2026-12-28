; Royal Martinot — (3.75) fond de la vue d'arbitrage à l'échelle (banque 6,
; appelé par hawk_build_f, hawk.c) : tuiles et écran 1, avec, dans un angle,
; la ligne perpendiculaire la plus proche (à l'écran à moins de 110 px).
;
; Entrées : _hk_ax (1 : ligne principale horizontale), _hk_s (échelle, px par
; cm), _hk_lw (épaisseur des lignes, px). Rend la coordonnée de la balle sur
; l'autre axe (128 ou 120, ou décalée pour placer la seconde ligne à la
; bonne distance). Ligne principale : cases 15 et 16 ; seconde : bord aligné
; sur une case (k2, k2 + 1). Comme au vrai court, une ligne s'arrête sur
; l'autre : ligne de côté (ou médiane) côté filet, sauf la ligne de côté au
; service ; ligne de fond en double, ou de service sur une ligne de côté,
; côté centre (lo, hi : cases où chacune existe le long de l'autre axe).
; Tuiles : 0 surface, 1 ligne, 2 bord de la principale (m px), 3 bord de la
; seconde, 4 croisement des deux bords.

.export _hawk_bg, _hk_ax, _hk_s, _hk_lw
.export _hk_k2 := k2, _hk_tx := xx, _hk_ty := yy   ; (4.00) seconde ligne ($F0 : aucune) ; puis place du titre de la vue (hktitle.c), lue par highlight.c
.import _hl_sfr, _hl_sbx, _hl_sby, _cfg
.importzp tmp1, tmp2, tmp3, tmp4

CFG_DOUBLES = 1
NET_Y = 132
CENTER_X = 128

.segment "WBSS"                  ; (3.96 : avant, SAVEWK ; place prise par le bloc SAVEBR, best.s)
_hk_ax: .res 1
_hk_s:  .res 1
_hk_lw: .res 1
k2:     .res 1
lo1:    .res 1
hi1:    .res 1
lo2:    .res 1
hi2:    .res 1
zc:     .res 1
pp:     .res 1                  ; ligne seconde : [pp, pp + ww) px du court
ww:     .res 1
ls:     .res 1                  ; la verticale est une ligne de côté
sv:     .res 1                  ; service
side:   .res 1                  ; ligne après la balle (droite, bas)
mm:     .res 1
vb:     .res 1
c0:     .res 1
jj:     .res 1
yy:     .res 1
xx:     .res 1
t1:     .res 1

.segment "BANK6"
_hawk_bg:   ldx #0
    stx lo1
    stx lo2
    stx side
    inx
    stx ww
    stx ls
    lda #31
    sta hi1
    sta hi2
    lda #$F0                    ; (aucune seconde ligne : jamais égal à une case)
    sta k2
    lda _hl_sfr+1               ; bit 13 : service
    and #$20
    sta sv
    ; ligne verticale de côté ou médiane (carré visé : bit 12, celui de gauche)
    lda sv
    beq @lsok
    lda #$10
    bit _hl_sfr+1
    lda _hl_sbx
    beq :+
    cmp #101
    bcc @lsok                   ; carré gauche, côté gauche : ligne de côté
    bcs @med
:   cmp #155
    bcs @lsok
@med:
    dec ls                      ; médiane (au service seulement)
@lsok:
    ldx _hk_ax
    beq @vert
    ; principale horizontale : seconde verticale (balle en x) : ligne de
    ; côté simple ou double (vtab), médiane au service
    lda _hl_sbx
    sta tmp2
    lda #128
    sta zc
    ldy #0
    lda sv
    bne :+
    lda _cfg+CFG_DOUBLES
    beq :+
    ldy #2
:   lda tmp2
    cmp #CENTER_X
    bcc :+
    iny
:   lda vtab,y
    ldx sv
    beq @pok
    ldx ls
    bne @pok
    lda #CENTER_X
    bne @pok
@vert:
    ; principale verticale : seconde horizontale (balle en y) : ligne de
    ; service ou de fond (2 px) de sa moitié
    lda _hl_sby
    sta tmp2
    lda #120
    sta zc
    ldy #0
    lda sv
    bne :+
    inc ww
    ldy #2
:   lda tmp2
    cmp #NET_Y
    bcc :+
    iny
:   lda htab,y
@pok:
    sta pp
    ; n : écart balle - ligne en demi-pixels (centre de la balle au milieu de
    ; son pixel, précision 7 cm) ; side : ligne après la balle
    sec
    sbc tmp2
    beq @on
    bcc @bef
    inc side
    asl a
    sbc #0                      ; (retenue nulle : 2 d - 1)
    jmp @n
@bef:
    lda tmp2
    sec
    sbc pp
    sec
    sbc ww
    bcc @on
    asl a
    ora #1
    bne @n
@on:
    lda #0
@n:
    cmp #16                     ; (16 demi-pixels : 113 cm, hors de l'écran)
    bcs @far
    ; cm = n * 7,125 ; off = cm * S (110 px au plus)
    sta tmp1
    asl a
    asl a
    asl a
    sec
    sbc tmp1
    sta tmp3
    lda tmp1
    lsr a
    lsr a
    lsr a
    clc
    adc tmp3
    sta tmp1
    lda #0
    ldx _hk_s
@ms:
    clc
    adc tmp1
    dex
    bne @ms
    cmp #110
    bcc :+
@far:
    jmp @nosec
:   sta tmp3                    ; off
    ; bord de la ligne à l'écran, case k2 = (bord + 4) / 8
    ldx side
    beq :+
    clc
    adc zc
    bcc @ed                     ; (toujours)
:   lda zc
    sec
    sbc tmp3
    sec
    sbc _hk_lw
@ed:   clc
    adc #4
    lsr a
    lsr a
    lsr a
    cmp #2
    bcc @nosec
    ldx _hk_ax
    cmp #28
    bcc :+
    cpx #0
    beq @nosec
    cmp #30
    bcs @nosec
:   sta k2
    ; balle : k2 * 8 - off (ligne après), k2 * 8 + lw + off (avant)
    asl a
    asl a
    asl a
    ldx side
    beq :+
    sec
    sbc tmp3
    jmp @zc
:   clc
    adc _hk_lw
    adc tmp3
@zc:   sta zc
    ; V (verticale) s'arrête côté filet sauf ligne de côté au service ;
    ; H s'arrête côté centre : en double hors service, ou au service sur une
    ; ligne de côté
    lda sv
    beq :+
    lda ls                      ; service : V s'arrête si médiane, H si côté
    eor #1
    sta tmp1
    lda ls
    jmp :++
:   lda #1                      ; hors service : V s'arrête, H en double
    sta tmp1
    lda _cfg+CFG_DOUBLES
:   sta tmp2                    ; tmp1 : V s'arrête, tmp2 : H s'arrête
    ldx _hk_ax
    beq @tv
    ; principale H (lo1/hi1 en colonnes), seconde V (lo2/hi2 en rangées)
    lda tmp2
    beq :+
    lda pp
    jsr cut1x
:   lda tmp1
    beq @nosec
    lda _hl_sby
    jsr cut2y
    jmp @nosec
@tv:   ; principale V (lo1/hi1 en rangées), seconde H (lo2/hi2 en colonnes)
    lda tmp1
    beq :+
    lda _hl_sby
    jsr cut1y
:   lda tmp2
    beq @nosec
    lda _hl_sbx
    jsr cut2x
@nosec:   ; ---- tuiles 0 à 4
    lda _hk_lw
    and #7
    sta mm
    tax
    lda #$FF
:   dex
    bmi :+
    lsr a
    bpl :-                      ; (toujours)
:   eor #$FF
    sta vb                      ; bord vertical : m bits de gauche
    bit $2002
    lda #0
    sta $2006
    sta $2006
    sta jj
    ; tuile jj, plan 1 : bit 7 ligne pleine, bit 0 bord horizontal (H : x < m
    ; rangées du haut), bit 1 bord vertical (vb) ; plan 0 : l'inverse
@tl:
    ldy jj
    lda _hk_ax
    beq :+
    tya
    clc
    adc #5
    tay
:   lda tsel,y
    sta tmp4
    lda #1
    sta t1
@pl:
    ldx #0
@ti:
    lda tmp4
    lsr a                       ; (bit 0 : bord horizontal)
    lda #0
    bcc :+
    cpx mm
    bcs :+
    lda #$FF
:   sta tmp3
    lda tmp4
    and #2
    beq :+
    lda vb
:   ora tmp3
    bit tmp4
    bpl :+
    lda #$FF
:   ldy t1
    beq :+
    eor #$FF                    ; plan 0 : surface
:   sta $2007
    inx
    cpx #8
    bne @ti
    dec t1
    bpl @pl
    inc jj
    lda jj
    cmp #5
    bne @tl
    ; ---- écran 1 : r1 (0, 1 ou 2 : hors de la principale, sa 1re ou 2e
    ; case) et r2 (de même pour la seconde) donnent la tuile (ctab ; lignes
    ; de 8 px et plus : case pleine puis bord ; moins : un seul bord)
    lda #0
    ldx _hk_lw
    cpx #8
    bcs :+
    lda #9
:   sta c0
    bit $2002
    lda #$24
    sta $2006
    lda #0
    sta $2006
    sta yy
@ry:
    lda #0
    sta xx
@rx:
    ; j : case le long de l'axe principal, j2 le long de l'autre
    lda _hk_ax
    beq :+
    lda yy
    ldx xx
    jmp :++
:   lda xx
    ldx yy
:   sta jj                      ; j (X : j2)
    ldy #0
    cpx lo1
    bcc @a
    cpx hi1
    beq :+
    bcs @a
:   lda jj
    sec
    sbc #15
    cmp #2
    bcs @a
    adc #1
    tay
@a: sty t1
    ldy #0
    lda jj
    cmp lo2
    bcc @b
    cmp hi2
    beq :+
    bcs @b
:   txa
    sec
    sbc k2
    cmp #2
    bcs @b
    adc #1
    tay
@b: sty tmp3
    lda t1
    asl a
    adc t1
    adc tmp3
    adc c0
    tax
    lda ctab,x
    sta $2007
    inc xx
    lda xx
    cmp #32
    bne @rx
    inc yy
    lda yy
    cmp #30
    bne @ry
    lda zc
    rts

; la principale existe du côté intérieur de la seconde : A, position (px)
; de la ligne ou de la balle le long de l'autre axe
cut1x:   cmp #CENTER_X
    bcc cut1lo
    bcs cut1hi
cut1y:   cmp #NET_Y
    bcs cut1hi
cut1lo:   lda k2
    sta lo1
    rts
cut1hi:   ldx k2
    inx
    stx hi1
    rts
cut2x:   cmp #CENTER_X
    bcc cut2lo
    bcs cut2hi
cut2y:   cmp #NET_Y
    bcs cut2hi
cut2lo:   lda #15
    sta lo2
    rts
cut2hi:   lda #16
    sta hi2
    rts

.segment "BANK6"
; sélection par tuile (surface, ligne, bord principal, bord second, croisement) :
; principale verticale, puis horizontale
vtab:   .byte 74, 182, 54, 202     ; lignes de côté : simple, double
htab:   .byte 87, 177, 47, 216     ; lignes de service, de fond (haut, bas)
ctab:   .byte 0, 1, 3,  1, 1, 1,  2, 1, 4   ; lignes de 8 px et plus
        .byte 0, 3, 0,  2, 4, 2,  0, 3, 0   ; moins de 8 px
tsel:   .byte 0, $80, 2, 1, 3
        .byte 0, $80, 1, 2, 3
