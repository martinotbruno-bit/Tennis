; Londres 1903 — spr_x en assembleur (le dessin des méta-sprites prenait
; un tiers du temps de la rue en C : la chasse aux rats ralentissait)
; void __fastcall__ spr_x(const u8 *m, s16 x, u8 y, u8 flip)
; méta-sprite : n, puis n fois (dx, dy, tuile, attributs) ; flip&1 miroir,
; flip&2 derrière le décor ; hors de l'écran (x < 0 ou > 248) : ignoré
.importzp sp
.import incsp5, _oam, _oi, _rot
.export _spr_x

.segment "ZEROPAGE"
sx_m:    .res 2
.segment "BSS"
sx_flip: .res 1
sx_y:    .res 1
sx_xl:   .res 1
sx_xh:   .res 1
sx_n:    .res 1
sx_dx:   .res 1
sx_dy:   .res 1
sx_t:    .res 1
sx_a:    .res 1
sx_i:    .res 1
sx_pl:   .res 1

.segment "CODE2"
_spr_x:
    sta sx_flip
    ldy #0
    lda (sp),y
    sta sx_y
    iny
    lda (sp),y
    sta sx_xl
    iny
    lda (sp),y
    sta sx_xh
    iny
    lda (sp),y
    sta sx_m
    iny
    lda (sp),y
    sta sx_m+1
    jsr incsp5
    ldy #0
    lda (sx_m),y
    bne :+
    rts
:   sta sx_n
    iny
@loop:
    lda (sx_m),y
    sta sx_dx
    iny
    lda (sx_m),y
    sta sx_dy
    iny
    lda (sx_m),y
    sta sx_t
    iny
    lda (sx_m),y
    sta sx_a
    iny
    sty sx_i
    lda sx_flip
    lsr a
    bcc @plain
    ; miroir : px = x - dx - 8
    ldx #0
    lda sx_dx
    bpl :+
    dex
:   clc
    adc #8
    bcc :+
    inx
:   sta sx_pl               ; (dx + 8, 16 bits : X = poids fort)
    sec
    lda sx_xl
    sbc sx_pl
    sta sx_pl
    stx sx_dx               ; (réutilisé : poids fort de dx + 8)
    lda sx_xh
    sbc sx_dx
    tax
    lda sx_a
    eor #$40
    sta sx_a
    jmp @chk
@plain:                     ; px = x + dx
    ldx #0
    lda sx_dx
    bpl :+
    dex
:   clc
    adc sx_xl
    sta sx_pl
    txa
    adc sx_xh
    tax
@chk:                       ; X : poids fort de px
    lda sx_flip
    and #2
    beq :+
    lda sx_a
    ora #$20
    sta sx_a
:   txa
    bne @next               ; (px < 0 ou > 255)
    lda sx_pl
    cmp #249
    bcs @next
    lda _oi
    cmp #64
    beq @done
    clc
    adc _rot
    and #63
    asl a
    asl a
    tax
    lda sx_y
    clc
    adc sx_dy
    sec
    sbc #1
    sta _oam,x
    lda sx_t
    sta _oam+1,x
    lda sx_a
    sta _oam+2,x
    lda sx_pl
    sta _oam+3,x
    inc _oi
@next:
    ldy sx_i
    dec sx_n
    beq @done
    jmp @loop
@done:
    rts

; u8 __fastcall__ row_load(u8 y) : le plus chargé des 8 lignes y .. y + 7
; (sprites déjà posés qui les couvrent) ; un seul passage sur la table
.export _row_load
.segment "BSS"
rl_d:  .res 1
rl_x:  .res 1
rl_c:  .res 8
.segment "CODE2"
_row_load:
    sec
    sbc #1
    sta rl_d                ; (y - 1)
    lda #0
    ldx #7
:   sta rl_c,x
    dex
    bpl :-
    ldx _oi
    beq @max
    ldy #0
@boucle:
    stx rl_x
    lda rl_d
    sec
    sbc _oam,y              ; d = y - 1 - oam_y : couvre la ligne y + k si d + k est dans [0, 8)
    cmp #8
    bcs @neg
    eor #7                  ; (0 <= d < 8 : lignes 0 .. 7 - d)
    tax
:   inc rl_c,x
    dex
    bpl :-
    jmp @suiv
@neg:
    cmp #249
    bcc @suiv               ; (trop loin)
    eor #$FF                ; (d = -k0, -7 <= d <= -1 : lignes k0 .. 7 ; A = k0 - 1)
    tax
    inx
:   inc rl_c,x
    inx
    cpx #8
    bne :-
@suiv:
    ldx rl_x
    iny
    iny
    iny
    iny
    dex
    bne @boucle
@max:
    lda #0
    ldx #7
@m:
    cmp rl_c,x
    bcs :+
    lda rl_c,x
:   dex
    bpl @m
    ldx #0
    rts
