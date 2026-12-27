; Royal Martinot — (3.98) poignée de main au filet (cut_build, highlight.c,
; image TZ_HANDSHAKE) : un filet sombre partout, les cheveux de la couleur
; du personnage.
; - sous la bande, le fond de l'image était uni (tuile 0, sans noir dans sa
;   palette) : les mailles ne se voyaient que sur le joueur. Les cases vides
;   sous la bande (tuiles $00, $F8, $FB) prennent des mailles noires : un
;   bloc de couleurs qui n'en a que passe en palette 0 (décor, noir en
;   couleur 1 : tuile $FD) ; dans un bloc partagé avec le joueur (palettes 1
;   et 2), la tuile $FE (couleur 3 : sa couleur sombre, celle de ses
;   cheveux) si elle est foncée ; sinon, et en palette 3 (sans noir), la
;   case reste vide et reçoit un sprite de mailles noires, derrière le décor
;   (il ne se voit que sur le fond : ni sur les cordes ni sur la peau) ;
; - les tuiles du joueur sous la bande (net_chr) : l'image creusait ses
;   mailles dans la couleur du fond, jusque dans le cadre blanc de la
;   raquette (haut du tamis déchiqueté, rayé par les sprites de mailles) :
;   en palette 3, il est rebouché. En palettes 1 et 2, les mailles sont
;   repeintes en couleur sombre si elle est foncée (noire pour la plupart) ;
;   sinon elles restent bleu nuit (couleur du fond) : la palette, donc les
;   cheveux, ne change pas.
; A : première rangée du sol. Écran coupé ; palettes déjà posées (pal_buf).
; Tampons : ceux du zoom (inutilisés à la fin du match). Banques 11 et 10.
.export _net_mesh_f, _net_spr_f
.importzp _oam_i, _fc_bank, _fc_fn
.import _oam_buf, _pal_buf, _far_call1
.import _zb_nt, _zb_at, _zb_map
.importzp tmp1, tmp2, tmp3, tmp4, ptr1
ROWS = _zb_nt                   ; deux rangées (64 octets) ; une tuile (16) pour net_chr_f
AT   = _zb_at
NM_T = $FD
NM_S = $C5                      ; tuile de sprite des mailles (SWAP_BASE + 15 : après les lettres du titre)
R0   = _zb_nt+78                ; première rangée sous la bande
NL_N = _zb_nt+79                ; cases à sprite : nombre (x 2), puis x, y de l'OAM
NL   = _zb_nt+80                ; (40 au plus)
NL_MAX = 80
.segment "BANK11"
_net_mesh_f:
    lda #28                     ; (le sol de l'image : rangée 28)
    sta tmp4
    lda #10                     ; tuiles des mailles (banque 10)
    sta _fc_bank
    lda #<net_tiles
    sta _fc_fn
    lda #>net_tiles
    sta _fc_fn+1
    jsr _far_call1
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
:   jsr rowadr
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
    bne :+
    jmp @nj                     ; palette 0 : $FD (noir)
:   ldx #$80                    ; ptr1 : tuiles du joueur à traiter ($80 : reboucher, 1 : repeindre)
    cmp m3,y
    beq @p3
    ldx #0
    lda _pal_buf+7
    and #$30
    bne @p3                     ; (couleur sombre claire : cases vides en sprites, mailles bleu nuit)
    inx
    lda #NM_T + 1               ; palettes 1, 2, sombre foncée : $FE
    .byte $2C
@p3: lda #0                     ; sinon : case vide (et sprite)
    sta tmp3
    stx ptr1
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
    beq @sp
@img:
    tax
    lda ptr1
    beq @od
    bpl @i1
    sta _zb_map,x               ; palette 3 : tuile à reboucher, sprite sur la case
    bmi @sp
@i1: lda _zb_map,x
    bmi @od                     ; (déjà vue en palette 3)
    lda #1
    sta _zb_map,x
    bne @od
@sp:                            ; sprite de mailles sur la case
    ldx NL_N
    cpx #NL_MAX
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
    lda #$23
    ldx #$C0
    jsr setadr
    ldx #0
@wa: lda AT,x
    sta $2007
    inx
    cpx #64
    bne @wa
    jmp net_chr                 ; puis les tuiles du joueur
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

; tuiles du joueur sous la bande : $80 (palette 3, raquette et peau) :
; rebouchage des mailles creusées, chaque pixel de maille de couleur 0 pris
; entre deux pixels de même couleur (gauche et droite, ou haut et bas) la
; reprend : cadre et manche entiers ; 1 (palettes 1-2, sombre foncée) :
; mailles en couleur 3 sur le fond
net_chr:
    ldy #1
@ct: lda _zb_map,y
    bne :+
    jmp @cn
:   sta ptr1
    sty tmp1
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    sta tmp2                    ; adresse de la tuile ($0000 + 16 t)
    tya
    asl a
    asl a
    asl a
    asl a
    sta tmp3
    tax
    lda tmp2
    jsr setadr
    lda $2007
    ldx #0
@cr: lda $2007
    sta ROWS,x
    inx
    cpx #16
    bne @cr
    ldx #7
@ch: lda ROWS,x                 ; trous : pixels de maille en couleur 0
    ora ROWS+8,x
    eor #$FF
    and mesh,x
    sta ROWS+16,x
    dex
    bpl @ch
    ldx #15
    bit ptr1
    bpl @rp
@k: txa                         ; rebouchage, plan par plan, ligne par ligne
    and #7
    tay
    lda ROWS,x
    asl a
    sta ptr1+1
    lda ROWS,x
    lsr a
    and ptr1+1
    sta ptr1+1
    tya
    beq @h
    cpy #7
    beq @h
    lda ROWS-1,x
    and ROWS+1,x
    ora ptr1+1
    sta ptr1+1
@h: lda ptr1+1
    and ROWS+16,y
    ora ROWS,x
    sta ROWS,x
    dex
    bpl @k
    bmi @wr
@rp: txa                        ; repeint : couleur 3 sur les trous
    and #7
    tay
    lda ROWS+16,y
    ora ROWS,x
    sta ROWS,x
    dex
    bpl @rp
@wr: lda tmp2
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
    bcs :+
    jmp @ct
:   lda #0
    tax
    rts

; (3.98) à chaque trame du plan de la poignée de main (highlight.c) : les
; sprites de mailles (derrière le décor : visibles sur le fond seulement).
; Banque 10 (la 11 est pleine).
.segment "BANK10"
net_tiles:
    lda #$0F
    ldx #NM_T << 4 & $FF
    jsr setadr10
    ldy #0                      ; $FD : plan 0 seul (couleur 1) ; $FE : les deux (couleur 3)
@t: tya
    and #$18
    cmp #8
    beq :+
    tya
    and #7
    tax
    lda mesh10,x
    .byte $2C                   ; (bit : saute le lda #0)
:   lda #0
    sta $2007
    iny
    cpy #32
    bne @t
    lda #$1C                    ; tuile de sprite : plan 0 seul (couleur 1, noir de la palette du titre)
    ldx #NM_S << 4 & $FF
    jsr setadr10
    ldy #0
@ts: tya
    and #8
    bne :+
    tya
    tax
    lda mesh10,x
    .byte $2C
:   lda #0
    sta $2007
    iny
    cpy #16
    bne @ts
    rts
setadr10:
    bit $2002
    sta $2006
    stx $2006
    rts
mesh10: .byte $80, $41, $22, $14, $08, $14, $22, $41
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
