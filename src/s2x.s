; Royal Martinot — (3.59) agrandissement adouci (Scale2x), banque 8.
; void s2x_go(void) : l'image de H8 rangées x 16 pixels, faite des tuiles
; sources TL[] de la table $1000 (2 par rangée de tuiles), devient une image
; 2 fois plus grande, écrite tuile par tuile dans l'ordre de pod_dbl (tuile
; source k -> DS + 4k .. + 3 : haut-gauche, haut-droite, bas-gauche,
; bas-droite) dans la table BH * 256. Chaque pixel P donne 4 pixels ; un
; coin prend la couleur de ses deux voisins (haut A, droite B, gauche C,
; bas D) quand ils sont égaux et que l'image ne continue pas en ligne droite
; (A <> D et C <> B) : diagonales et contours arrondis au lieu d'escaliers.
; Toute l'image d'un coup : pas de couture entre les tuiles ; hors de
; l'image : transparent. Écran coupé. Paramètres et travail : fin de zb_nt.
; Source : tuiles TL[] de la table $1000, ou (BH bit 7) tuiles copiées en
; RAM à SRC (vainqueur bras levés vers la coupe, données de la banque 12).
.export _s2x_go, _news_fix, _arms_fix
.import _zb_nt
.importzp tmp1, tmp2, tmp3, tmp4, ptr1, ptr2, ptr3, ptr4, sreg

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007

RB = _zb_nt + 160               ; 3 rangées de 18 pixels (bords transparents)
OB = _zb_nt + 214               ; sortie d'une rangée source : 4 x (plan 0, plan 1) x 2 rangées
TL = _zb_nt + 230               ; tuiles sources (6 au plus)
H8 = _zb_nt + 236               ; hauteur en pixels
BH = _zb_nt + 237               ; table de destination : $00 ou $10 (+ $80 : source en RAM, SRC)
SRC = _zb_nt + 40               ; (source en RAM : 6 tuiles de 16 octets au plus)
DS = _zb_nt + 238               ; première tuile de destination
YY = _zb_nt + 239               ; rangée source en cours

.segment "BANK8"

; rangée A de l'image -> RB + X (18 pixels, couleur 0 à 3)
unp:    sta ptr4
        cmp H8
        bcc @in
        lda #0
        ldy #18
@z:     sta RB,x
        inx
        dey
        bne @z
        rts
@in:    lda #0
        sta RB,x
        sta RB+17,x
        sta ptr4+1              ; colonne de tuile c
@c:     lda ptr4
        lsr a
        lsr a
        and #$FE                ; (rangée / 8) * 2
        ora ptr4+1
        tay
        bit BH
        bpl @ppu
        ; (source en RAM, BH bit 7 : tuile k en SRC + 16 k)
        tya
        asl a
        asl a
        asl a
        asl a
        sta tmp2
        lda ptr4
        and #7
        ora tmp2
        tay
        lda SRC,y
        sta tmp3
        lda SRC+8,y
        sta tmp4
        jmp @bits
@ppu:   lda TL,y
        pha
        lsr a
        lsr a
        lsr a
        lsr a
        ora #$10
        sta tmp1                ; adresse, octet haut
        pla
        asl a
        asl a
        asl a
        asl a
        sta tmp2
        lda ptr4
        and #7
        ora tmp2
        sta tmp2                ; octet bas (plan 0)
        bit PPUSTATUS
        lda tmp1
        sta PPUADDR
        lda tmp2
        sta PPUADDR
        lda PPUDATA             ; (lecture à vide)
        lda PPUDATA
        sta tmp3
        lda tmp1
        sta PPUADDR
        lda tmp2
        ora #8
        sta PPUADDR
        lda PPUDATA
        lda PPUDATA
        sta tmp4
@bits:  ldy #8
@p:     lda #0
        asl tmp4
        rol a
        asl tmp3
        rol a
        sta RB+1,x
        inx
        dey
        bne @p
        inc ptr4+1
        lda ptr4+1
        cmp #2
        beq :+
        jmp @c
:       rts

