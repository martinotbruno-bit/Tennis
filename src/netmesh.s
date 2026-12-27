; Royal Martinot — (3.98) poignée de main au filet (cut_build, highlight.c,
; image TZ_HANDSHAKE) : sous la bande du filet, le fond de l'image était uni
; (tuile 0, palette de la peau, sans blanc) : les mailles ne se voyaient que
; sur le joueur. Les cases vides sous la bande (tuiles $00, $F8, $FB)
; prennent des mailles noires : les blocs de couleurs qui n'en ont que
; passent en palette 0 (décor, noir en couleur 1 : tuile $FD) ; dans un bloc
; partagé avec le joueur, palettes 1 et 2, la tuile $FE (couleur 3, la
; couleur sombre du joueur, comme ses mailles : gen_teaser.py) ; palette 3
; (sans noir) : case laissée vide. Sur le joueur (blocs des palettes 1 et
; 2), les mailles de l'image étaient de la couleur du fond (bleu nuit) :
; ses tuiles prennent la même trame en couleur 3 sur leurs pixels de fond
; (sombre du joueur, noire pour la plupart). zb_map : tuiles à traiter. A : première rangée du sol. Écran coupé. Tampons : ceux du zoom
; (inutilisés à la fin du match). Banque 11.
.export _net_mesh_f, _net_spr_f
.importzp _oam_i
.import _oam_buf
.import _zb_nt, _zb_at, _zb_map
.importzp tmp1, tmp2, tmp3, tmp4
ROWS = _zb_nt                   ; deux rangées (64 octets)
AT   = _zb_at
NM_T = $FD
NM_S = $C5                      ; tuile de sprite des mailles (SWAP_BASE + 15 : après les lettres du titre)
R0   = _zb_nt+78                ; première rangée sous la bande
NL_N = _zb_nt+79                ; cases des blocs de palette 3 sous la bande : nombre,
NL   = _zb_nt+80                ; puis x, y de l'OAM (24 au plus) ; net_spr_f y pose des
                                ; sprites de mailles noires derrière le décor (seulement
                                ; sur le fond : ni sur les cordes ni sur la main)
.segment "BANK11"
_net_mesh_f:
    cmp #30
    bcc :+
    lda #29
:   sta tmp4                    ; d (rangée du sol)
    lda #$0F
    ldx #NM_T << 4 & $FF
    jsr setadr
    ldy #0                      ; $FD : plan 0 seul (couleur 1) ; $FE : les deux (couleur 3)
