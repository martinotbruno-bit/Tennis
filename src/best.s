; Royal Martinot — (3.96) meilleur résultat en compétition par personnage
; (page 11 du palmarès) et « NOUVEAU ! » (onglet PALMARÈS du titre, page
; changée) jusqu'à ce que la page soit vue.
;
; Bloc sauvegardé SAVEBR (après SAVEACH : place des variables de hawkbg.s,
; passées en WBSS) : 'B', 'R', meilleur rang par personnage (1 vainqueur,
; 2 finaliste, 3 demi-finale... ; 0 jamais), drapeaux NOUVEAU : 1 records
; (page 2), 4 défis 17 à 24 (page 10), 8 défis 1 à 16 (page 3), 16
; meilleur résultat (page 11). Pas de somme : le bloc ne porte que de
; l'affichage ; signature fausse = bloc remis à zéro. sv_clear (stats.c)
; efface la signature.
;
; Banque 16 : bp_or (fin de sv_after_match, les bits de sp_new) et best_f
; (sv_comp_end), par far_call depuis stats.c ; pn_page (palm.c), pn_title
; (title_court, extras.c), best_page (fin de pers_page, succes.s).
.export _sv_ver, sv_v, _bp, _bp_or, _best_f, _pn_page, _pn_title, _best_page
.import _sa, _pal_page, _txt_off, _txt_at, _deco_str, pusha, _bank_call, _h2h_rows
.importzp tmp1, tmp2

NCH  = 21
BP_N = 2 + NCH + 1
PN   = 2 + NCH
NB   = _deco_str + 16           ; (chiffre : fin du tampon du titre, libre au palmarès)

.segment "SAVEBR"
_bp:    .res BP_N

.segment "SAVEVER"
sv_v:   .res 2                  ; 'V', numéro de version de la sauvegarde
SV_NUM = 96

.segment "WBSS"
q_x:    .res 1
q_y:    .res 1
q_c:    .res 1

.segment "BANK16"

; (3.96) au démarrage (cust_reset, career.c) : une sauvegarde d'une version
; précédente est entièrement effacée, comme une cartouche neuve ($7800-$7AFF
; et $7F80-$7FFF, comme EFFACER LES DONNÉES, erase.c) ; chaque bloc,
; invalide, reprend ses valeurs de départ. Pour repartir à neuf à une
; prochaine version, changer SV_NUM.
_sv_ver:
    lda sv_v
    cmp #'V'
    bne @w
    lda sv_v+1
    cmp #SV_NUM
    beq @ok
@w: lda #0
    tax
@l: sta $7800,x
    sta $7900,x
    sta $7A00,x
    inx
    bne @l
    ldx #$7F
@m: sta $7F80,x
    dex
    bpl @m
    lda #'V'
    sta sv_v
    lda #SV_NUM
    sta sv_v+1
@ok: rts

bp_chk:
    lda _bp
    cmp #'B'
    bne @r
    lda _bp+1
    cmp #'R'
    beq @ok
@r: lda #0
    ldx #BP_N-1
@c: sta _bp,x
    dex
    bne @c
    lda #'B'
    sta _bp
    lda #'R'
    sta _bp+1
@ok: rts

; u16 __fastcall__ bp_or(u16 sp_new) : 1 record, 4 et 8 défis
_bp_or:
    and #13
    pha
    jsr bp_chk
    pla
p_or:
    ora _bp+PN
    sta _bp+PN
    rts

; u16 __fastcall__ best_f(u16 rang | personnage << 8)
_best_f:
    sta tmp1
    stx tmp2
    jsr bp_chk
    ldx tmp2
    lda _bp+2,x
    beq @s
    cmp tmp1
    bcc @n
    beq @n
@s: lda tmp1
    sta _bp+2,x
    lda #16
    bne p_or
@n: rts


; page du palmarès dont le drapeau est levé : « NOUVEAU ! » en or au pied
; (rangée 25, colonne 23, après GAUCHE/DROITE : PAGE), drapeau baissé
_pn_page:
    lda _pal_page               ; (3.97) ADVERSAIRES 2/2 : préféré et bête noire (palm3.s, banque 13)
    cmp #8
    bne @h
    lda #13
    jsr pusha
    lda #<_h2h_rows
    ldx #>_h2h_rows
    jsr _bank_call
@h: lda _bp
    cmp #'B'
    bne @x
    ldx #3
@f: lda _pal_page
    cmp pg_t,x
    beq @hit
    dex
    bpl @f
@x: rts
@hit:
    lda pg_b,x
    and _bp+PN
    beq @x
    eor _bp+PN
    sta _bp+PN
    ldy #25
    lda #23
    bne gold

; écran titre : un drapeau levé, « NOUVEAU ! » à droite de PALMARÈS
_pn_title:
    lda _bp
    cmp #'B'
    bne pn_x
    lda _bp+PN
    beq pn_x
    ldy #24
    lda #18
gold:
    sty tmp1
    jsr pusha
    lda tmp1
    jsr pusha
    lda #$40
    sta _txt_off
    lda #<s_new
    ldx #>s_new
    jsr _txt_at
    lda #0
    sta _txt_off
pn_x:
    rts

pg_t:   .byte 2, 10, 3, 11
pg_b:   .byte 1, 4, 8, 16
s_new:  .byte "NOUVEAU !", 0


; page 11 : après chaque ligne de pers_page (personnages qui ont joué, 11
; par colonne, rangées 9 à 19), la lettre du meilleur résultat en colonne
; 16 ou 31 : V vainqueur, F finale, D demi-finale ; la légende en rangée 21
_best_page:
    lda _bp
    cmp #'B'
    bne @x
    lda #16
    sta q_x
    lda #9
    sta q_y
    lda #0
    sta q_c
@l: ldx q_c
    lda _sa+3,x                 ; (matchs joués : succes.s, CP = 3)
    beq @n
    lda _bp+2,x
    beq @adv
    cmp #4
    bcs @adv
    tay
    lda mk-1,y
    sta NB
    lda #0
    sta NB+1
    lda q_x
    jsr pusha
    lda q_y
    jsr pusha
    lda #<NB
    ldx #>NB
    jsr _txt_at
@adv:
    inc q_y
    lda q_y
    cmp #20
    bne @n
    lda #9
    sta q_y
    lda #31
    sta q_x
@n: inc q_c
    lda q_c
    cmp #NCH
    bne @l
    lda #2
    jsr pusha
    lda #21
    jsr pusha
    lda #<s_leg
    ldx #>s_leg
    jmp _txt_at
@x: rts

mk:     .byte "VFD"
s_leg:  .byte "V VAINQUEUR  F FINALE  D DEMI", 0
