; Royal Martinot — (3.97) palmarès et fin de compétition, banque 13 (place
; libérée par le jeu de tuiles 1, lu dans les tuiles d'origine).
;
; h2h_rows (page ADVERSAIRES 2/2, lastm.c) : l'adversaire préféré (le plus
; battu ; à égalité, le moins de défaites) et la bête noire (celui qui vous
; bat le plus, avec plus de défaites que de victoires ; à égalité, le moins
; de victoires), d'après les face-à-face (sw_h2h, stats.c : victoires << 4
; | défaites), rangées 18 et 19 : « PREFERE :    LOLA (5-1) ».
;
; (3.97) DÉFIS 3/3 (page 12 du palmarès, entre DÉFIS 2/3, page 10, et
; PERSONNAGES, page 11) : 8 défis de plus, bits de d3 (SAVEVER, best.s),
; validés par d3_eval (fin de sv_after_match et de sv_comp_end, stats.c) ;
; comptés dans le titre honorifique (honor.s, sur 32). La navigation
; (GAUCHE/DROITE, screens.c, banque 1 pleine) va de 0 à 11 : pal_remap (au
; début de palmares_build) glisse la page 12 entre 10 et 11 d'après la page
; d'avant (13 : de 12 vers la droite ; 11 depuis 10 : 12 ; 11 depuis 12 :
; 10 ; 10 depuis 11 : 12).
.export _h2h_rows, _d3_page, _pal_remap, pg_d3, _parc_lost, _parc_tick, _pc_on
.import _sw_h2h, _txt_at, _team_label, _comp_l1, pusha, _bank_call, _honor_row, _tw_row
.import _surf_name, _d3, _pal_page, _scr_state, _deco_str, _d3_eval, _far_call1
.importzp _fc_bank, _fc_fn, _c_nh, _scroll_x, _scroll_nt
.import _sw_lm, _c_type, _c_stage, _c_rank, _ppu_off, _ppu_on, _chr_reload, _screen_begin, _deco_go
.importzp tmp1, tmp2, tmp3, tmp4, ptr1, ptr2

NCH = 21
LB  = _comp_l1                  ; (tampon des libellés : nom et bilan ; LB+26, LB+27 : rangée, personnage)
R_Y = LB + 26
R_K = LB + 27

.segment "BANK13"

_h2h_rows:
    lda #0
    sta tmp1                    ; victoires du préféré
    sta tmp3                    ; victoires de la bête noire
    sta tmp4                    ; défaites de la bête noire
    lda #$FF
    sta ptr1                    ; préféré
    sta ptr1+1                  ; bête noire
    lda _sw_h2h
    cmp #'H'
    bne @done
    ldx #0
@l: lda _sw_h2h+1,x
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta ptr2                    ; w
    pla
    and #15
    sta ptr2+1                  ; l
    lda ptr2                    ; préféré : w > 0, plus de victoires, ou autant et moins de défaites
    beq @nb
    cmp tmp1
    bcc @nb
    bne @sf
    lda ptr2+1
    cmp tmp2
    bcs @nb
@sf:stx ptr1
    lda ptr2
    sta tmp1
    lda ptr2+1
    sta tmp2
@nb:lda ptr2                    ; bête noire : l > w, plus de défaites, ou autant et moins de victoires
    cmp ptr2+1
    bcs @nx
    lda ptr2+1
    cmp tmp4
    bcc @nx
    bne @sb
    lda ptr2
    cmp tmp3
    bcs @nx
@sb:stx ptr1+1
    lda ptr2+1
    sta tmp4
    lda ptr2
    sta tmp3
@nx:inx
    cpx #NCH
    bne @l
@done:
    lda ptr1+1
    pha
    lda ptr1
    sta R_K
    ldy #18
    lda #<s_pref
    ldx #>s_pref
    jsr row
    pla
    sta R_K
    ldy #19
    lda #<s_bete
    ldx #>s_bete
    ; (suite)

