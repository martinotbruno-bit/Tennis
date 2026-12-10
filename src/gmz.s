; Royal Martinot — (3.53) gros plan du podium du Grand Martinot (et du
; Martinworld Tour) : le nom de la compétition en grandes lettres d'or, sur
; deux rangées (4 et 5) du bandeau. Chaque lettre de la police devient deux
; tuiles (moitié haute, moitié basse), chaque rangée de pixels doublée ; une
; même lettre n'est faite qu'une fois. Couleurs (palette 3 du décor, posée
; par podium.c sur ces rangées) : lettre or clair (1) en haut, or (2) en bas,
; ombre brune (3). Tuiles $90 à $A7 : le bloc du 3e joueur agrandi, inutile
; ici. Rendu coupé, PPU écrit directement. Banque 27 (podium.c : far_call / bank_call).

.export _gm_banner, _gm_fx, _win_pose, _gm_cones, _gm_kid
.import _zb_nt, _oam_buf
.importzp _oam_i
.import _pal_buf, _pod_buf, _pod_t, _c_dbl, _win_x, _win_p, _vbuf_raw, pushax
.importzp ptr1, tmp1, tmp2, tmp3, tmp4, sreg, _vram_len, _pal_dirty

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007
T_BAN     = $90
TL        = _pod_buf + 16         ; tuile (haute) de chaque lettre

.segment "RODATA27"

; passes : moitié (rangées 0-3 ou 4-7 de la lettre), plan ; bit 7 : ombre
; seule (plan 0 et non plan 1 de la police), sinon plan 0 (lettre et ombre)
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

; lettre A -> tuiles tmp4 (haut) et tmp4 + 1 (bas) : (3.54) police dorée
; dessinée (gmfont.inc, tools/gen_gmfont.py), 32 octets par lettre
glyph:  ldx #GF_N - 1
:       cmp gf_ch,x
        beq :+
        dex
        bpl :-
        inx                     ; (inconnue : la première)
:       lda #0
        sta tmp1
        txa                     ; source : gf_dat + 32 x
        asl a
        asl a
        asl a
        asl a
        rol tmp1
        asl a
        rol tmp1
        adc #<gf_dat
        sta sreg
        lda tmp1
        adc #>gf_dat
        sta sreg+1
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
        bit PPUSTATUS
        ldx tmp1
        stx PPUADDR
        sta PPUADDR
        ldy #0
:       lda (sreg),y
        sta PPUDATA
        iny
        cpy #32
        bne :-
        rts
        .include "gmfont.inc"

; ---------------------------------------------------------------------------
; (3.54) void gm_cones(void), rendu coupé, après podium_build : les cônes de
; lumière des projecteurs (gmcone.inc) posés sur les cases vides du court
; (tuile 0, palette 0) ; tuiles GC_T0.. (plan 0 : couleur 1, plan 1 vide)
_gm_cones:
        bit PPUSTATUS
        lda #>(GC_T0 * 16)
        sta PPUADDR
        lda #<(GC_T0 * 16)
        sta PPUADDR
        ldx #0
@t:     ldy #8
:       lda gc_chr,x
        sta PPUDATA
        inx
        dey
        bne :-
        lda #0
        ldy #8
:       sta PPUDATA
        dey
        bne :-
        cpx #GC_N * 8
        bne @t
        lda #<gc_map
        sta sreg
        lda #>gc_map
        sta sreg+1
        lda #GC_R0
        sta tmp3                ; rangée r
@row:   lda tmp3                ; adresse : $2000 + 32 r
        lsr a
        lsr a
        lsr a
        ora #$20
        sta tmp2
        lda tmp3
        asl a
        asl a
        asl a
        asl a
        asl a
        sta tmp1
        jsr @rd                 ; pod_buf 0-31 : la rangée
        lda tmp3                ; attributs : $23C0 + 8 (r / 4)
        and #$FC
        asl a
        ora #$C0
        tay
        bit PPUSTATUS
        lda #$23
        sta PPUADDR
        sty PPUADDR
        lda PPUDATA
        ldx #0
:       lda PPUDATA
        sta _pod_buf+32,x
        inx
        cpx #8
        bne :-
        ldy #0
@c:     lda (sreg),y
        beq @n
        sta tmp4
        lda _pod_buf,y
        bne @n                  ; case occupée
        tya                     ; palette du bloc : quart (r & 2) * 2 + (c & 2)
        lsr a
        lsr a
        tax
        lda _pod_buf+32,x
        sta ptr1
        lda tmp3
        and #2
        asl a
        sta ptr1+1
        tya
        and #2
        ora ptr1+1
        tax
        lda ptr1
:       dex
        bmi :+
        lsr a
        jmp :-
:       and #3
        bne @n
        lda tmp4
        sta _pod_buf,y
@n:     iny
        cpy #32
        bne @c
        bit PPUSTATUS
        lda tmp2
        sta PPUADDR
        lda tmp1
        sta PPUADDR
        ldx #0
:       lda _pod_buf,x
        sta PPUDATA
        inx
        cpx #32
        bne :-
        lda sreg                ; rangée suivante de la carte
        clc
        adc #32
        sta sreg
        bcc :+
        inc sreg+1
:       inc tmp3
        lda tmp3
        cmp #GC_R1 + 1
        beq :+
        jmp @row
:       rts
@rd:    bit PPUSTATUS
        lda tmp2
        sta PPUADDR
        lda tmp1
        sta PPUADDR
        lda PPUDATA             ; (lecture à vide)
        ldx #0
:       lda PPUDATA
        sta _pod_buf,x
        inx
        cpx #32
        bne :-
        rts
        .include "gmcone.inc"

; ---------------------------------------------------------------------------
; (3.54) void __fastcall__ gm_kid(u8 pose) : un ramasseur de l'entrée
; (gmshow.c) recopié dans l'OAM depuis ses sprites mis de côté (GS : k = x,
; n = y, kn[pose] = nombre, kd[pose] = dy, tuile, attribut, dx)
G_K  = _zb_nt + 11
G_N  = _zb_nt + 12
G_KN = _zb_nt + 23
G_KD = _zb_nt + 25
_gm_kid:
        tax
        lda G_KN,x
        beq @r
        sta tmp1
        asl a
        asl a
        clc
        adc _oam_i
        bcs @r                  ; (plus de place dans l'OAM)
        txa                     ; source : pose * 32
        asl a
        asl a
        asl a
        asl a
        asl a
        tay
        ldx _oam_i
@s:     lda G_KD,y
        clc
        adc G_N
        sta _oam_buf,x
        lda G_KD+1,y
        sta _oam_buf+1,x
        lda G_KD+2,y
        sta _oam_buf+2,x
        lda G_KD+3,y
        clc
        adc G_K
        sta _oam_buf+3,x
        inx
        inx
        inx
        inx
        iny
        iny
        iny
        iny
        dec tmp1
        bne @s
        stx _oam_i
@r:     rts

; ---------------------------------------------------------------------------
; void gm_fx(void), à chaque trame du gros plan : la lumière des projecteurs
; respire (couleur 1 de la palette 0 : bleu, bleu clair, cycle de 64 trames)
_gm_fx:
        lda _pod_t
        and #$30
        tax
        lda #$11
        cpx #$30
        bne :+
        lda #$21
:       cmp _pal_buf+1
        beq :+
        sta _pal_buf+1
        lda #1
        sta _pal_dirty
:       rts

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