_s2x_go:
        lda #0
        sta ptr1                ; rangée du dessus
        lda #18
        sta ptr1+1              ; rangée en cours
        lda #36
        sta ptr2                ; rangée du dessous
        lda #$FF
        ldx ptr1
        jsr unp
        lda #0
        ldx ptr1+1
        jsr unp
        lda #0
        sta YY
@row:   ldx YY
        inx
        txa
        ldx ptr2
        jsr unp
        lda #0
        sta ptr2+1              ; colonne x
@px:    lda ptr2+1
        clc
        adc ptr1+1
        tax
        lda RB+1,x
        sta tmp1                ; P
        lda RB,x
        sta tmp4                ; C (gauche)
        lda RB+2,x
        sta tmp3                ; B (droite)
        lda ptr2+1
        clc
        adc ptr1
        tax
        lda RB+1,x
        sta tmp2                ; A (haut)
        lda ptr2+1
        clc
        adc ptr2
        tax
        lda RB+1,x
        sta sreg                ; D (bas)
        lda tmp1
        sta sreg+1              ; coins : e0 e1 e2 e3
        sta ptr3
        sta ptr3+1
        sta ptr4
        lda tmp2
        cmp sreg
        beq @put
        lda tmp4
        cmp tmp3
        beq @put
        lda tmp4
        cmp tmp2
        bne :+
        sta sreg+1              ; e0 = C (= A)
:       lda tmp2
        cmp tmp3
        bne :+
        sta ptr3                ; e1 = B (= A)
:       lda tmp4
        cmp sreg
        bne :+
        sta ptr3+1              ; e2 = C (= D)
:       lda sreg
        cmp tmp3
        bne @put
        sta ptr4                ; e3 = B (= D)
@put:   lda ptr2+1
        and #$0C
        tax                     ; colonne de tuile de sortie * 4
        lda sreg+1
        lsr a
        rol OB,x
        lda ptr3
        lsr a
        rol OB,x
        lda sreg+1
        lsr a
        lsr a
        rol OB+1,x
        lda ptr3
        lsr a
        lsr a
        rol OB+1,x
        lda ptr3+1
        lsr a
        rol OB+2,x
        lda ptr4
        lsr a
        rol OB+2,x
        lda ptr3+1
        lsr a
        lsr a
        rol OB+3,x
        lda ptr4
        lsr a
        lsr a
        rol OB+3,x
        inc ptr2+1
        lda ptr2+1
        cmp #16
        beq :+
        jmp @px
:       ; les 4 tuiles de sortie : 2 rangées, 2 plans
        ldx #0
@wr:    lda YY
        lsr a
        lsr a
        and #$FE                ; (y / 8) * 2
        sta tmp1
        txa
        lsr a
        lsr a
        lsr a                   ; colonne source (tc / 2)
        clc
        adc tmp1
        asl a
        asl a
        sta tmp1
        txa
        lsr a
        lsr a
        and #1                  ; tc & 1
        ora tmp1
        sta tmp1
        lda YY
        lsr a
        and #2                  ; ((y / 4) & 1) * 2
        ora tmp1
        clc
        adc DS
        sta tmp2                ; tuile
        lsr a
        lsr a
        lsr a
        lsr a
        sta tmp3
        lda BH
        and #$7F
        clc
        adc tmp3
        sta tmp3                ; adresse, octet haut
        lda tmp2
        asl a
        asl a
        asl a
        asl a
        sta tmp4
        lda YY
        asl a
        and #7
        ora tmp4
        sta tmp4                ; octet bas : rangée 2y de la tuile
        ldy #0
@w4:    bit PPUSTATUS
        lda tmp3
        sta PPUADDR
        lda tmp4
        ora w_off,y
        sta PPUADDR
        stx sreg
        tya
        clc
        adc sreg
        tax
        lda OB,x
        sta PPUDATA
        ldx sreg
        iny
        cpy #4
        bne @w4
        inx
        inx
        inx
        inx
        cpx #16
        bne @wr
        ; rangées : dessus <- en cours <- dessous
        lda ptr1
        ldx ptr1+1
        stx ptr1
        ldx ptr2
        stx ptr1+1
        sta ptr2
        inc YY
        lda YY
        cmp H8
        beq :+
        jmp @row
