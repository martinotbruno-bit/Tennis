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
.export _s2x_go, _news_fix, _outline_f, _sleeve_f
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
OLN = _zb_nt + 234              ; (contour, après s2x_go : TL[4] libre) rangées
OLC = _zb_nt + 235              ; couleur du contour
OLW = _zb_nt + 233              ; colonnes de tuiles (4, ou 2 : bit 2 de l'octet haut)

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
; (3.59) outils du contour : adresse d'une rangée d'une tuile agrandie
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
; ---------------------------------------------------------------------------
; (3.60) u16 __fastcall__ outline_f(u16 t | couleur << 8) : contour du
; personnage agrandi (32 x 2 H8 à partir de la tuile t, juste après s2x_go ;
; table BH & $7F ; couleur 0 : 3, la sombre ; la coupe : 2, brune ; bit 2 :
; 2 colonnes de tuiles seulement (jambe des applaudissements) ; ordre de
; pod_dbl), comme l'affiche du match et le champion HD : chaque pixel vide
; voisin (haut, bas, gauche, droite) d'un pixel de peau ou de tenue
; (couleurs 1 et 2) prend la couleur 3 (sombre : cheveux, short). Les
; parties déjà sombres (cheveux, short, raquette) n'en reçoivent pas : la
; raquette effacée ensuite (pod_noracket) ne laisse pas de trace. Rangée par
; rangée, voisins d'origine gardés : RB + 0 (M0, rangée du dessus : masque
; des couleurs 1-2), + 4 (M1), + 8 (M2), + 12 (plans de la rangée), + 20
; (plans de la suivante). Écran coupé.
_outline_f:
        sta DS
        txa
        and #4
        beq :+
        lda #2                  ; (bit 2 : 2 colonnes de tuiles, 16 px)
        bne :++
:       lda #4
:       sta OLW
        txa
        and #3
        bne :+
        lda #3                  ; (couleur 0 : sombre)
:       sta OLC
        lda H8
        asl a
        sta OLN                 ; rangées agrandies : 2 x H8 (s2x_go)
        lda #0
        sta YY
        sta RB
        sta RB+1
        sta RB+2
        sta RB+3
        ldx #12
        jsr ol_rd
        ldx #3
:       lda RB+12,x
        eor RB+16,x
        sta RB+4,x
        dex
        bpl :-
@y:     inc YY
        lda YY
        cmp OLN
        bcs @none
        ldx #20
        jsr ol_rd
        ldx #3
:       lda RB+20,x
        eor RB+24,x
        sta RB+8,x
        dex
        bpl :-
        bmi @go
@none:  lda #0
        sta RB+8
        sta RB+9
        sta RB+10
        sta RB+11
@go:    dec YY
        lda #0
        sta ptr4                ; bit 0 de l'octet de gauche, en bit 7
        ldx #0
@b:     lda RB+4,x
        lsr a
        ora ptr4
        sta sreg                ; voisins de gauche
        lda #0
        ror a
        sta ptr4
        lda RB+4,x
        asl a
        sta sreg+1              ; voisins de droite
        cpx #3
        beq :+
        lda RB+5,x
        asl a
        lda #0
        rol a
        ora sreg+1
        sta sreg+1
:       lda sreg
        ora sreg+1
        ora RB,x
        ora RB+8,x
        sta ptr4+1              ; voisins de couleur 1-2
        lda RB+12,x
        ora RB+16,x
        eor #$FF
        and ptr4+1              ; pixels vides à border
        sta ptr4+1
        lda OLC
        lsr a
        bcc :+
        lda ptr4+1
        ora RB+12,x
        sta RB+12,x
:       lda OLC
        and #2
        beq :+
        lda ptr4+1
        ora RB+16,x
        sta RB+16,x
:
        inx
        cpx #4
        bne @b
        ; la rangée réécrite
        ldy #0
@w:     tya
        jsr af_adr
        lda RB+12,y
        sta PPUDATA
        jsr af_pl1
        lda RB+16,y
        sta PPUDATA
        iny
        cpy OLW
        bne @w
        ; décalage : M0 <- M1 <- M2, plans <- suivante
        ldx #3
:       lda RB+4,x
        sta RB,x
        lda RB+8,x
        sta RB+4,x
        lda RB+20,x
        sta RB+12,x
        lda RB+24,x
        sta RB+16,x
        dex
        bpl :-
        inc YY
        lda YY
        cmp OLN
        beq :+
        jmp @y
:       lda #0
        tax
        rts
; rangée YY (4 tuiles, 2 plans) -> RB + X (plan 0), RB + X + 4 (plan 1)
ol_rd:  stx ptr3
        lda #0                  ; (colonnes hors de l'image : vides)
        ldy #7
:       sta RB,x
        inx
        dey
        bpl :-
        ldy #0
@t:     tya
        jsr af_adr
        lda PPUDATA
        lda PPUDATA
        sta ptr3+1
        jsr af_pl1
        lda PPUDATA
        lda PPUDATA
        pha
        tya
        clc
        adc ptr3
        tax
        lda ptr3+1
        sta RB,x
        pla
        sta RB+4,x
        iny
        cpy OLW
        bne @t
        rts

; ---------------------------------------------------------------------------
; (3.60) u16 __fastcall__ sleeve_f(u16 t) : manches de polo du vainqueur
; bras levés (32 x 48 à partir de la tuile t, table BH & $7F) : la peau du
; haut des bras (rangées 14-19, x 0-9 et 22-31) prend la couleur du maillot.
; Avant le contour. Écran coupé.
_sleeve_f:
        sta DS
        lda #14
        sta YY
@y:     ldy #0
@c:     tya
        jsr af_adr
        lda PPUDATA
        lda PPUDATA
        sta tmp1                ; plan 0
        jsr af_pl1
        lda PPUDATA
        lda PPUDATA
        sta tmp2                ; plan 1
        eor #$FF
        and tmp1
        and sl_m,y              ; pixels de peau (couleur 1) des bras
        sta sreg
        eor #$FF
        and tmp1
        sta tmp1
        lda tmp2
        ora sreg
        sta tmp2                ; -> couleur 2
        tya
        jsr af_adr
        lda tmp1
        sta PPUDATA
        jsr af_pl1
        lda tmp2
        sta PPUDATA
        iny
        cpy #4
        bne @c
        inc YY
        lda YY
        cmp #20
        bne @y
        lda #0
        tax
        rts
sl_m:   .byte $FF, $C0, $03, $FF
