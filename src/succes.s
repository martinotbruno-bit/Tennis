; Royal Martinot — (3.95) défis 17 à 24 et statistiques par personnage
; (banque 10, en assembleur : la version C faisait 1,3 Ko).
;
; Bloc sauvegardé (SAVEACH, après SAVEP2 : place des variables de hawk.c,
; passées en WBSS ; la RAM de travail $6000-$77FF est écrasée par l'intro à
; chaque allumage) : 'S', 'U', défis 17 à 24 (un bit chacun), matchs joués
; puis gagnés par personnage (les deux divisés par deux à 255 : le
; pourcentage reste juste), somme de contrôle. sv_clear (stats.c) efface la
; signature : bloc refait au prochain usage.
;
; suc_match_f : après chaque match compté au palmarès (sv_after_match),
;   renvoie les défis réussis pour la première fois (sp_new bit 1, fanfare).
; pers_page : page 11 du palmarès, PERSONNAGES (defis_build, defis.c),
;   rendu coupé. La page 10, DEFIS 2/2 : succes2.s, banque 29.
.export _suc_match_f, _pers_page, _sa
.import _cfg, _sc_winner, _sc_sets, _sc_hist, _st_winners, _pal_page, _deco_str
.import _txt_at, _chr_nm, _pct16, pusha, pusha0, _bank_call, _best_page

CTRL_CPU = 2
NCH  = 21                       ; NCHARS (gfx.h)
SA_N = 3 + 2 * NCH              ; octets sous la somme
CP   = 3                        ; matchs joués
CW   = 3 + NCH                  ; matchs gagnés
CFG_CTRL = 2                    ; cfg.ctrl[] (game.h)
CFG_CHR  = 6                    ; cfg.chr[]
NB = _deco_str + 16             ; chiffres : fin du tampon du titre, libre au palmarès

.segment "SAVEACH"
_sa:    .res SA_N + 1

.segment "WBSS"
v_i:    .res 1
v_c:    .res 1
v_x:    .res 1
v_y:    .res 1
v_tw:   .res 1                  ; (dans cet ordre : table thr_v)
v_tp:   .res 1
v_n:    .res 1
v_wi:   .res 1

.segment "BANK10"

; A = somme de contrôle (rotation à gauche puis ou exclusif)
sa_sum:
    lda #$5A
    ldx #0
@l: cmp #$80
    rol a
    eor _sa,x
    inx
    cpx #SA_N
    bne @l
    rts

sa_check:
    lda _sa
    cmp #'S'
    bne @rst
    lda _sa+1
    cmp #'U'
    bne @rst
    jsr sa_sum
    cmp _sa+SA_N
    beq ok
@rst:
    lda #'S'
    sta _sa
    lda #'U'
    sta _sa+1
    lda #0
    ldx #SA_N-1
@c: sta _sa,x
    dex
    cpx #1
    bne @c
commit:
    jsr sa_sum
    sta _sa+SA_N
ok: rts

; défis (bits 0 à 7) : 10 et 50 victoires, 100 matchs (tous personnages,
; joueurs humains des deux équipes) ; 20 coups gagnants dans un match
; (équipe 1) ; gagner avec 6, puis avec les 21 personnages ; un set, puis
; un match sans céder un jeu (équipe 1)
_suc_match_f:
    jsr sa_check
    ldy #1
@side:
    lda _cfg+CFG_CTRL,y
    cmp #CTRL_CPU
    beq @next
    ldx _cfg+CFG_CHR,y
    lda _sa+CP,x
    cmp #255
    bne @inc
    lsr _sa+CP,x
    lsr _sa+CW,x
@inc:
    inc _sa+CP,x
    cpy _sc_winner
    bne @next
    inc _sa+CW,x
@next:
    dey
    bpl @side
    lda #0                      ; totaux (bornés à 255), personnages gagnants
    sta v_tw
    sta v_tp
    sta v_n
    sta v_c
    ldx #NCH-1
@tot:
    lda _sa+CP,x
    clc
    adc v_tp
    bcc :+
    lda #255
:   sta v_tp
    lda _sa+CW,x
    beq @nw
    inc v_n
    clc
    adc v_tw
    bcc :+
    lda #255
:   sta v_tw
@nw:
    dex
    bpl @tot
    lda _st_winners
    sta v_wi
    ldx #5                      ; seuils : un bit par ligne (bit 5 d'abord)