:       rts
; OB + 0 : plan 0 rangée 2y, + 1 : plan 1 (adresse + 8), + 2 : plan 0
; rangée 2y + 1 (+ 1), + 3 : plan 1 rangée 2y + 1 (+ 9)
w_off:  .byte 0, 8, 1, 9

.segment "BANK26"                ; (retouches : banque 26, appelées par far_call)

; ---------------------------------------------------------------------------
; (3.59) void __fastcall__ news_fix(u8 t) : le champion de la photo du
; journal (32 x 48 à partir de la tuile t de la table $1000, ordre de
; pod_dbl) sans raquette : elle dépassait du haut de la pose bras levés.
; Pixels de couleur 3 effacés en t + 4 (x 22-23, rangées 0-1 ; x 23, rangées
; 6-7) ; le bras droit, raccourci sans elle, devient le bras gauche levé en
; miroir (t -> t + 5, t + 2 -> t + 7). Écran coupé.
_news_fix:
        sta YY
        clc
        adc #4
        jsr nf_rd
        ldx #0
        lda #$03
        jsr nf_clr
        inx
        jsr nf_clr
        ldx #6
        lda #$01
        jsr nf_clr
        inx
        jsr nf_clr
        lda YY
        clc
        adc #4
        jsr nf_wr
        lda YY
        jsr nf_rd
        jsr nf_flip
        lda YY
        clc
        adc #5
        jsr nf_wr
        lda YY
        clc
        adc #2
        jsr nf_rd
        jsr nf_flip
        lda YY
        clc
        adc #7
        ; (suite : nf_wr)
; tuile A <- RB (16 octets)
nf_wr:  jsr nf_adr
        ldx #0
:       lda RB,x
        sta PPUDATA
        inx
        cpx #16
        bne :-
        rts
; tuile A -> RB
nf_rd:  jsr nf_adr
        lda PPUDATA             ; (lecture à vide)
        ldx #0
:       lda PPUDATA
        sta RB,x
        inx
        cpx #16
        bne :-
        rts
nf_adr: pha
        lsr a
        lsr a
        lsr a
        lsr a
        ora #$10
        bit PPUSTATUS
        sta PPUADDR
        pla
        asl a
        asl a
        asl a
        asl a
        sta PPUADDR
        rts
; rangée X : pixels de couleur 3 sous le masque A effacés (A gardé)
nf_clr: sta tmp4
        and RB,x
        and RB+8,x
        eor #$FF
        sta tmp3
        and RB,x
        sta RB,x
        lda tmp3
        and RB+8,x
        sta RB+8,x
        lda tmp4
        rts
; RB retourné gauche-droite
nf_flip:
        ldx #0
@f:     lda RB,x
        ldy #8
:       lsr a
        rol tmp4
        dey
        bne :-
        lda tmp4
        sta RB,x
        inx
        cpx #16
        bne @f
        rts

; ---------------------------------------------------------------------------
; (3.59) void __fastcall__ arms_fix(u8 t) : les bras levés du vainqueur
; agrandi (32 x 48 à partir de la tuile t, table BH & $7F : $00 podium,
; $10 journal ; ordre de pod_dbl) redessinés à la main : poing arrondi aux
; doigts marqués, avant-bras, manche du maillot à l'épaule ; bras gauche
; x 0-9, rangées 0-19 (af_art), bras droit en miroir (x 22-31). Colonnes
; 0-7 et 24-31 écrites, colonnes 8-9 et 22-23 fusionnées avec la tête et
; le buste (lecture puis écriture). Écran coupé.
_arms_fix:
        sta DS
        lda #0
        sta YY                  ; rangée y
