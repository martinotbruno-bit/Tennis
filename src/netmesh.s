; Royal Martinot — (3.98) poignée de main au filet (cut_build, highlight.c,
; image TZ_HANDSHAKE) : un filet sombre partout, les cheveux de la couleur
; du personnage.
; - le joueur est devant le filet (l'image n'a pas de mailles) ;
; - cases vides sous la bande (tuiles $00, $F8, $FB) : mailles noires. Bloc
;   de couleurs sans joueur : palette 0 (noir en couleur 1 : tuile $FD) ;
;   bloc partagé avec le joueur, palettes 1 et 2, couleur sombre foncée : la
;   tuile $FE (couleur 3) ; sinon (palette 3, cheveux clairs) : case vide et
;   sprite de mailles noires ;
; - tuiles du joueur qui laissent voir le fond (net_scan) : sprite de
;   mailles derrière le décor (il ne se voit que sur le fond, jamais sur le
;   joueur).
; A : première rangée du sol. Écran coupé ; palettes déjà posées (pal_buf).
; Tampons : ceux du zoom (inutilisés à la fin du match). Banques 11 et 10.
.export _net_mesh_f, _net_spr_f
.importzp _oam_i, _fc_bank, _fc_fn
.import _oam_buf, _pal_buf, _far_call1, _vram_adr
.import _zb_nt, _zb_at, _zb_map
.importzp tmp1, tmp2, tmp3, tmp4, ptr1
ROWS = _zb_nt                   ; deux rangées (64 octets) ; une tuile (16) pour net_chr_f
AT   = _zb_at
NM_T = $FD
NM_S = $C5                      ; tuile de sprite des mailles (SWAP_BASE + 15 : après les lettres du titre)
R0   = _zb_nt+78                ; première rangée sous la bande
NL_N = _zb_nt+79                ; cases à sprite : nombre (x 2), puis x, y de l'OAM
NL   = _zb_nt+80                ; (64 au plus : cheveux clairs, une cinquantaine)
NL_MAX = 128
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
    lda #9                      ; cheveux clairs : échange des couleurs 2 et 3 (banque 9)
    sta _fc_bank
    lda #<net_hair
    sta _fc_fn
    lda #>net_hair
    sta _fc_fn+1
    jsr _far_call1
    jsr net_scan                ; tuiles qui laissent voir le fond (zb_map = 1)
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
:   ldx #$80                    ; ptr1 : $80 palette 3 (sans couleur sombre : sprites), $40 palettes 1, 2
    cmp m3,y
    beq @p3
    ldx #$40
    lda #NM_T + 1               ; palettes 1, 2 : $FE (couleur 3, la sombre)
    .byte $2C
@p3: lda #0                     ; palette 3 : case vide (et sprite)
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
@img:                           ; tuile du joueur (devant le filet) qui laisse voir le fond :
    tax                         ; palettes 1, 2 : mailles en couleur 3 sur le fond (net_chr) ;
    lda _zb_map,x               ; palette 3 : sprite
    lsr a
    bcc @od
    lda _zb_map,x
    bit ptr1
    bmi @i3
    asl a
    bcs @sp                     ; (déjà vue en palette 3 : sprite)
    lda #$41
    sta _zb_map,x
    bne @od
@i3: ora #$80
    sta _zb_map,x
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

; tuiles du joueur vues seulement en palettes 1, 2 ($41) : mailles en
; couleur 3 (la sombre) sur leurs pixels du fond
net_chr:
    ldy #1
@ct: lda _zb_map,y
    cmp #$41
    bne @cn
    jsr rdtile
    ldx #15
@rp: txa
    and #7
    tay
    lda ROWS+16,y
    ora ROWS,x
    sta ROWS,x
    dex
    bpl @rp
    ldy tmp1
    jsr tadr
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
    lda #0
    tax
    rts
tadr:                           ; adresse de la tuile Y ($0000 + 16 Y)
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
    jmp setadr