@thr:
    ldy thr_v,x
    lda v_tw,y
    cmp thr_k,x
    rol v_c
    dex
    bpl @thr
    ldy #$80                    ; match sans céder un jeu : victoire de l'équipe 1...
    lda _sc_winner
    beq :+
    ldy #0
:   sty v_n
    lda _sc_sets
    clc
    adc _sc_sets+1
    asl a
    tax
@set:
    dex
    dex
    bmi @sd
    lda _sc_hist+1,x
    bne @lost
    lda #$40                    ; un set sans céder un jeu
    ora v_c
    sta v_c
    bne @set
@lost:
    lda #0                      ; ... et aucun jeu perdu
    sta v_n
    beq @set
@sd:
    lda v_n
    ora v_c
    sta v_c
    lda _sa+2
    eor #$FF
    and v_c
    sta v_n                     ; défis nouveaux
    lda _sa+2
    ora v_c
    sta _sa+2
    jsr commit
    lda v_n
    ldx #0
    rts
thr_v:  .byte 0, 0, 1, 3, 2, 2  ; v_tw, v_tw, v_tp, v_wi, v_n, v_n
thr_k:  .byte 10, 50, 100, 20, 6, NCH

; texte en (v_x, v_y), A/X : la chaîne
txt_xy:
    pha
    txa
    pha
    lda v_x
    jsr pusha
    lda v_y
    jsr pusha
    pla
    tax
    pla
    jmp _txt_at

; nombre A (0 à 255) sur 3 colonnes, calé à droite, en (v_x, v_y)
num_at:
    ldx #'0'-1
    sec
@h: inx
    sbc #100
    bcs @h
    adc #100
    stx NB
    ldx #'0'-1
    sec
@t: inx
    sbc #10
    bcs @t
    adc #10+'0'
    sta NB+2
    stx NB+1
    lda #0
    sta NB+3
    lda #' '
    ldx NB
    cpx #'0'
    bne @p
    sta NB
    ldx NB+1
    cpx #'0'
    bne @p
    sta NB+1
@p: lda #<NB
    ldx #>NB
    jmp txt_xy

; texte A/X en colonne 3, rangée Y
txt3:
    sty v_y
    ldy #3
    sty v_x
    jmp txt_xy

_pers_page:
    jsr sa_check
    ldy #5
    lda #<s_pers
    ldx #>s_pers
    jsr txt3
    lda #0
    sta v_c
    lda #$FF
    sta v_n
    ldx #NCH-1
@mx:
    lda _sa+CP,x
    cmp v_c
    bcc @mn
    beq @mn
    sta v_c
    stx v_n
@mn:
    dex
    bpl @mx
    lda v_n
    bpl :+
    rts                         ; aucun match : le titre seul
:
    ldy #7
    lda #<s_most
    ldx #>s_most
    jsr txt3
    lda #18
    sta v_x
    lda v_n
    jsr _chr_nm
    jsr txt_xy
    lda #2
    sta v_i
    lda #9
    sta v_y
    lda #0
    sta v_c
@pl:
    ldx v_c
    lda _sa+CP,x
    beq @pn
    lda v_i
    sta v_x
    lda v_c
    jsr _chr_nm
    jsr txt_xy
    lda #6
    jsr col
    lda _sa+CP,x
    jsr num_at
    lda #10
    jsr col
    lda _sa+CW,x
    jsr pusha0
    ldx v_c
    lda _sa+CP,x
    ldx #0
    jsr _pct16
    jsr num_at
    lda #13
    jsr col
    lda #<s_pct
    ldx #>s_pct
    jsr txt_xy
    inc v_y
    lda v_y
    cmp #20
    bne @pn
    lda #9
    sta v_y
    lda #17
    sta v_i
@pn:
    inc v_c
    lda v_c
    cmp #NCH
    bne @pl
    lda #16                     ; (3.96) meilleurs résultats en compétition (best.s, banque 16)
    jsr pusha
    lda #<_best_page
    ldx #>_best_page
    jmp _bank_call
; v_x = v_i + A ; X = personnage (v_c)
col:
    clc
    adc v_i
    sta v_x
    ldx v_c
    rts

s_pers: .byte "JOUEURS : MATCHS ET % VICT.", 0
s_most: .byte "LE PLUS JOUE :", 0
s_pct:  .byte "%", 0
