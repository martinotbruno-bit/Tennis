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

.export _comp_susp, _slot_io_f, _mres_f, _susp_mine, _susp_go, _susp_page, _man_deco, _opt_reset, _man_text, _deco_go, _last_match, _rec_line, _hand_screen, _rle_far, _pause_tick
.import _hl_mode, _paused, _band_vis, _bb, _band_pg, _band_text, _vbuf_raw, _cband_on, _split_stop, _oam_buf
.importzp _hl_flags, _mp_t, _vram_len
.import _bank_read, _vram_buf, _vbuf_reset
.importzp _tz_bank, ptr3, ptr4
.import _sc_winner, _cfg, _team_label, _comp_l1, _txt_off, _num2, _sfx_crowd, _sw_rec, _sv
.import _comp_who, _comp_me, _comp_opponent, _c_pl, _c_pl2
.import _opt_val
.import _deco_str, _deco_kind, _deco_row, _menu_deco_begin, _deco_title, _deco_frame
.import _comp_switch, _c_stage, _pod_buf, _mresume, _last_mode, _scen_apply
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
.segment "BANK3"                 ; (3.95 : banque 3, la 29 est pleine)
bit_k29: .byte 1, 2, 4, 8
; u16 __fastcall__ mres_f(u16) : début du match (cer_entry, après
; match_start) : reprise du match sauvegardé (career.c, mresume 1) ou du
; match de compétition suspendu (mresume 2) ; 1 si repris (ni entrée des
; joueurs ni tirage au sort)
_mres_f:
        lda _mresume
        cmp #3                          ; (3.88) scénario : son score de départ (scen.c, banque 14)
        bne @n3
        lda #0
        sta _mresume
        lda #14
        jsr pusha
        lda #<_scen_apply
        ldx #>_scen_apply
        jsr _bank_call
        lda #1
        ldx #0
        rts
@n3:    cmp #2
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
.segment "BANK9"
; void man_deco(void) : (3.84) habillage du mode d'emploi (manual.c, banque 4
; pleine ; banque 9 depuis la 3.94b, avant 25) : police et ornements, titre doré « MODE D'EMPLOI », filet du bas
; rangée 24, attributs des écrans de texte (menuart.c, banque 8)
md_txt: .byte "MODE D'EMPLOI", 0
_man_deco:
        ldx #13
@c:     lda md_txt,x
        sta _deco_str,x
        dex
        bpl @c
        lda #24 | $80                   ; (3.95 : sans filet sous le titre, la page commence en rangée 4)
        bne md_go
; void deco_go(void) : (3.85) même habillage, titre déjà dans deco_str
_deco_go:
        lda #24
md_go:  sta _deco_row
        lda #0
        sta _deco_kind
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
        lda #9                          ; (3.94b : banque 9)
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

; ---------------------------------------------------------------------------
; (3.86) u16 __fastcall__ rle_far(const u8 *src) : décompression RLE vers le
; PPU (format de l'ancien vram_unrle : marqueur, puis octets ; M,v,n : v
; répété n fois ; M,x,0 : fin), données dans la banque tz_bank, lues par blocs
; de 64 octets dans vram_buf (rendu coupé ; vidé à la fin). Pour les courts,
; restés en RLE parce que la pluie les relit (rain2.c, rain4.c).
.segment "BANK25"
_rle_far:
        sta ptr3
        stx ptr3+1
        lda #64
        sta tmp3                        ; (tampon vide)
        jsr rf_get
        sta tmp4                        ; marqueur
@loop:  jsr rf_get
        cmp tmp4
        beq @run
        sta $2007
        jmp @loop
@run:   jsr rf_get
        sta ptr4                        ; valeur
        jsr rf_get                      ; compte
        beq @end
        tax
        lda ptr4
@rep:   sta $2007
        dex
        bne @rep
        beq @loop
@end:   jmp _vbuf_reset
rf_get: ldy tmp3
        cpy #64
        bne @ok
        lda _tz_bank
        jsr pusha
        lda #<_vram_buf
        ldx #>_vram_buf
        jsr pushax
        lda ptr3
        ldx ptr3+1
        jsr pushax
        lda #64
        ldx #0
        jsr _bank_read
        lda ptr3
        clc
        adc #64
        sta ptr3
        bcc :+
        inc ptr3+1