; zb_map[t] = 1 : la tuile t a des pixels du fond (couleur 0) sur les
; mailles (le sprite des mailles, derrière le décor, s'y verra)
net_scan:
    ldy #1
@t: jsr rdtile
    cmp #1
    lda #0
    rol a
    sta _zb_map,y
    iny
    cpy #NM_T
    bcc @t
    rts
rdtile:                         ; tuile Y dans ROWS, ses trous (pixels de maille en couleur 0) dans
    sty tmp1                    ; ROWS+16 ; A : leur réunion
    jsr tadr
    lda $2007
    ldx #0
@r: lda $2007
    sta ROWS,x
    inx
    cpx #16
    bne @r
    ldx #7
    lda #0
    sta tmp2
@c: lda ROWS,x
    ora ROWS+8,x
    eor #$FF
    and mesh,x
    sta ROWS+16,x
    ora tmp2
    sta tmp2
    dex
    bpl @c
    ldy tmp1
    rts

; (3.98) à chaque trame du plan de la poignée de main (highlight.c) : les
; sprites de mailles (derrière le décor : visibles sur le fond seulement).
; Banque 10 (la 11 est pleine).
.segment "BANK10"
net_tiles:                      ; $FD : plan 0 seul (couleur 1) ; $FE : les deux (couleur 3)
    ldx #$0F
    lda #NM_T << 4 & $FF
    jsr _vram_adr
    ldy #0
@t: tya
    and #$18
    cmp #8
    beq @z
    tya
    and #7
    tax
    lda mesh10,x
    .byte $2C                   ; (bit : saute le lda #0)
@z: lda #0
    sta $2007
    iny
    cpy #32
    bne @t
    ldx #$1C                    ; tuile de sprite : plan 0 seul (couleur 1, noir de la palette du titre)
    lda #NM_S << 4 & $FF
    jsr _vram_adr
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
mesh10: .byte $80, $41, $22, $14, $08, $14, $22, $41
.segment "BANK8"                ; (3.98 : banque 8, place en banque 10 pour la 3e pancarte)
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
    rts


; (3.98) cheveux clairs (blonds, gris : la couleur sombre D est claire) : la
; palette 1 (peau S, S', D) n'a pas de couleur foncée pour les mailles. Sur
; cet écran, elle devient (S, D, sombre foncée) : dans ses tuiles (jamais
; partagées avec une autre palette), les couleurs 2 et 3 sont échangées
; (attributs dans AT, zb_map à 0 : net_mesh_f). Les
; cheveux gardent leur couleur ; l'ombre de la peau prend la sombre foncée,
; celle des mailles. Palette 2 (habits) : sombre foncée aussi.
.segment "BANK9"
net_hair:
    lda _pal_buf+7
    tax
    and #$30
    bne :+
    rts                         ; (couleur sombre déjà foncée)
:   stx _pal_buf+6
    txa
    and #$0F
    cmp #$0D
    bcc :+
    lda #$0F
:   sta _pal_buf+7
    sta _pal_buf+11
    ldy #0                      ; rangées 0 à 27 : tuiles en palette 1
@r: sty tmp1
    tya
    lsr a
    lsr a
    lsr a
    ora #$20
    sta $2006
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    sta $2006
    lda $2007
    ldx #0
@rd: lda $2007
    sta ROWS,x
    inx
    cpx #32
    bne @rd
    dex
@c: lda tmp1                    ; octet d'attributs : (rangée / 4) x 8 + colonne / 4
    and #$1C
    asl a
    sta tmp2
    txa
    lsr a
    lsr a
    ora tmp2
    tay
    lda AT,y
    sta tmp2
    lda tmp1                    ; décalage : (rangée & 2) x 2 + (colonne & 2)
    and #2
    asl a
    sta tmp3
    txa
    and #2
    ora tmp3
    tay
    lda tmp2
:   dey
    bmi :+
    lsr a
    bpl :-                      ; (toujours)
:   and #3
    cmp #1
    bne @n
    ldy ROWS,x
    sta _zb_map,y
@n: dex
    bpl @c
    ldy tmp1
    iny
    cpy #28
    bcc @r
    ldy #1                      ; échange : plan 0 ^= plan 1
@t: lda _zb_map,y
    beq @tn
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    sta tmp2
    tya
    asl a
    asl a
    asl a
    asl a
    sta tmp3
    lda tmp2
    sta $2006
    lda tmp3
    sta $2006
    lda $2007
    ldx #0
@tr: lda $2007
    sta ROWS,x
    inx
    cpx #16
    bne @tr
    lda tmp2
    sta $2006
    lda tmp3
    sta $2006
    ldx #0
@tw: lda ROWS,x
    cpx #8
    bcs :+
    eor ROWS+8,x
:   sta $2007
    inx
    cpx #16
    bne @tw
@tn: iny
    cpy #NM_T
    bcc @t
    rts
