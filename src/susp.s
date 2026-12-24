; Royal Martinot — (3.82) compétition à plusieurs joueurs humains : à la
; fin d'un set contre l'ordinateur, le match est suspendu et le tour passe
; au joueur suivant ; chacun reprend son match au set suivant, à son tour
; (screens.c : écran de fin de set, page du prochain match).
;
; Emplacements des matchs suspendus (63 octets, un par joueur humain k) :
; 0 et 1 en page 1, au-dessus de la pile matérielle (elle n'en prend pas
; 48 octets : $0180 à $01FF lui restent) ; 2 et 3 dans le tampon du podium
; (pod_buf, libre pendant la compétition ; pod_buf[0] est effacé à chaque
; match, le code de la reprise rapide est à pod_buf + 128). Bit k de
; c_susp ($017F, screens.c) : match du joueur k suspendu.

.export _comp_susp, _slot_io_f, _mres_f, _susp_mine, _susp_go, _susp_page, _man_deco, _opt_reset, _man_text, _deco_go, _last_match, _rec_line, _hand_screen
.import _sc_winner, _cfg, _team_label, _comp_l1, _txt_off, _num2, _sfx_crowd, _sw_rec, _sv
.import _comp_who, _comp_me, _comp_opponent, _c_pl, _c_pl2
.import _opt_val
.import _deco_str, _deco_kind, _deco_row, _menu_deco_begin, _deco_title, _deco_frame
.import _comp_switch, _c_stage, _pod_buf, _mresume, _last_mode
.import _msave_tail, _msave_restore, _bank_call, _far_call, _txt_at, pusha, pushax
.import _sc_sets, _sc_hist, _sc_server, _sc_swap, _sc_set_first_server, _sc_balls, _sc_set_no
.import _st_points, _st_aces, _st_dfaults, _st_winners, _st_errors, _st_first_in, _st_first_tot
.import _st_longest, _st_canon, _st_ctry, _st_perf, _st_ptry, _st_vmax, _st_vmaxp, _st_lim, _st_close
.import _st_forced, _st_brun, _tm_set, _st_warn, _st_sanc
.importzp _c_me, _c_nh, _os_ov, _os_st, _st_vsum
.importzp tmp1, tmp2, tmp3, tmp4, ptr1, ptr2

C_SUSP   = $017F
BANK_CAR = 19
MODE_COMP = 3