@t: tya
    and #$18
    cmp #8
    beq :+
    tya
    and #7
    tax
    lda mesh,x
    .byte $2C                   ; (bit : saute le lda #0)
:   lda #0
    sta $2007
    iny
    cpy #32
    bne @t
    lda #$1C                    ; tuile de sprite : plan 0 seul (couleur 1, noir de la palette du titre)
    ldx #NM_S << 4 & $FF
    jsr setadr
    ldy #0
@ts: tya
    and #8
    bne :+
    tya
    tax
    lda mesh,x
    .byte $2C
:   lda #0
    sta $2007
    iny
    cpy #16
    bne @ts
    lda #0
    sta NL_N
    tax
@z: sta _zb_map,x
    inx
    bne @z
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
:   jsr rowfull
    beq @f2
    inc tmp1
    bne @f
@f2: inc tmp1                   ; puis la première rangée sous la bande
    lda tmp1
    cmp tmp4
    bcs @f3
    jsr rowfull
    beq @f2
@f3: lda tmp1
    sta R0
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
@j: stx tmp2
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
    sta tmp3                    ; octet d'attributs
    lda ROWS,x
    and ROWS+1,x
    and ROWS+32,x
    and ROWS+33,x
    cmp #NM_T                   ; (seule $FD, ou $FF absente, donne $FD)
    bne @mix
    ldx tmp3                    ; mailles seules : palette 0
    lda m3,y
    eor #$FF
    and AT,x
    sta AT,x
    jmp @nj
@mix:
    ldx tmp3
    lda AT,x
    and m3,y
    beq @nj                     ; palette 0 : $FD (noir)
    cmp m3,y
    beq :+
    lda #NM_T + 1               ; palettes 1, 2 : $FE
    .byte $2C
:   lda #0                      ; palette 3 : vide
    sta tmp3
    ldy #3
@o: lda ofs,y
    clc
    adc tmp2
    tax
    lda ROWS,x
    cmp #NM_T
    bne @img
    lda tmp3
    sta ROWS,x
    bne @od
    jmp @sp                     ; (palette 3 : case vide, sprite de mailles)
@img:
    ldx tmp3
    bne :+
    tax                         ; palette 3 (blanc en couleur 3) : tuile exclue
    lda #$80
    sta _zb_map,x
    jmp @sp
:   tax
    lda _zb_map,x
    bmi @od
    lda #1
    sta _zb_map,x               ; tuile du joueur à tramer
    jmp @od
@sp:                            ; palette 3 : sprite de mailles sur la case
    ldx NL_N
    cpx #48
    bcs @od
    lda ofs,y
    clc
    adc tmp2
    and #31
    asl a
    asl a
    asl a
    sta NL,x
    lda ofs,y
    cmp #32
    lda tmp1
    adc #0                      ; (rangée + 1 pour ofs >= 32)
    cmp R0
    bcc @od                     ; (pas sur la bande)
    asl a
    asl a
    asl a
    sbc #0                      ; (C = 0 : y - 1)
    sta NL+1,x
    inx
    inx
    stx NL_N
    jmp @od
@od: dey
    bpl @o
@nj: ldx tmp2
    inx
    inx
    cpx #32
    beq :+
    jmp @j
:   jsr rowadr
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
    ldy #1                      ; tuiles du joueur sous la bande : trame noire sur le fond
@ct: lda _zb_map,y
    cmp #1
    beq :+
    jmp @cn
:   sty tmp1
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    pha
    tya
    asl a
    asl a
    asl a
    asl a
    tax
    pla
    sta tmp2
    stx tmp3
    jsr setadr
    lda $2007
    ldx #0
@cr: lda $2007
    sta ROWS,x
    inx
    cpx #16
    bne @cr
    ldx #7
@cp: lda ROWS,x
    ora ROWS+8,x
    eor #$FF
    and mesh,x
    sta tmp4
    ora ROWS,x
    sta ROWS,x
    lda tmp4
    ora ROWS+8,x
    sta ROWS+8,x
    dex
    bpl @cp
    lda tmp2
    ldx tmp3
    jsr setadr
    ldx #0
@cw: lda ROWS,x
    sta $2007
    inx
    cpx #16
    bne @cw
    ldy tmp1
@cn: iny
    cpy #NM_T
    bcc @ct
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
rowfull:                        ; rangée tmp1 sans case vide : Z = 1
    jsr rowadr
    lda $2007
    ldx #32
    ldy #0
@r: lda $2007
    jsr isbg
    bne :+
    iny
:   dex
    bne @r
    tya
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
ofs:  .byte 0, 1, 32, 33

; (3.98) à chaque trame du plan de la poignée de main (highlight.c) : les
; sprites de mailles (derrière le décor : visibles sur le fond seulement).
; Banque 10 (la 11 est pleine).
.segment "BANK10"
_net_spr_f:
    ldy #0
    ldx _oam_i
@l: cpy NL_N
    bcs @e
    lda NL+1,y
    sta _oam_buf,x
    lda #NM_S
    sta _oam_buf+1,x
    lda #$22
    sta _oam_buf+2,x
    lda NL,y
    sta _oam_buf+3,x
    inx
    inx
    inx
    inx
    beq @e                      ; (table pleine)
    iny
    iny
    bne @l
@e: stx _oam_i
    lda #0
    tax
    rts
