; Royal Martinot — (3.53) gros plan du podium du Grand Martinot (et du
; Martinworld Tour) : le nom de la compétition en grandes lettres d'or, sur
; deux rangées (4 et 5) du bandeau. Chaque lettre de la police devient deux
; tuiles (moitié haute, moitié basse), chaque rangée de pixels doublée ; une
; même lettre n'est faite qu'une fois. Couleurs (palette 3 du décor, posée
; par podium.c sur ces rangées) : lettre or clair (1) en haut, or (2) en bas,
; ombre brune (3). Tuiles $90 à $A7 : le bloc du 3e joueur agrandi, inutile
; ici. Rendu coupé, PPU écrit directement. Banque 27 (podium.c : far_call / bank_call).

.export _gm_banner, _gm_fx, _win_pose
.import _pod_buf, _pod_t, _c_dbl, _oam_buf, _win_x, _win_p, _vbuf_raw, pushax
.importzp ptr1, tmp1, tmp2, tmp3, tmp4, sreg, _vram_len

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007
T_BAN     = $90
TL        = _pod_buf + 16         ; tuile (haute) de chaque lettre
S_BEAM    = $38                   ; faisceau : tuile de sprites (ruban des médailles, inutile ici)

.segment "RODATA27"

; passes : moitié (rangées 0-3 ou 4-7 de la lettre), plan ; bit 7 : ombre
; seule (plan 0 et non plan 1 de la police), sinon plan 0 (lettre et ombre)
bpass:  .byte $00, $80, $84, $04
gm_t5:  .byte "LE GRAND MARTINOT", 0
gm_t6:  .byte "MARTINWORLD TOUR", 0

; void __fastcall__ gm_banner(u8 type) : CT_GRAND (5) ou Martinworld Tour
_gm_banner:
        ldx #>gm_t5
        cmp #5
        beq :+
        lda #<gm_t6
        ldx #>gm_t6
        bne :++
:       lda #<gm_t5
:       sta ptr1
        stx ptr1+1
        bit PPUSTATUS           ; tuile du faisceau : trame de couleur 1
        lda #>($1000 + S_BEAM * 16)
        sta PPUADDR
        lda #<($1000 + S_BEAM * 16)
        sta PPUADDR
        ldx #0
:       lda #$AA                ; plan 0 : un pixel sur deux
        cpx #8
        bcc :+
        lda #0                  ; plan 1 : rien
:       sta PPUDATA
        inx
        lda #$55
        cpx #8
        bcc :+
        lda #0
:       sta PPUDATA
        inx
        cpx #16
        bne :---
        lda #T_BAN
        sta tmp4                ; prochaine tuile libre
        ldy #0
@ch:    sty tmp3
        lda (ptr1),y
        beq @nt
        cmp #' '
        bne :+
        lda #0                  ; espace : tuile vide
        beq @put
:       ldx #0                  ; déjà faite ?
@sk:    cpx tmp3
        beq @new
        txa
        tay
        lda (ptr1),y
        ldy tmp3
        cmp (ptr1),y
        bne :+
        lda TL,x
        jmp @put
:       inx
        bne @sk
@new:   lda (ptr1),y
        jsr glyph
        lda tmp4
        inc tmp4
        inc tmp4
@put:   ldy tmp3
        sta TL,y
        iny
        bne @ch
        ; rangées 4 et 5, centrées : tuile haute, puis basse (+ 1)
@nt:    sty tmp3                ; longueur
        lda #32
        sec
        sbc tmp3
        lsr a
        clc
        adc #$80                ; $2080 + x
        sta tmp2
        lda #0
        sta tmp1                ; 0 : haut, 1 : bas
@row:   bit PPUSTATUS
        lda #$20
        sta PPUADDR
        lda tmp2
        sta PPUADDR
        ldy #0
:       lda TL,y
        beq :+
        ora tmp1
:       sta PPUDATA
        iny
        cpy tmp3
        bne :--
        lda tmp2
        clc
        adc #32
        sta tmp2
        inc tmp1
        lda tmp1
        cmp #2
        bne @row
        rts

; lettre A (police, table $0000) -> tuiles tmp4 (haut) et tmp4 + 1 (bas)
glyph:  ldx #0                  ; adresse : A * 16
        stx tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        bit PPUSTATUS
        ldx tmp1
        stx PPUADDR
        sta PPUADDR
        lda PPUDATA             ; (lecture à vide)
        ldx #0
:       lda PPUDATA
        sta _pod_buf,x
        inx
        cpx #16
        bne :-
        lda tmp4                ; destination : tmp4 * 16
        ldx #0
        stx tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        ldx tmp1
        stx PPUADDR
        sta PPUADDR
        lda #0
        sta tmp1                ; passe