@y:     lda YY
        asl a
        asl a
        tay                     ; af_art + 4 y
        ; tuile col. 0 : octets tels quels
        lda #0
        jsr af_adr
        lda af_art,y
        sta PPUDATA
        jsr af_pl1
        lda af_art+1,y
        sta PPUDATA
        ; col. 3 : miroir
        lda #3
        jsr af_adr
        lda af_art,y
        jsr af_rev
        sta PPUDATA
        jsr af_pl1
        lda af_art+1,y
        jsr af_rev
        sta PPUDATA
        ; col. 1 (bits 7-6) et col. 2 (bits 1-0, miroir) : fusion
        lda #1
        sta ptr3
        lda #$3F
        sta ptr3+1
@m:     lda ptr3
        jsr af_adr
        lda PPUDATA
        lda PPUDATA
        sta tmp1                ; plan 0
        jsr af_pl1
        lda PPUDATA
        lda PPUDATA
        sta tmp2                ; plan 1
        lda af_art+2,y
        ldx ptr3
        cpx #2
        bne :+
        jsr af_rev
:       sta sreg
        lda tmp1
        and ptr3+1
        ora sreg
        sta tmp1
        lda af_art+3,y
        cpx #2
        bne :+
        jsr af_rev
:       sta sreg
        lda tmp2
        and ptr3+1
        ora sreg
        sta tmp2
        lda ptr3
        jsr af_adr
        lda tmp1
        sta PPUDATA
        jsr af_pl1
        lda tmp2
        sta PPUDATA
        lda #$FC
        sta ptr3+1
        inc ptr3
        lda ptr3
        cmp #3
        bne @m
        inc YY
        lda YY
        cmp #20
        beq :+
        jmp @y
:       rts
; adresse PPU de la rangée YY, colonne de tuile A (0-3) : tmp3 (haut), tmp4 (bas)
af_adr: sta tmp4
        lda YY
        lsr a
        lsr a
        lsr a
        lsr a
        asl a                   ; (y / 16) * 2
        sta tmp3
        lda tmp4
        lsr a                   ; colonne source
        clc
        adc tmp3
        asl a
        asl a
        sta tmp3
        lda tmp4
        and #1
        ora tmp3
        sta tmp3
        lda YY
        lsr a
        lsr a
        and #2                  ; ((y / 8) & 1) * 2
        ora tmp3
        clc
        adc DS
        pha
        lsr a
        lsr a
        lsr a
        lsr a
        sta tmp3
        lda BH
        and #$7F
        clc
        adc tmp3
        sta tmp3
        pla
        asl a
        asl a
        asl a
        asl a
        sta tmp4
        lda YY
        and #7
        ora tmp4
        sta tmp4
        ; (suite : adresse dans le PPU)
af_set: bit PPUSTATUS
        lda tmp3
        sta PPUADDR
        lda tmp4
        sta PPUADDR
        rts
; plan 1 : même rangée, 8 octets plus loin
af_pl1: lda tmp4
        ora #8
        sta tmp4
        jsr af_set
        lda tmp4
        and #$F7
        sta tmp4
        rts
; A retourné gauche-droite (X, Y gardés)
af_rev: sta sreg+1
        txa
        pha
        lda #0
        ldx #8
:       lsr sreg+1
        rol a
        dex
        bne :-
        sta sreg+1
        pla
        tax
        lda sreg+1
        rts
; bras gauche : par rangée, colonnes 0-7 (plan 0, plan 1), colonnes 8-9
; (bits 7-6, plan 0, plan 1)
af_art:
        .byte $00, $00, $00, $00
        .byte $38, $00, $00, $00
        .byte $7C, $00, $00, $00
        .byte $7C, $04, $00, $00
        .byte $7C, $04, $00, $00
        .byte $3C, $00, $00, $00
        .byte $3C, $00, $00, $00
        .byte $3C, $00, $00, $00
        .byte $3C, $00, $00, $00
        .byte $1E, $00, $00, $00
        .byte $1E, $00, $00, $00
        .byte $0F, $00, $00, $00
        .byte $0F, $00, $00, $00
        .byte $0F, $00, $00, $00
        .byte $0F, $00, $00, $00
        .byte $00, $07, $00, $C0
        .byte $00, $07, $00, $C0
        .byte $00, $03, $00, $C0
        .byte $00, $03, $00, $C0
        .byte $00, $01, $00, $C0