; ---------------------------------------------------------------------------
; u8 __fastcall__ comp_susp(u8 go) (banque 5, comp.c) : le joueur humain
; suivant (dans l'ordre) encore en lice au même tour : 1 + son numéro, 0 si
; aucun ; go : le tour lui passe (comp_switch). (Contre un autre joueur
; humain, le match se joue d'une traite : vérifié par screens.c.)
.segment "BANK5"
_comp_susp:
        sta tmp1
        ldx _c_me
@l:     inx
        txa
        and #3
        tax
        cpx _c_me
        beq @no
        cpx _c_nh
        bcs @l
        lda _os_ov,x
        bne @l
        lda _os_st,x
        cmp _c_stage
        bne @l
        lda tmp1
        beq @r
        txa
        jsr _comp_switch                ; (c_me = k)
        ldx _c_me
@r:     inx
        txa
        ldx #0
        rts
@no:    lda #0
        tax
        rts

; ---------------------------------------------------------------------------
.segment "BANK1"
; ce qui est gardé : ni le 5e set (jamais suspendu), ni le service en
; double (à plusieurs, la compétition se joue en simple), ni la série en
; cours, l'avertissement pour abus de raquette ou le coin de la caméra fixe
; (variables voisines en mémoire regroupées : vérifié à l'édition des liens)
sl_tab:
        .addr _sc_sets                  ; sc_sets, puis les 4 premiers sets de sc_hist
        .byte 10
        .addr _sc_server                ; sc_server, sc_swap
        .byte 2
        .addr _sc_set_first_server      ; sc_set_first_server, sc_balls
        .byte 2
        .addr _st_points                ; st_points à st_ctry
        .byte 19
        .addr _st_perf                  ; st_perf, st_ptry
        .byte 4
        .addr _st_vmax                  ; st_vmax, st_vmaxp
        .byte 4
        .addr _st_lim                   ; st_lim, st_close
        .byte 3
        .addr _st_vsum
        .byte 4
        .addr _st_forced
        .byte 2
        .addr _st_brun
        .byte 1
        .addr _tm_set                   ; durées des 4 premiers sets
        .byte 8
        .addr _st_warn                  ; st_warn, st_sanc
        .byte 4
.assert _sc_hist = _sc_sets + 2, lderror, "susp.s : sc_hist après sc_sets"
.assert _sc_swap = _sc_server + 1, lderror, "susp.s : sc_swap après sc_server"
.assert _sc_balls = _sc_set_first_server + 1, lderror, "susp.s : sc_balls"
.assert _st_aces = _st_points + 2 && _st_dfaults = _st_points + 4 && _st_winners = _st_points + 6, lderror, "susp.s : st_points..."
.assert _st_errors = _st_points + 8 && _st_first_in = _st_points + 10 && _st_first_tot = _st_points + 12, lderror, "susp.s : st_errors..."
.assert _st_longest = _st_points + 14 && _st_canon = _st_points + 15 && _st_ctry = _st_points + 17, lderror, "susp.s : st_longest..."
.assert _st_ptry = _st_perf + 2, lderror, "susp.s : st_ptry"
.assert _st_vmaxp = _st_vmax + 2, lderror, "susp.s : st_vmaxp"
.assert _st_close = _st_lim + 2, lderror, "susp.s : st_close"
.assert _st_sanc = _st_warn + 2, lderror, "susp.s : st_sanc"
SL_TAB_LEN = * - sl_tab                 ; (63 octets)
sl_lo:  .byte <$0101, <$0140, <(_pod_buf + 1), <(_pod_buf + 64)
sl_hi:  .byte >$0101, >$0140, >(_pod_buf + 1), >(_pod_buf + 64)
bit_k:  .byte 1, 2, 4, 8

; (banque 1, avec screens.c ; mres_f : appelé par cer.c)
; u16 __fastcall__ slot_io_f(u16 wr) : match du joueur c_me, wr 1 rangé
; dans son emplacement, 0 repris (puis le numéro du set : les sets joués)
_slot_io_f:
        sta tmp1
        ldx _c_me
        lda sl_lo,x
        sta ptr2
        lda sl_hi,x
        sta ptr2+1
        ldx #0
@part:  lda sl_tab,x
        sta ptr1
        lda sl_tab+1,x
        sta ptr1+1
        lda sl_tab+2,x
        sta tmp2
        stx tmp3
        ldy #0
@b:     lda tmp1
        beq @rd
        lda (ptr1),y
        sta (ptr2),y
        jmp @nx
@rd:    lda (ptr2),y
        sta (ptr1),y
@nx:    iny
        cpy tmp2
        bne @b
        tya                             ; ptr2 += n
        clc
        adc ptr2
        sta ptr2
        bcc :+
        inc ptr2+1
:       ldx tmp3
        inx
        inx
        inx
        cpx #SL_TAB_LEN
        bne @part
        lda _sc_sets
        clc
        adc _sc_sets+1
        sta _sc_set_no
        rts

; u8 susp_mine(void) : non nul si le match du joueur c_me est suspendu
_susp_mine:
        ldx _c_me
        lda bit_k,x
        and C_SUSP
        ldx #0
        rts

; void susp_page(void) : page du prochain match (screens.c, rendu coupé) :
; match suspendu du joueur c_me, « MATCH EN COURS : 1-0 » rangée 17
sp_txt: .byte "MATCH EN COURS : ", 0
_susp_page:
        ldx _c_me
        lda bit_k,x
        and C_SUSP
        beq @r
        lda sl_lo,x
        sta ptr2
        lda sl_hi,x
        sta ptr2+1
        lda #3
        jsr pusha
        lda #17
        jsr pusha
        lda #<sp_txt
        ldx #>sp_txt
        jsr _txt_at                     ; (l'adresse vidéo suit le texte)
        ldy #0
        lda (ptr2),y                    ; (sc_sets en tête de l'emplacement)
        ora #'0'
        sta $2007
        lda #'-'
        sta $2007
        iny
        lda (ptr2),y
        ora #'0'
        sta $2007
@r:     rts

; ---------------------------------------------------------------------------
.segment "BANK29"
bit_k29: .byte 1, 2, 4, 8
; u16 __fastcall__ mres_f(u16) : début du match (cer_entry, après
; match_start) : reprise du match sauvegardé (career.c, mresume 1) ou du
; match de compétition suspendu (mresume 2) ; 1 si repris (ni entrée des
; joueurs ni tirage au sort)
_mres_f:
        lda _mresume
        cmp #2
        bne @sav
        lda #0
        sta _mresume
        lda _last_mode
        cmp #MODE_COMP
        bne @zero
        ldx _c_me
        lda bit_k29,x
        and C_SUSP
        beq @zero
        eor C_SUSP                      ; (bit effacé : repris une fois)
        sta C_SUSP
        lda #1                          ; slot_io_f(0), banque 1
        jsr pusha
        lda #<_slot_io_f
        ldx #>_slot_io_f
        jsr pushax
        lda #0
        tax
        jsr _far_call
        lda #BANK_CAR
        jsr pusha
        lda #<_msave_tail
        ldx #>_msave_tail
        jsr _bank_call
        lda #1
        ldx #0
        rts
@sav:   lda #BANK_CAR
        jsr pusha
        lda #<_msave_restore
        ldx #>_msave_restore
        jsr _bank_call
        lda _mresume
        bne @zero
        lda _pod_buf
        cmp #'M'
        bne @zero
        lda #1
        ldx #0
        rts
@zero:  lda #0
        tax
        rts


; ---------------------------------------------------------------------------
.segment "BANK20"
bit_k20: .byte 1, 2, 4, 8
; void susp_go(void) : fin du set, match rangé (slot_io_f, banque 1) et
; suspendu, le tour passe au joueur suivant (comp_susp, banque 5)
_susp_go:
        lda #1
        jsr pusha
        lda #<_slot_io_f
        ldx #>_slot_io_f
        jsr pushax
        lda #1
        ldx #0
        jsr _far_call
        ldx _c_me
        lda bit_k20,x
        ora C_SUSP
        sta C_SUSP
        lda #5
        jsr pusha
        lda #<_comp_susp
        ldx #>_comp_susp
        jsr pushax
        lda #1
        ldx #0
        jmp _far_call

; ---------------------------------------------------------------------------
.segment "BANK25"
; void man_deco(void) : (3.84) habillage du mode d'emploi (manual.c, banque 4
; pleine) : police et ornements, titre doré « MODE D'EMPLOI », filet du bas
; rangée 24, attributs des écrans de texte (menuart.c, banque 8)
md_txt: .byte "MODE D'EMPLOI", 0
_man_deco:
        ldx #13
@c:     lda md_txt,x
        sta _deco_str,x
        dex
        bpl @c
; void deco_go(void) : (3.85) même habillage, titre déjà dans deco_str
_deco_go:
        lda #0
        sta _deco_kind
        lda #24
        sta _deco_row
        lda #<_menu_deco_begin
        ldx #>_menu_deco_begin
        jsr md_call
        lda #<_deco_title
        ldx #>_deco_title
        jsr md_call
        lda #<_deco_frame
        ldx #>_deco_frame
md_call:
        pha
        txa
        pha
        lda #8                          ; (BANK_PODIUM)
        jsr pusha
        pla
        tax
        pla
        jmp _bank_call

; ---------------------------------------------------------------------------
.segment "BANK4"
; void __fastcall__ man_text(u8 page) : (3.85) les 18 lignes de la page du
; mode d'emploi, colonnes 2 à 19 depuis la rangée 5, rendu coupé ; texte codé
; sur 6 bits (tools/gen_mantext.py) : 0 fin de ligne, sinon mt_chr
.include "assets_mantext.inc"
_man_text:
        asl a
        tax
        lda mt_pg,x
        sta ptr2
        lda mt_pg+1,x
        sta ptr2+1
        lda #0
        sta tmp3                        ; bits restants dans tmp2
        lda #$A2                        ; NTADR(2, 5)
        sta tmp1
        lda #$20
        sta ptr1+1
        ldx #18                         ; (lignes)
@row:   bit $2002
        lda ptr1+1
        sta $2006
        lda tmp1
        sta $2006
@ch:    lda #0
        sta tmp4
        ldy #6
@bit:   lda tmp3
        bne @have
        sty ptr1                        ; (y : bits du code en cours)
        ldy #0
        lda (ptr2),y
        sta tmp2
        inc ptr2
        bne :+
        inc ptr2+1
:       ldy ptr1
        lda #8
        sta tmp3
@have:  asl tmp2
        rol tmp4
        dec tmp3
        dey
        bne @bit
        ldy tmp4
        beq @eol
        lda mt_chr,y
        sta $2007
        bne @ch                         ; (toujours : caractère non nul)
@eol:   lda tmp1                        ; ligne suivante : + 32
        clc
        adc #32
        sta tmp1
        bcc :+
        inc ptr1+1
:       dex
        bne @row
        rts

; void opt_reset(void) : (3.85) SELECT dans les réglages : valeurs par défaut
; (les mêmes que l'initialisation de opt_val, screens.c)
opt_def: .byte 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 2, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1
_opt_reset:
        ldx #26
@l:     lda opt_def,x
        sta _opt_val,x
        dex
        bpl @l
        rts

; ---------------------------------------------------------------------------
; (3.85) banque 4 : fin de compétition, fin d'exercice, joueur suivant
CFG_DBL = 1
CFG_CHR = 6
CFG_EX  = 21
SV_BTR  = 32                            ; (SaveData.best_train)
EX_PLACE = 9

.macro TXT xx, yy, str
        lda #xx
        jsr pusha
        lda #yy
        jsr pusha
        lda #<(str)
        ldx #>(str)
        jsr _txt_at
.endmacro

; nom du côté A (0/1) du dernier match dans comp_l1 (partenaire en double)
tl_side:
        pha
        tax
        lda _cfg+CFG_CHR,x
        jsr pusha
        pla
        tax
        lda #$FF
        ldy _cfg+CFG_DBL
        beq :+
        lda _cfg+CFG_CHR+2,x
:       jsr pusha
        lda #<_comp_l1
        ldx #>_comp_l1
        jmp _team_label

s_bat:  .byte "BATTU PAR :", 0
s_sco:  .byte "SCORE :", 0
; void last_match(void) : « BATTU PAR : IVAN » rangée 8, « SCORE : 6-4 7-5 »
; (sets du vainqueur d'abord) rangée 9
_last_match:
        TXT 5, 8, s_bat
        lda _sc_winner
        jsr tl_side
        TXT 17, 8, _comp_l1
        TXT 5, 9, s_sco
        lda _sc_sets
        clc
        adc _sc_sets+1
        cmp #6
        bcc :+
        lda #5
:       asl a
        sta tmp1                        ; (2 x sets joués)
        ldx #0
        ldy #0
@l:     cpx tmp1
        bcs @e
        stx tmp2
        txa
        ora _sc_winner
        tax
        lda _sc_hist,x
        ora #'0'
        sta _comp_l1,y
        iny
        lda #'-'
        sta _comp_l1,y
        iny
        txa
        eor #1
        tax
        lda _sc_hist,x
        ora #'0'
        sta _comp_l1,y
        iny
        lda #' '
        sta _comp_l1,y
        iny
        ldx tmp2
        inx
        inx
        bne @l
@e:     lda #0
        sta _comp_l1,y
        TXT 13, 9, _comp_l1
        rts

rl_get:                                 ; A = record de l'exercice (X gardé)
        ldy _cfg+CFG_EX
        cpy #EX_PLACE
        bne :+
        lda _sw_rec+10
        rts
:       lda _sv+SV_BTR,y
        rts
s_rec:  .byte "RECORD :", 0
s_new:  .byte "NOUVEAU RECORD !", 0
; u16 __fastcall__ rec_line(u16 a) : a & $100, le record actuel ; sinon la
; ligne RECORD et « NOUVEAU RECORD ! » s'il dépasse a (record d'avant)
_rec_line:
        pha                             ; (record d'avant)
        jsr rl_get
        cpx #0
        beq @draw
        tay
        pla
        tya
        ldx #0
        rts
@draw:  pha                             ; (record actuel)
        TXT 6, 14, s_rec
        lda #<_comp_l1
        ldx #>_comp_l1
        jsr pushax
        pla
        pha
        jsr _num2
        lda #0
        sta _comp_l1+2
        TXT 24, 14, _comp_l1
        pla
        tsx
        cmp $0101,x                     ; (record d'avant)
        beq @no
        bcc @no
        pla
        lda #$40
        sta _txt_off
        TXT 8, 19, s_new
        lda #0
        sta _txt_off
        lda #7
        jmp _sfx_crowd
@no:    pla
        rts

fc5:                                    ; far_call(5, A/X, 0)
        pha
        txa
        pha
        lda #5
        jsr pusha
        pla
        tax
        pla
        jsr pushax
        lda #0
        tax
        jmp _far_call
tl_ent:                                 ; nom de l'inscrit A (c_pl, c_pl2) dans comp_l1
        pha
        tax
        lda _c_pl,x
        jsr pusha
        pla
        tax
        lda _c_pl2,x
        jsr pusha
        lda #<_comp_l1
        ldx #>_comp_l1
        jmp _team_label
s_jou:  .byte "JOUEUR 1", 0
s_ton:  .byte "TON MATCH :", 0
s_ctr:  .byte "CONTRE", 0
s_1st:  .byte "PREMIER SET", 0
s_go:   .byte "UN BOUTON : C'EST PARTI !", 0
; void hand_screen(void) : compétition à plusieurs, la main passe à la fin
; d'un set : « JOUEUR 2 », sa manette, son match et où il en est (rendu coupé)
_hand_screen:
        ldx #8
:       lda s_jou,x
        sta _deco_str,x
        dex
        bpl :-
        lda _c_me
        clc
        adc #'1'
        sta _deco_str+7
        lda #25
        jsr pusha
        lda #<_deco_go
        ldx #>_deco_go
        jsr _bank_call
        lda #5
        jsr pusha
        lda #<_comp_who
        ldx #>_comp_who
        jsr pushax
        lda #6
        ldx #0
        jsr _far_call
        TXT 3, 10, s_ton
        lda #<_comp_me
        ldx #>_comp_me
        jsr fc5
        jsr tl_ent
        lda #$40
        sta _txt_off
        TXT 3, 12, _comp_l1
        lda #0
        sta _txt_off
        TXT 9, 12, s_ctr
        lda #<_comp_opponent
        ldx #>_comp_opponent
        jsr fc5
        jsr tl_ent
        TXT 16, 12, _comp_l1
        lda #1
        jsr pusha
        lda #<_susp_mine
        ldx #>_susp_mine
        jsr pushax
        lda #0
        tax
        jsr _far_call
        and #$FF
        beq @first
        lda #1
        jsr pusha
        lda #<_susp_page
        ldx #>_susp_page
        jsr _bank_call
        jmp @foot
@first: TXT 3, 17, s_1st
@foot:  TXT 3, 25, s_go
        rts