; libellé A/X en colonne 2, rangée Y, puis le personnage R_K et son bilan
; en colonne 15 (« - » : aucun)
row:
    sty R_Y
    pha
    txa
    pha
    lda #2
    jsr pusha
    lda R_Y
    jsr pusha
    pla
    tax
    pla
    jsr _txt_at
    lda R_K
    cmp #NCH
    bcs @dash
    jsr pusha
    lda #255
    jsr pusha
    lda #<LB
    ldx #>LB
    jsr _team_label
    ldy #0
@e: lda LB,y
    beq @f
    iny
    bne @e
@f: lda #' '
    sta LB,y
    iny
    lda #'('
    sta LB,y
    iny
    ldx R_K
    lda _sw_h2h+1,x
    lsr a
    lsr a
    lsr a
    lsr a
    jsr dec2
    lda #'-'
    sta LB,y
    iny
    ldx R_K
    lda _sw_h2h+1,x
    and #15
    jsr dec2
    lda #')'
    sta LB,y
    iny
    lda #0
    sta LB,y
    lda #<LB
    ldx #>LB
    bne @put
@dash:
    lda #<s_dash
    ldx #>s_dash
@put:
    pha
    txa
    pha
    lda #15
    jsr pusha
    lda R_Y
    jsr pusha
    pla
    tax
    pla
    jmp _txt_at

; A (0 à 15) en décimal dans LB,Y
dec2:
    cmp #10
    bcc @o
    pha
    lda #'1'
    sta LB,y
    iny
    pla
    sbc #10
@o: ora #'0'
    sta LB,y
    iny
    rts

s_pref: .byte "PREFERE :", 0
s_bete: .byte "BETE NOIRE :", 0


SS_PAL   = 6                    ; SS_PALMARES (app.h)
NB       = _deco_str + 16

.segment "WBSS"
pg_prev: .res 1
pg_d3:   .res 1                 ; page 12 construite sous le numéro 10 (suc_page, pn_page)
_pc_on:  .res 1                 ; écran PARCOURS affiché (parc_tick)

.segment "BANK13"

; (3.97) parcours en fin de compétition (KO, poules, personnalisée ; un
; seul joueur humain) : les matchs joués (5 au plus), d'après
; les derniers matchs (sw_lm, lastm.c : 6 octets, le plus récent en tête),
; du premier au dernier : « n. NOM   V 6-3 6-4 » (3 sets ; « + » au-delà)
CT_LEAGUE = 2
CT_SEASON = 3
CT_GRAND  = 5
P_N = LB + 24                   ; matchs restants (variables dans comp_l1, après le texte)
P_Y = LB + 25
P_K = LB + 26
P_R = LB + 27                   ; numéro du match

; parcours possible ? (C = 0 : oui ; P_N, nombre de matchs)
parc_ok:
    lda _c_nh
    cmp #2
    bcs @no
    lda _c_type
    cmp #CT_GRAND
    bcs @no
    cmp #CT_LEAGUE
    beq @no
    cmp #CT_SEASON
    beq @no
    lda _sw_lm
    cmp #'L'
    bne @no
    ldx _c_stage                ; matchs : c_stage, + 1 si perdue (étape avancée par une victoire) ;
    lda _c_rank                 ; poules : + 1 sauf éliminé en poules (5e)
    ldy _c_type
    cpy #1
    bne @k
    cmp #5
    beq :+
    inx
    bne :+
@k: cmp #2
    bcc :+
    inx
:   cpx #6
    bcc :+
    ldx #5
:   stx P_N
    clc
    rts
@no:sec
    rts

; rangées P_Y et suivantes
parc_rows:
    lda #0
    sta P_R
@l: dec P_N
    bpl :+
    rts
:   lda P_N                     ; entrée P_N x 6 + 1
    asl a
    adc P_N
    asl a
    tax
    inx
    stx P_K
    lda _sw_lm,x
    cmp #$FF
    bne :+
    jmp @l