:       ldy #0
@ok:    iny
        sty tmp3
        lda _vram_buf-1,y               ; (indicateurs : l'octet lu)
        rts

; ---------------------------------------------------------------------------
; (3.86) void pause_tick(void) : bandeau de la pause (match), rangées 12 à 17
; de l'écran 1, construit une rangée par trame ; puis (3.86) ses pages
; défilent toutes les 3 s : le score, puis les statistiques du match
; (premières balles, aces, coups gagnants, fautes, service le plus rapide,
; vitesses). Avant : en C dans highlight.c (653 octets).
.segment "WBSS"
pz_pg:  .res 1                          ; page affichée pendant la pause
pz_r:   .res 1                          ; rangée du bandeau en cours (band_text écrase tmp3)
.segment "BANK15"
PZ_ROW  = $2400 + 12 * 32
T_RULE  = $FF
pz_ret: rts
_pause_tick:
        lda _cfg                        ; (mode : GM_MATCH = 0)
        ora _hl_mode
        bne pz_ret
        lda _paused
        bne :+
        jmp pz_off
:
        lda _hl_flags
        lsr a
        bcs @on
        lda _hl_flags                   ; début de la pause
        ora #1
        sta _hl_flags
        lda #0
        sta _band_vis
        sta pz_pg
        jsr _split_stop
        lda #1
        sta _mp_t
@on:    lda _mp_t
        cmp #8
        bcc @row
        inc _mp_t                       ; bandeau complet : page suivante toutes les 192 trames
        lda _mp_t
        cmp #200
        beq :+
        jmp pz_oam
:
        lda #3                          ; (rangées 2 à 6 réécrites)
        sta _mp_t
        ldx pz_pg
        cpx #8
        beq @p0
        inx
        cpx #5
        beq @p6
        cpx #7
        bne @pg
        inx                             ; (7 : tirage au sort, sautée)
        bne @pg
@p6:    inx
        bne @pg
@p0:    ldx #0
@pg:    stx pz_pg
        jmp pz_oam
@row:   lda _vram_len                   ; (budget du VBlank : 44 octets)
        cmp #96 - 44 + 1
        bcs pz_ret
        ldx _mp_t
        dex
        stx pz_r
        lda #0
        cpx #1
        beq :+
        cpx #4
        bne :++
:       lda #T_RULE
:       ldy #15
:       sta _bb,y
        dey
        bpl :-
        cpx #2
        beq @txt
        cpx #3
        beq @txt
        cpx #6
        beq @att
        lda _bb                         ; filets et rangées vides (coins vides)
        sta _bb+16
        lda #0
        sta _bb
        lda #0
        ldy #16
        jsr pz_raw
        lda _bb+16
        sta _bb
        lda #0
        sta _bb+15
        lda #16
        ldy #16
        jsr pz_raw
        jmp @next
@att:   lda #$55                        ; attributs (palette 1)
        ldy #15
:       sta _bb,y
        dey
        bpl :-
        lda #<($2400 + $3C0 + 24)
        ldx #>($2400 + $3C0 + 24)
        jsr pushax
        lda #16
        jsr pz_raw2
        jmp @next
@txt:   lda _band_pg                    ; page de la pause
        pha
        lda pz_pg
        sta _band_pg
        txa
        sec
        sbc #2
        jsr _band_text
        pla
        sta _band_pg
        lda #2
        ldy #28
        jsr pz_raw
        lda #0
        sta _bb
        sta _bb+1
        lda #0
        ldy #2
        jsr pz_raw
        lda #30
        ldy #2
        jsr pz_raw
@next:  inc _mp_t
        lda _mp_t
        cmp #8
        bne pz_oam
        lda #47
        jsr _cband_on
pz_oam: ldx #0                          ; sprites cachés derrière le bandeau
@o:     lda _oam_buf,x
        cmp #12 * 8 - 8
        bcc :+
        cmp #18 * 8
        bcs :+
        lda #$FF
        sta _oam_buf,x
:       inx
        inx
        inx
        inx
        bne @o
pz_rts: rts
pz_off: lda _hl_flags
        lsr a
        bcc pz_rts
        lda _hl_flags
        and #$FE
        sta _hl_flags
        jsr _split_stop
        lda #0
        sta _mp_t
        rts
; vbuf_raw(PZ_ROW + 32 r + A, bb, Y)
pz_raw: sty tmp4
        clc
        adc #<PZ_ROW
        sta ptr3
        lda #>PZ_ROW
        adc #0
        sta ptr3+1
        lda pz_r                        ; + 32 r
        asl a
        asl a
        asl a
        asl a
        asl a
        adc ptr3                        ; (C = 0 : r < 8)
        ldx ptr3+1
        bcc :+
        inx
:       jsr pushax
        lda tmp4
pz_raw2:
        pha
        lda #<_bb
        ldx #>_bb
        jsr pushax
        pla
        jmp _vbuf_raw
