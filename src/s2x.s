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
.export _s2x_go, _news_fix, _outline_f, _sleeve_f, _idle_fix, _armtop_f, _hand_f
.import _zb_nt, _c_dbl
.importzp tmp1, tmp2, tmp3, tmp4, ptr1, ptr2, ptr3, ptr4, sreg

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007

RB = _zb_nt + 160               ; 3 rangées de 18 pixels (bords transparents)
RA = RB                         ; (3.60) rangée du dessus
NFT = _zb_nt + 237              ; (3.61) table des retouches (news_fix $10, idle_fix $00)
RM = RB + 18                    ; rangée en cours
RC = RB + 36                    ; rangée du dessous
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
        ; (3.60) source dans la table $1000 : ses tuiles copiées d'un bloc en
        ; RAM (SRC), puis lues comme en mode RAM (moins d'accès au PPU)
        bit BH
        bmi @ram
        lda BH
        ora #$80
        sta BH
        ldy #0
@cp:    lda TL,y
        pha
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
        lda PPUDATA             ; (lecture à vide)
        tya
        asl a
        asl a
        asl a
        asl a
        tax
        lda #16
        sta sreg
:       lda PPUDATA
        sta SRC,x
        inx
        dec sreg
        bne :-
        iny
        tya
        lsr a
        asl a
        asl a
        asl a                   ; (tuiles copiées / 2) x 8 = rangées
        cmp H8
        bcc @cp
@ram:   lda #$FF                ; (3.60) rangées fixes : dessus RA, en cours RM, dessous RC
        ldx #0
        jsr unp
        lda #0
        ldx #18
        jsr unp
        lda #0
        sta YY
@row:   ldx YY
        inx
        txa
        ldx #36
        jsr unp
        ldx #0                  ; colonne x
@px:    ldy RM+1,x              ; P
        lda RA+1,x              ; A (haut)
        cmp RC+1,x              ; D (bas)
        beq @flat
        lda RM,x                ; C (gauche)
        cmp RM+2,x              ; B (droite)
        beq @flat
        sty ptr3                ; coins : e0 e1 e2 e3
        sty ptr3+1
        sty ptr4
        sty ptr4+1
        cmp RA+1,x
        bne :+
        sta ptr3                ; e0 = C (= A)
:       lda RA+1,x
        cmp RM+2,x
        bne :+
        sta ptr3+1              ; e1 = B (= A)
:       lda RM,x
        cmp RC+1,x
        bne :+
        sta ptr4                ; e2 = C (= D)
:       lda RC+1,x
        cmp RM+2,x
        bne :+
        sta ptr4+1              ; e3 = B (= D)
:       lda ptr3
        lsr a
        rol tmp1                ; plan 0, rangée 2y
        lsr a
        rol tmp2                ; plan 1, rangée 2y
        lda ptr3+1
        lsr a
        rol tmp1
        lsr a
        rol tmp2
        lda ptr4
        lsr a
        rol tmp3                ; plan 0, rangée 2y + 1
        lsr a
        rol tmp4                ; plan 1, rangée 2y + 1
        lda ptr4+1
        lsr a
        rol tmp3
        lsr a
        rol tmp4
        jmp @nx
@flat:  tya                     ; (pas de coin : 4 fois P)
        lsr a
        rol tmp1
        lsr a
        rol tmp2
        tya
        lsr a
        rol tmp1
        lsr a
        rol tmp2
        tya
        lsr a
        rol tmp3
        lsr a
        rol tmp4
        tya
        lsr a
        rol tmp3
        lsr a
        rol tmp4
@nx:    txa
        and #3
        cmp #3
        bne :+
        txa                     ; 4 pixels : les 4 octets de la colonne de tuile
        and #$0C
        tay
        lda tmp1
        sta OB,y
        lda tmp2
        sta OB+1,y
        lda tmp3
        sta OB+2,y
        lda tmp4
        sta OB+3,y
:       inx
        cpx #16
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
        bit PPUSTATUS           ; (3.60) plan 0 : rangées 2y et 2y + 1 d'un trait
        lda tmp3
        sta PPUADDR
        lda tmp4
        sta PPUADDR
        lda OB,x
        sta PPUDATA
        lda OB+2,x
        sta PPUDATA
        lda tmp3                ; plan 1
        sta PPUADDR
        lda tmp4
        ora #8
        sta PPUADDR
        lda OB+1,x
        sta PPUDATA
        lda OB+3,x
        sta PPUDATA
        inx
        inx
        inx
        inx
        cpx #16
        beq :+
        jmp @wr
:       ; rangées : dessus <- en cours <- dessous
        ldx #17
:       lda RM,x
        sta RA,x
        lda RC,x
        sta RM,x
        dex
        bpl :-
        inc YY
        lda YY
        cmp H8
        beq :+
        jmp @row
:       rts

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
        ldx #$10
        stx NFT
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
        ora NFT                 ; (3.61 : table, $10 ou $00)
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
; (3.61) void __fastcall__ idle_fix(u8) : le vainqueur au repos du podium
; (en double : les deux ; 32 x 48 à partir de T_PLAYER, table $0000, ordre de pod_dbl) : ses
; rangées de tuiles 2 à 5 (y 16-47) à droite = celles de gauche en miroir.
; Plus de raquette, la main et le contour de la jambe droite retrouvés.
_idle_fix:
        jsr font_flat           ; (3.63) texte net
        jsr _hand_f
        lda #$1F                ; (3.62) tuiles $FD larme, $FE coeur (joy.c)
        sta PPUADDR
        lda #$D0
        sta PPUADDR
        ldx #0
:       lda idf_joy,x
        sta PPUDATA
        inx
        cpx #32
        bne :-
        lda #$60                ; T_PLAYER (en double : puis T_PLAYER + 24)
        jmp idf0
; (3.61) void __fastcall__ hand_f(u8) : tuile de sprites $3C, poing qui tient
; le socle de la coupe (podium.c, S_HAND ; journal, gmnews2.c)
_hand_f:
        bit PPUSTATUS
        lda #$13                ; (3.61) tuile de sprites $3C : poing qui tient
        sta PPUADDR             ; le socle de la coupe (podium.c, S_HAND)
        lda #$C0
        sta PPUADDR
        ldx #0
:       lda idf_hand,x
        sta PPUDATA
        inx
        cpx #16
        bne :-
        rts
idf0:   jsr idf1
        lda _c_dbl
        beq :+
        lda #$60 + 24
        jmp idf1
:       rts
idf1:   sta YY
        lda #0
        sta NFT
        tay
@l:     sty DS
        lda YY
        clc
        adc idf_s,y
        jsr nf_rd
        jsr nf_flip
        ldy DS
        lda YY
        clc
        adc idf_d,y
        jsr nf_wr
        ldy DS
        iny
        cpy #8
        bne @l
        rts
idf_joy:
        .byte $00,$00,$00,$00,$00,$00,$00,$00, $40,$C0,$C0,$00,$00,$00,$00,$00
        .byte $6C,$92,$82,$44,$28,$10,$00,$00, $6C,$FE,$FE,$7C,$38,$10,$00,$00
idf_hand: .byte $3C, $7E, $FF, $FF, $FF, $7E, $7E, $7E, $3C, $42, $81, $81, $81, $42, $42, $42
idf_s:  .byte 8, 9, 10, 11, 16, 17, 18, 19

; ---------------------------------------------------------------------------
; (3.61) void __fastcall__ armtop_f(u16 t) : le vainqueur bras levés du podium
; ou du journal (tuile : octet bas ; table : octet haut, $00 ou $10) : le haut des avant-bras (rangées 0-3, x 1-6 et
; 25-30) droit, sans la main arrondie : il rejoint les poings (sprites
; S_HAND) qui tiennent le socle de la coupe au-dessus de la tête.
_armtop_f:
        sta YY
        stx NFT                 ; (table : $00 podium, $10 journal)
        lda YY
        jsr at1
        lda YY
        clc
        adc #5
at1:    sta DS
        jsr nf_rd
        ldx #3
:       lda #$7E
        sta RB,x
        lda #$42
        sta RB+8,x
        dex
        bpl :-
        lda DS
        jmp nf_wr
idf_d:  .byte 13, 12, 15, 14, 21, 20, 23, 22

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
; (couleurs 1 et 2) prend la couleur du contour. Les parties déjà sombres
; (cheveux, short, raquette) n'en reçoivent pas : la raquette effacée
; ensuite (pod_noracket) ne laisse pas de trace. Par bandes de 8 rangées
; (4 tuiles lues d'un bloc dans BND, traitées, réécrites d'un bloc) ;
; masques d'origine des couleurs 1-2 : PRV (rangée du dessus), CUR, NXM
; (première rangée de la bande suivante). Écran coupé.
BND = RB                        ; 4 tuiles de 16 octets
PRV = _zb_nt + 224
CUR = _zb_nt + 228
NXM = _zb_nt + 232
_outline_f:
        sta DS
        txa
        and #4
        beq :+
        lda #2                  ; (bit 2 : 2 colonnes de tuiles, 16 px)
        bne :++
:       lda #4
:       sta tmp2                ; colonnes
        txa
        and #3
        bne :+
        lda #3                  ; (couleur 0 : sombre)
:       sta tmp1                ; couleur
        lda H8
        lsr a
        lsr a
        sta ptr3+1              ; bandes de 8 rangées : 2 H8 / 8
        lda #0
        sta ptr3                ; bande
        ldx #3
:       sta PRV,x
        dex
        bpl :-
@band:  lda ptr3
        asl a
        asl a
        asl a
        sta YY                  ; haut de la bande
        ; les 4 tuiles de la bande (vides hors de l'image)
        ldy #0
@ld:    tya
        asl a
        asl a
        asl a
        asl a
        tax
        lda #16
        sta sreg
        cpy tmp2
        bcs @z
        tya
        jsr af_adr
        lda PPUDATA             ; (lecture à vide)
:       lda PPUDATA
        sta BND,x
        inx
        dec sreg
        bne :-
        beq @ln
@z:     lda #0
:       sta BND,x
        inx
        dec sreg
        bne :-
@ln:    iny
        cpy #4
        bne @ld
        ; masque de la rangée suivant la bande
        ldx #3
        lda #0
:       sta NXM,x
        dex
        bpl :-
        lda ptr3
        clc
        adc #1
        cmp ptr3+1
        bcs @rows
        lda YY
        clc
        adc #8
        sta YY
        ldy #0
@nm:    cpy tmp2
        bcs @nd
        tya
        jsr af_adr
        lda PPUDATA
        lda PPUDATA
        sta sreg
        jsr af_pl1
        lda PPUDATA
        lda PPUDATA
        eor sreg
        sta NXM,y
        iny
        cpy #4
        bne @nm
@nd:    lda YY
        sec
        sbc #8
        sta YY
@rows:  lda #0
        sta sreg+1              ; rangée r de la bande
@r:     ldy #0
:       tya
        asl a
        asl a
        asl a
        asl a
        ora sreg+1
        tax
        lda BND,x
        eor BND+8,x
        sta CUR,y
        iny
        cpy #4
        bne :-
        lda #0
        sta ptr4                ; bit 0 de l'octet de gauche, en bit 7
        ldy #0
@t:     lda CUR,y
        lsr a
        ora ptr4
        sta ptr4+1              ; voisins de gauche
        lda #0
        ror a
        sta ptr4
        lda CUR,y
        asl a
        ora ptr4+1
        sta ptr4+1              ; + voisins de droite
        cpy #3
        beq :+
        lda CUR+1,y
        asl a
        lda #0
        rol a
        ora ptr4+1
        sta ptr4+1
:       lda PRV,y
        ora ptr4+1
        sta ptr4+1              ; + dessus
        tya
        asl a
        asl a
        asl a
        asl a
        ora sreg+1
        tax
        lda sreg+1
        cmp #7
        bcc :+
        lda NXM,y
        jmp :++
:       lda BND+1,x
        eor BND+9,x
:       ora ptr4+1              ; + dessous
        sta ptr4+1
        lda BND,x
        ora BND+8,x
        eor #$FF
        and ptr4+1              ; pixels vides à border
        sta ptr4+1
        lda tmp1
        lsr a
        bcc :+
        lda ptr4+1
        ora BND,x
        sta BND,x
:       lda tmp1
        and #2
        beq :+
        lda ptr4+1
        ora BND+8,x
        sta BND+8,x
:       iny
        cpy #4
        beq :+
        jmp @t
:       ldx #3
:       lda CUR,x
        sta PRV,x
        dex
        bpl :-
        inc sreg+1
        lda sreg+1
        cmp #8
        beq :+
        jmp @r
        ; la bande réécrite
:       ldy #0
@wb:    cpy tmp2
        bcs @wd
        tya
        jsr af_adr
        tya
        asl a
        asl a
        asl a
        asl a
        tax
        lda #16
        sta sreg
:       lda BND,x
        sta PPUDATA
        inx
        dec sreg
        bne :-
        iny
        cpy #4
        bne @wb
@wd:    inc ptr3
        lda ptr3
        cmp ptr3+1
        beq :+
        jmp @band
:       lda tmp1                ; (3.63) personnage entier (contour sombre,
        cmp #3                  ; 4 colonnes, 48 rangées) : le sourire
        bne ff_x
        lda tmp2
        cmp #4
        bne ff_x
        lda H8
        cmp #24
        bne ff_x
        ; (3.63) visage : yeux (couleur 3, rangée 7) et peau sous les yeux
        ; vérifiés, puis un sourire de 4 pixels (rangées 9-10, x 15-18)
        ldy #0
@fc:    jsr ff_rd
        lda ptr4
        and ff_t+2,y
        cmp ff_t+2,y
        bne ff_x
        lda ptr4+1
        and ff_t+2,y
        cmp ff_t+3,y
        bne ff_x
        iny
        iny
        iny
        iny
        cpy #20
        bne @fc
        ldy #8                  ; (les 3 dernières entrées : peau -> couleur 3)
@fw:    jsr ff_rd
        lda ptr4
        ora ff_t+2,y
        sta ptr4
        lda ff_t+1,y
        jsr af_adr
        lda ptr4
        sta PPUDATA
        jsr af_pl1
        lda ptr4+1
        ora ff_t+2,y
        sta PPUDATA
        iny
        iny
        iny
        iny
        cpy #20
        bne @fw
ff_x:   lda #0
        tax
        rts
; rangée ff_t,y, colonne de tuile ff_t+1,y : plans 0 et 1 dans ptr4, ptr4+1
ff_rd:  lda ff_t,y
        sta YY
        lda ff_t+1,y
        jsr af_adr
        lda PPUDATA
        lda PPUDATA
        sta ptr4
        jsr af_pl1
        lda PPUDATA
        lda PPUDATA
        sta ptr4+1
        rts
; rangée, colonne de tuile, masque, plan 1 attendu (masque : couleur 3, 0 : peau)
; (3.75 : nouveau visage, yeux en x 12-13 et 18-19 ; coins de la bouche en
; rangée 9, x 13 et 18, puis rangée 10, x 16-17 à côté de la bouche dessinée)
ff_t:   .byte 7, 1, $0C, $0C,   7, 2, $30, $30
        .byte 9, 1, $04, $00,   9, 2, $20, $00,   10, 2, $C0, $00

; (3.63) void font_flat(void) : la police sans son ombre claire (tuiles $21
; à $5A : plan 0 = plan 1, lettres en couleur 3 seule), texte net au podium.
; Écran coupé ; chr_reload la rétablit à la scène suivante.
font_flat:
        lda #$21
        sta tmp1
@t:     lsr a
        lsr a
        lsr a
        lsr a
        sta tmp3
        lda tmp1
        asl a
        asl a
        asl a
        asl a
        sta tmp4
        jsr af_pl1
        lda PPUDATA
        ldx #0
:       lda PPUDATA
        sta RB,x
        inx
        cpx #8
        bne :-
        jsr af_set
        ldx #0
:       lda RB,x
        sta PPUDATA
        inx
        cpx #8
        bne :-
        inc tmp1
        lda tmp1
        cmp #$5B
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