:   inc P_R
    and #$7F
    jsr pusha
    lda #255
    jsr pusha
    lda #<LB
    ldx #>LB
    jsr _team_label
    lda #<LB
    sta ptr1
    lda #>LB
    sta ptr1+1
    ldy #8
    lda P_Y
    jsr txtp
    ldx P_K                     ; « V 6-3 6-4 » en colonne 15 (LB+1...)
    lda _sw_lm,x
    ldy #'V'
    asl a
    bcs :+
    ldy #'D'
:   sty LB+1
    lda _sw_lm+2,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta tmp3                    ; sets joués
    ldy #2
@s: lda #' '
    sta LB,y
    iny
    cpy #(2 + 4 * 3)
    bcs @e
    lda tmp3
    beq @e
    dec tmp3
    lda _sw_lm+3,x
    inx
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    ora #'0'
    sta LB,y
    iny
    lda #'-'
    sta LB,y
    iny
    pla
    and #15
    ora #'0'
    sta LB,y
    iny
    bne @s
@e: lda tmp3                    ; plus de 3 sets
    beq :+
    lda #'+'
    sta LB,y
    iny
:   lda #0
    sta LB,y
    lda #<(LB+1)
    sta ptr1
    lda #>(LB+1)
    sta ptr1+1
    ldy #15
    lda P_Y
    jsr txtp
    lda P_R                     ; numéro en colonne 5
    ora #'0'
    sta LB
    lda #'.'
    sta LB+1
    lda #0
    sta LB+2
    lda #<LB
    sta ptr1
    lda #>LB
    sta ptr1+1
    ldy #5
    lda P_Y
    jsr txtp
    inc P_Y
    jmp @l

; compétition perdue (comp_lost, complost.c) : rangées 11 à 16
_parc_lost:
    jsr back                    ; (consigne, rangée 26, colonne 6 : centrée)
    jsr parc_ok
    bcs @x
    lda #<s_parc
    sta ptr1
    lda #>s_parc
    sta ptr1+1
    ldy #5
    lda #11
    jsr txtp
    lda #12
    sta P_Y
    jmp parc_rows
@x: rts

; u16 __fastcall__ parc_tick(u16 pad) : compétition gagnée, à la sortie de
; l'image du champion (champ_tick, highlight.c) : l'écran PARCOURS, puis A
; ou START (1 : fini)
_parc_tick:
    ldy _pc_on
    bne @w
    jsr parc_ok
    bcs @end
    inc _pc_on
    jsr _ppu_off
    jsr _chr_reload
    lda #0
    sta _scroll_x
    sta _scroll_nt
    lda #1
    jsr pusha
    lda #<_screen_begin
    ldx #>_screen_begin
    jsr _bank_call
    ldx #8
:   lda s_parc,x
    sta _deco_str,x
    dex
    bpl :-
    lda #0
    sta _deco_str+8             ; (sans « : »)
    lda #9
    jsr pusha
    lda #<_deco_go
    ldx #>_deco_go
    jsr _bank_call
    lda #<s_win
    sta ptr1
    lda #>s_win
    sta ptr1+1
    ldy #5
    lda #6
    jsr txtp
    lda #9
    sta P_Y
    jsr parc_rows
    jsr back
    jsr _ppu_on
    jmp @z
@w: and #$90                    ; A ou START : fini
    bne @end
@z: lda #0
    tax
    rts
@end:
    lda #0
    sta _pc_on
    lda #1
    ldx #0
    rts

back:
    lda #<s_back
    sta ptr1
    lda #>s_back
    sta ptr1+1
    ldy #6
    lda #26
    jmp txtp

s_parc: .byte "PARCOURS :", 0
s_win:  .byte "VAINQUEUR !", 0
s_back: .byte "A : RETOUR AU TITRE", 0

.segment "BANK3"

_pal_remap:
    lda _scr_state              ; (arrivée depuis le titre : rien à corriger)
    cmp #SS_PAL
    bne @d
    ldx pg_prev
    lda _pal_page
    cmp #13
    bne @a
    lda #11
    bne @s
@a: cmp #11
    bne @b
    cpx #10
    bne @c
    lda #12
    bne @s
@c: cpx #12
    bne @d
    lda #10
    bne @s