@ps:    ldx tmp1
        lda bpass,x
        sta tmp2
        ldy #0
@r:     tya
        lsr a
        ora tmp2
        and #7
        tax
        lda _pod_buf,x
        bit tmp2
        bpl :+
        lda _pod_buf+8,x
        eor #$FF
        and _pod_buf,x
:       sta PPUDATA
        iny
        cpy #8
        bne @r
        inc tmp1
        lda tmp1
        cmp #4
        bne @ps
        rts

; ---------------------------------------------------------------------------
; void gm_fx(void), à chaque trame du gros plan : deux faisceaux de
; projecteurs partent des coins de la bâche et balaient le court en sens
; contraires ; sprites derrière le décor (visibles sur le fond de nuit
; seulement : ils passent derrière les joueurs, la marche, la bâche),
; palette de sprites 1 (posée par podium.c). OAM 30-49 (10 par faisceau) ;
; en double, 54-59 (3 : le finaliste en sprites prend 30-53).
_gm_fx:
        ldx #30 * 4
        lda #10
        ldy _c_dbl
        beq :+
        ldx #54 * 4
        lda #3
:       sta tmp3                ; n
        lda _pod_t              ; écart par sprite : 4 à 11 px, va-et-vient
        lsr a
        lsr a
        lsr a
        and #31
        cmp #16
        bcc :+
        eor #31
:       lsr a
        clc
        adc #4
        sta tmp1                ; gauche
        eor #$FF
        sec
        adc #15
        sta tmp2                ; droite : 15 - écart
        lda #16
        sta sreg                ; x gauche
        lda #232
        sta sreg+1              ; x droite
        lda #72
        sta tmp4                ; y (sous la bâche)
@k:     lda tmp4
        clc
        adc #8
        sta tmp4
        lda sreg
        clc
        adc tmp1
        sta sreg
        jsr @spr
        lda sreg+1
        sec
        sbc tmp2
        sta sreg+1
        jsr @spr
        dec tmp3
        bne @k
        rts
@spr:   sta _oam_buf+3,x
        lda tmp4
        sta _oam_buf,x
        lda #S_BEAM
        sta _oam_buf+1,x
        lda #$21                ; derrière le décor, palette 1
        sta _oam_buf+2,x
        inx
        inx
        inx
        inx
        rts

; ---------------------------------------------------------------------------
; void __fastcall__ win_pose(u8 k) : le vainqueur agrandi change de pose
; (0 repos, 1 poing serré en simple, 2 bras levés) : ses 6 rangées de 4
; tuiles (8 en double : les deux vainqueurs) réécrites par le tampon du
; VBlank (vbuf_raw) ; tampon pris : à la trame suivante. Rangée construite
; dans pod_buf (libre après podium_build), variables à la suite.
WP_T = _pod_buf + 8             ; première tuile de la pose
WP_N = _pod_buf + 9             ; tuiles par rangée
WP_R = _pod_buf + 10            ; rangée
WP_K = _pod_buf + 11
T_PLAYER = $60
T_ALT    = $B3
; décalage de la tuile : rangée ((r / 2) * 8 + (r & 1) * 2), colonne
wp_row: .byte 0, 2, 8, 10, 16, 18
wp_col: .byte 0, 1, 4, 5, 24, 25, 28, 29

_win_pose:
        cmp _win_p
        beq @r
        ldx _vram_len
        bne @r
        sta WP_K
        tax
        lda #T_PLAYER
        cpx #0
        beq @t
        lda #T_ALT
        ldy _c_dbl
        bne @t
        cpx #1
        beq @t
        lda #T_ALT + 24
@t:     sta WP_T
        lda #4
        ldy _c_dbl
        beq :+
        lda #8
:       sta WP_N
        lda #0
        sta WP_R
@row:   ldy WP_R
        ldx #0
:       lda wp_col,x
        clc
        adc wp_row,y
        adc WP_T
        sta _pod_buf,x
        inx
        cpx WP_N
        bne :-
        tya                     ; $2180 + 32 r + win_x
        asl a
        asl a
        asl a
        asl a
        asl a
        adc _win_x
        clc
        adc #$80
        pha
        lda #$21
        adc #0
        tax
        pla
        jsr pushax
        lda #<_pod_buf
        ldx #>_pod_buf
        jsr pushax
        lda WP_N
        jsr _vbuf_raw
        inc WP_R
        lda WP_R
        cmp #6
        bne @row
        lda WP_K
        sta _win_p
@r:     rts