@b: cmp #10
    bne @d
    cpx #11
    bne @d
    lda #12
@s: sta _pal_page
@d: lda #16                     ; défis 25 à 32 à jour (titres, rang mondial : d3_eval, best.s)
    sta _fc_bank
    lda #<_d3_eval
    sta _fc_fn
    lda #>_d3_eval
    sta _fc_fn+1
    lda #0
    tax
    jsr _far_call1
    lda _pal_page
    sta pg_prev
    cmp #12                     ; page 12 : construite comme la 10 (palm.c, defis.c),
    bne @e                      ; aiguillée par suc_page (succes2.s) ; d3_page
    lda #10                     ; remet 12
    sta _pal_page
    sta pg_d3
@e: rts


.segment "BANK13"

; page 12 : DÉFIS 3/3 (comme suc_page, succes2.s ; variables dans le
; tampon comp_l1, appels de txt_at)
D_B = LB + 28                   ; bits restants
D_N = LB + 29                   ; réussis
D_I = LB + 30                   ; défi
_d3_page:
    lda _d3
    sta D_B
    lda #0
    sta D_N
    sta D_I
    ldx #<s_def3
    ldy #3
    lda #5
    jsr put
@l: lda D_I
    asl a
    tax
    lda d3_tab,x
    sta ptr1
    lda d3_tab+1,x
    sta ptr1+1
    ldy #3
    jsr rowi
    jsr txtp
    lda D_I                     ; défis 0 à 3 : la surface (surf_name, gfx.c, banque fixe)
    cmp #4
    bcs @nd
    asl a
    tax
    lda _surf_name,x
    sta ptr1
    lda _surf_name+1,x
    sta ptr1+1
    ldy #14
    jsr rowi
    jsr txtp
@nd:ldx #<s_dash
    ldy #29
    lsr D_B
    bcc @no
    inc D_N
    dey
    ldx #<s_ok
@no:jsr rowi
    jsr put
    inc D_I
    lda D_I
    cmp #8
    bne @l
    ldx #<s_reu                 ; « RÉUSSIS : n/8 »
    ldy #17
    lda #5
    jsr put
    lda D_N
    ora #'0'
    sta NB
    lda #'/'
    sta NB+1
    lda #'8'
    sta NB+2
    lda #0
    sta NB+3
    lda #<NB
    sta ptr1
    lda #>NB
    sta ptr1+1
    ldy #27
    lda #5
    jsr txtp
    lda #12                     ; de nouveau la page 12 (NOUVEAU : pn_page, best.s)
    sta _pal_page
    lda #0
    sta pg_d3
    lda #12                     ; (4.01) ligne du succès « entre les jambes », puis rangée 17 :
    jsr pusha                   ; le titre honorifique (tw_row, twsuc.s, banque 12 ; honor.s, banque 20)
    lda #<_tw_row
    ldx #>_tw_row
    jmp _bank_call

rowi:                           ; A : rangée du défi D_I (7 à 14)
    lda D_I
    clc
    adc #7
    rts
; chaîne de la page des textes (bas X) en colonne Y, rangée A
put:
    stx ptr1
    ldx #>s_def3
    stx ptr1+1
; chaîne ptr1 en colonne Y, rangée A
txtp:
    pha
    tya
    jsr pusha
    pla
    jsr pusha
    lda ptr1
    ldx ptr1+1
    jmp _txt_at

d3_tab: .addr s_e0, s_e0, s_e0, s_e0, s_e4, s_e5, s_e6, s_e7
s_def3: .byte "DEFIS 3/3", 0
s_reu:  .byte "REUSSIS :", 0
s_ok:   .byte "OK", 0
s_dash: .byte "-", 0
s_e0:   .byte "GAGNER SUR", 0
s_e4:   .byte "BATTRE 10 ADVERSAIRES", 0
s_e5:   .byte "3 TITRES", 0
s_e6:   .byte "10 TITRES", 0
s_e7:   .byte "TOP 10 MONDIAL", 0
.assert >s_def3 = >s_dash, error, "palm3.s : textes de put sur deux pages"
