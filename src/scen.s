; Royal Martinot — (3.88) mode SCÉNARIOS : 16 situations de match imposées
; (adversaire, lieu, surface, temps, format et score de départ), à jouer au
; niveau choisi ; une victoire rapporte des étoiles selon le niveau
; (FACILE ou NORMAL : 1, EXPERT : 2, CHAMPION : 3) et ouvre le scénario
; suivant. Étoiles gardées dans la cartouche : 2 bits par scénario dans les
; seuls octets libres de la zone sauvegardée (scn_a, scn_b), contrôle dans
; scn_c (cfg/mmc3.cfg). En assembleur : en C, le double de place.
; Banque 14 ; appelé par far_call depuis screens.c, scen_apply par mres_f
; (susp.s, mresume 3).

.export _scen_build, _scen_tick, _scen_cfg, _scen_apply, _scen_done
.export _scn_on, _scn_cur, _scn_lvl
.importzp ptr1, ptr2, _frame_cnt
.import _comp_l1, _comp_l2, _txt_at, _vbuf_text, _spr_begin, _spr_end, _spr1
.import _sfx_menu_move, _sfx_menu_no, _bank_call, _set_msg, _msave_tail, pusha, pushax
.import _char_name, _env_name, _surf_name, _ball_base, _cfg
.import _sc_hist, _sc_sets, _sc_games, _sc_points, _sc_set_no, _sc_tiebreak
.import _sc_server, _sc_swap, _sc_set_first_server, _sc_over, _sc_winner
.import _ump_side, _ump_pend

PAD_A     = $80
PAD_B     = $40
PAD_START = $10
PAD_UP    = $08
PAD_DOWN  = $04
PAD_LEFT  = $02
PAD_RIGHT = $01
NSCN      = 16
BANK_CAR  = 19
; MatchCfg (game.h)
CF_DOUBLES = 1
CF_CHR1    = 7
CF_LEVEL1  = 11
CF_SURF    = 14
CF_COND    = 15
CF_STW     = 16
CF_GPS     = 17
CF_ENV     = 18

; variables de travail : comp_l2 (libellés des compétitions, libre ici)
SBN = _comp_l2 + 0              ; position dans comp_l1
SFL = _comp_l2 + 1              ; 0, ou la seule rangée à écrire pendant l'affichage (vbuf_text)
SK  = _comp_l2 + 2              ; ligne de la liste
LK  = _comp_l2 + 3              ; scénario de la ligne
LS  = _comp_l2 + 4              ; ses étoiles
PAD = _comp_l2 + 5
TC  = _comp_l2 + 6
G   = _comp_l2 + 7              ; jeux par set
V   = _comp_l2 + 8
TT  = _comp_l2 + 9              ; jeux joués (changements de côté)
M   = _comp_l2 + 10
DR  = _comp_l2 + 11             ; lignes des détails à redessiner (une par trame)

.segment "SAVESC"
scn_a:  .res 3
.segment "SAVESC2"
scn_b:  .res 1
.segment "SAVESC3"
scn_c:  .res 1
.segment "WBSS"
_scn_on:  .res 1                ; 1 : le match en cours est un scénario
_scn_cur: .res 1                ; scénario choisi (0-15)
_scn_lvl: .res 1                ; niveau de l'adversaire (0-3)

.segment "BANK14"
; adversaire, surface, lieu, temps ; sets gagnants (+ $10 : sets de 4 jeux) ;
; sets (vous * 16 + lui) ; jeux (idem) ; points 0-3 (idem, + $80 : il sert)
so_opp: .byte  2, 10,  8,  3,  6,  7,  4,  9, 12, 16,  5, 13, 11, 14, 19,  1
so_srf: .byte  2,  1,  0,  0,  2,  1,  4,  5,  0,  2,  0,  3,  2,  2,  1,  2
so_env: .byte  1,  0,  0,  1,  0,  0,  6,  2,  5,  4,  6,  2,  0,  7,  1,  0
so_cnd: .byte  0,  0,  0,  2,  1,  0,  0,  0,  1,  0,  3,  0,  0,  0,  0,  1
so_fmt: .byte  1,  1,  2,  1,  1,  2,  1,  1,  2,  1,  1,$12,  3,  1,$12,  3
so_set: .byte $00,$00,$01,$00,$00,$11,$00,$00,$01,$00,$00,$01,$02,$00,$11,$22
so_gam: .byte $44,$45,$03,$24,$55,$54,$35,$45,$45,$03,$25,$13,$23,$35,$13,$45
so_pts: .byte $A3,$13,$00,$80,$02,$00,$80,$A2,$23,$00,$00,$80,$00,$12,$80,$22
sh4:    .byte 1, 4, 16, 64
; textes, à la suite, retrouvés par leur numéro (nth) : pas de table de
; pointeurs ; ceux des détails d'abord (redessinés pendant l'affichage :
; recherche courte), les noms à la fin
TX:
T_CON = 0
        .byte "CONTRE ", 0, ", ", 0, "SETS ", 0, "  JEUX ", 0, "  ", 0
T_SRV = 5
        .byte "SERVICE : ", 0, "VOUS", 0, "ADVERSAIRE", 0
T_NIV = 8
        .byte "NIVEAU : < ", 0, " >", 0, "--- ?", 0
T_PTS = 11
        .byte "0", 0, "15", 0, "30", 0, "40", 0
T_FMT = 15                      ; (sets gagnants - 1 ; + 3 : sets de 4 jeux)
        .byte ", 1 SET", 0, ", 3 SETS", 0, ", 5 SETS", 0, ", SETS DE 4 JEUX", 0
T_LVL = 19
        .byte "FACILE  ", 0, "NORMAL  ", 0, "EXPERT  ", 0, "CHAMPION", 0
T_KEY = 23
        .byte "A : JOUER   B : RETOUR     ", 0, "A VOUS !", 0
T_NAM = 25
        .byte "BALLE DE BREAK", 0, "SAUVER LE SET", 0, "LA REMONTADA", 0
        .byte "SOUS LA PLUIE", 0, "NOCTURNE", 0, "POUR LE TITRE", 0
        .byte "SABLE CHAUD", 0, "SUR LA GLACE", 0, "BALLE DE MATCH", 0
        .byte "COURT MARGAUX", 0, "FEUILLES D'OR", 0, "MATCH EXPRESS", 0
        .byte "TOUT A REFAIRE", 0, "CHEZ LES RATS", 0, "PAPI RESISTE", 0
        .byte "GRANDE FINALE", 0

; ---------------------------------------------------------------------------
; étoiles
scn_sum:                        ; A = contrôle attendu
        lda scn_a
        eor scn_a+1
        eor scn_a+2
        eor scn_b
        clc
        adc #$5C
        rts
scn_check:                      ; sauvegarde abîmée : étoiles à zéro
        jsr scn_sum
        cmp scn_c
        beq @r
        lda #0
        sta scn_a
        sta scn_a+1
        sta scn_a+2
        sta scn_b
        jsr scn_sum
        sta scn_c
@r:     rts
scn_get:                        ; A = scénario -> A = étoiles (0-3), Z
        tax
        cmp #12
        lda scn_b
        bcs @s
        txa
        lsr a
        lsr a
        tay
        lda scn_a,y
@s:     pha
        txa
        and #3
        tay
        pla
@l:     dey
        bmi @e
        lsr a
        lsr a
        bpl @l
@e:     and #3
        rts

; ---------------------------------------------------------------------------
; texte dans comp_l1
nth:                            ; ptr1 = texte n° Y de TX
        lda #<TX
        sta ptr1
        lda #>TX
        sta ptr1+1
        iny
@n:     dey
        beq @r
@z:     ldx #0
        lda (ptr1,x)
        inc ptr1
        bne :+
        inc ptr1+1
:       tax
        bne @z
        beq @n
@r:     rts
sb_put: ldy SBN
        sta _comp_l1,y
        inc SBN
        rts
sb_tx:  jsr nth                 ; texte n° Y de TX
sb_cp:  ldy #0
        lda (ptr1),y
        beq @e
        jsr sb_put
        inc ptr1
        bne sb_cp
        inc ptr1+1
        bne sb_cp
@e:     rts
sb_ext:                         ; texte n° Y de la table de pointeurs A/X
        sta ptr2
        stx ptr2+1
        tya
        asl a
        tay
        lda (ptr2),y
        sta ptr1
        iny
        lda (ptr2),y
        sta ptr1+1
        jsr sb_cp
        ldy SBN                 ; (noms complétés d'espaces : retirés)
:       lda _comp_l1-1,y
        cmp #' '
        bne :+
        dey
        bne :-
:       sty SBN
        rts
sb_dig:                         ; nombre A (0-19)
        cmp #10
        bcc :+
        sbc #10
        pha
        lda #'1'
        jsr sb_put
        pla
:       ora #'0'
        jmp sb_put
sb_pair:                        ; « a-b » (quartets de A)
        pha
        lsr a
        lsr a
        lsr a
        lsr a
        jsr sb_dig
        jsr sb_dash
        pla
        and #15
        jmp sb_dig
sb_dash:
        lda #'-'
        jmp sb_put
sb_out:                         ; complète à 28, écrit en rangée A (colonne 2)
        tax
        ldy SBN
        lda #' '
:       cpy #28
        bcs :+
        sta _comp_l1,y
        iny
        bne :-
:       lda #0
        sta _comp_l1+28
        sta SBN
        lda SFL                 ; (écran allumé : une rangée par trame, 96 octets au plus)
        beq @go
        cpx SFL
        bne @r
@go:    lda #2
        jsr pusha               ; (garde X)
        txa
        jsr pusha
        lda #<_comp_l1
        ldx #>_comp_l1
        ldy SFL
        beq @t
        jsr pushax
        lda #28
        jmp _vbuf_text
@t:     jmp _txt_at
@r:     rts
rowt:   .byte 25, 23, 22, 21, 20

; ligne de la liste du scénario A (rangée 4 + A)
scn_line:
        sta LK
        clc
        adc #1
        cmp #10
        bcs :+
        pha
        lda #'0'
        jsr sb_put
        pla
:       jsr sb_dig
        lda #' '
        jsr sb_put
        lda LK                  ; fermé : le précédent n'est pas gagné
        beq @open
        sec
        sbc #1
        jsr scn_get
        bne @open
        ldy #T_NIV+2
        jsr sb_tx
        jmp @out
@open:  lda LK
        jsr scn_get
        sta LS
        ldx #0
@st:    lda #'*'
        cpx LS
        bcc :+
        lda #'-'
:       jsr sb_put             ; (garde X)
        inx
        cpx #3
        bne @st
        lda #' '
        jsr sb_put
        lda LK
        clc
        adc #T_NAM
        tay
        jsr sb_tx
@out:   lda LK
        clc
        adc #4
        jmp sb_out

; détails du scénario choisi (rangées 20 à 23) et niveau (rangée 25)
scn_details:
        ldy #T_CON
        jsr sb_tx
        ldy _scn_cur
        lda so_opp,y
        tay
        lda #<_char_name
        ldx #>_char_name
        jsr sb_ext
        ldy #T_CON+1
        jsr sb_tx
        ldy _scn_cur
        lda so_env,y
        tay
        lda #<_env_name
        ldx #>_env_name
        jsr sb_ext
        lda #20
        jsr sb_out
        ldy _scn_cur
        lda so_srf,y
        tay
        lda #<_surf_name
        ldx #>_surf_name
        jsr sb_ext
        ldy _scn_cur
        lda so_fmt,y
        cmp #$10                ; (sets de 4 jeux : texte 27)
        bcc :+
        lda #3                  ; (C = 1)
:       adc #T_FMT - 1
        tay
        jsr sb_tx
        lda #21
        jsr sb_out
        ldy #T_CON+2
        jsr sb_tx
        ldy _scn_cur
        lda so_set,y
        jsr sb_pair
        ldy #T_CON+3
        jsr sb_tx
        ldy _scn_cur
        lda so_gam,y
        jsr sb_pair
        ldy #T_CON+4
        jsr sb_tx
        ldy _scn_cur
        lda so_pts,y
        lsr a
        lsr a
        lsr a
        lsr a
        and #3
        clc
        adc #T_PTS
        tay
        jsr sb_tx
        jsr sb_dash
        ldy _scn_cur
        lda so_pts,y
        and #3
        clc
        adc #T_PTS
        tay
        jsr sb_tx
        lda #22
        jsr sb_out
        ldy #T_SRV
        jsr sb_tx
        ldy _scn_cur
        lda so_pts,y
        asl a
        lda #0
        adc #T_SRV+1            ; (VOUS, ou ADVERSAIRE si le bit 7)
        tay
        jsr sb_tx
        lda #23
        jsr sb_out
        ldy #T_NIV
        jsr sb_tx
        lda _scn_lvl
        clc
        adc #T_LVL
        tay
        jsr sb_tx
        ldy #T_NIV+1
        jsr sb_tx
        lda #25
        jmp sb_out

; ---------------------------------------------------------------------------
; u8 __fastcall__ scen_build(u8) : page des scénarios (écran coupé,
; habillage posé par screens.c)
_scen_build:
        jsr scn_check
        lda _scn_cur
        and #NSCN - 1
        sta _scn_cur
        lda _scn_lvl
        and #3
        sta _scn_lvl
        lda #0
        sta SFL
        sta SBN
        sta SK
        sta DR
@l:     lda SK
        jsr scn_line
        inc SK
        lda SK
        cmp #NSCN
        bne @l
        jsr scn_details
        lda #3
        jsr pusha
        lda #27
        jsr pusha
        ldy #T_KEY
        jsr nth
        lda ptr1
        ldx ptr1+1
        jsr _txt_at
ret0:   lda #0
        tax
        rts

; u8 __fastcall__ scen_tick(u8 pad) : 1 retour au titre, 2 jouer, 0 sinon
_scen_tick:
        sta PAD
        and #PAD_B
        beq :+
        lda #1
        ldx #0
        rts
:       lda PAD
        and #PAD_A | PAD_START
        beq @mv
        lda _scn_cur
        beq @go
        sec
        sbc #1
        jsr scn_get
        bne @go
        jsr _sfx_menu_no        ; (fermé ; 3.94e : son « impossible »)
        jmp @mv
@go:    lda #2
        ldx #0
        rts
@mv:    ldx _scn_cur
        lda PAD
        lsr a                   ; (droite)
        bcc :+
        inc _scn_lvl
:       lsr a                   ; (gauche)
        bcc :+
        dec _scn_lvl
:       lsr a                   ; (bas)
        bcc :+
        inx
:       lsr a                   ; (haut)
        bcc :+
        dex
:       txa
        and #NSCN - 1
        sta _scn_cur
        lda _scn_lvl
        and #3
        sta _scn_lvl
        lda PAD
        and #PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT
        beq @upd
        lda #5
        sta DR
        jsr _sfx_menu_move
@upd:   ldy DR
        beq @spr
        lda rowt-1,y
        sta SFL
        lda #0
        sta SBN
        jsr scn_details
        dec DR
@spr:   jsr _spr_begin          ; balle qui sautille devant la ligne choisie
        lda #8
        jsr pusha
        lda _scn_cur
        asl a
        asl a
        asl a
        adc #4 * 8 - 1          ; (C = 0)
        sta TC
        lda _frame_cnt
        lsr a
        lsr a
        lsr a
        lsr a                   ; (C = bit 3)
        lda TC
        sbc #0
        jsr pusha
        lda _ball_base
        clc
        adc #8
        jsr pusha
        lda #2
        jsr _spr1
        jsr _spr_end
        jmp ret0

; u8 __fastcall__ scen_cfg(u8) : réglages du match (après setup_cfg(MODE_1P))
_scen_cfg:
        ldy _scn_cur
        lda so_opp,y
        cmp _cfg+CF_CHR1-1      ; (vous jouez ce personnage : un autre)
        bne :+
        adc #0                  ; (C = 1 : + 1)
        and #15
:       sta _cfg+CF_CHR1
        lda _scn_lvl
        sta _cfg+CF_LEVEL1
        lda so_srf,y
        sta _cfg+CF_SURF
        lda so_env,y
        sta _cfg+CF_ENV
        lda so_cnd,y
        sta _cfg+CF_COND
        lda #0
        sta _cfg+CF_DOUBLES
        lda so_fmt,y
        and #15
        sta _cfg+CF_STW
        lda so_fmt,y
        and #$10                ; (sets de 4 jeux, sinon 6)
        lsr a
        lsr a
        lsr a
        eor #6
        sta _cfg+CF_GPS
        lda #1
        sta _scn_on
        jmp ret0

; void scen_apply(void) : début du match (mres_f, susp.s) : score du
; scénario ; sets déjà joués : les vôtres d'abord, 6-4 (ou 4-2)
_scen_apply:
        lda _cfg+CF_GPS
        sta G
        sec
        sbc #2
        sta V
        ldy _scn_cur
        lda so_set,y
        lsr a
        lsr a
        lsr a
        lsr a
        sta _sc_sets
        lda so_set,y
        and #15
        sta _sc_sets+1
        clc
        adc _sc_sets
        sta _sc_set_no
        lda #0
        sta TT
        tay
        tax
@set:   cpx _sc_set_no
        bcs @sd
        lda G
        cpx _sc_sets
        bcc :+
        lda V
:       sta _sc_hist,y
        eor G
        eor V                   ; (l'autre)
        sta _sc_hist+1,y
        lda TT
        clc
        adc G
        adc V
        sta TT
        iny
        iny
        inx
        bne @set
@sd:    ldy _scn_cur
        lda so_gam,y
        lsr a
        lsr a
        lsr a
        lsr a
        sta _sc_games
        lda so_gam,y
        and #15
        sta _sc_games+1
        lda so_pts,y
        lsr a
        lsr a
        lsr a
        lsr a
        and #3
        sta _sc_points
        lda so_pts,y
        and #3
        sta _sc_points+1
        lda #0
        sta _sc_tiebreak
        lda so_pts,y
        asl a
        lda #0
        rol a
        sta _sc_server
        lda _sc_games
        clc
        adc _sc_games+1
        pha
        and #1
        eor _sc_server
        sta _sc_set_first_server
        pla
        sec                     ; (jeux joués + 1) / 2, impair : côtés changés
        adc TT
        lsr a
        and #1
        sta _sc_swap
        sta _ump_pend           ; (CAMERA FIXE : vous restez en bas)
        lda #0
        sta _ump_side
        lda #BANK_CAR           ; reprise au service (career.c)
        jsr pusha
        lda #<_msave_tail
        ldx #>_msave_tail
        jsr _bank_call
        lda _scn_cur
        clc
        adc #T_NAM
        tay
        jsr nth
        lda ptr1
        ldx ptr1+1
        jsr pushax
        ldy #T_KEY+1
        jsr nth
        lda ptr1
        ldx ptr1+1
        jsr pushax
        lda #150
        jmp _set_msg

; u8 __fastcall__ scen_done(u8) : fin du match (écran des résultats) :
; étoiles gagnées ; le curseur passe au scénario suivant après une victoire
_scen_done:
        jsr scn_check
        lda _scn_on
        beq @out
        lda _sc_over
        beq @out
        lda _sc_winner
        bne @out
        lda _scn_lvl            ; étoiles : 1, ou le niveau (EXPERT 2, CHAMPION 3)
        cmp #2
        bcs :+
        lda #1
:       sta LS
        lda _scn_cur
        jsr scn_get
        cmp LS
        bcs @adv
        lda _scn_cur
        and #3
        tax
        lda sh4,x
        sta M
        lda #0
        ldy LS
:       clc
        adc M
        dey
        bne :-
        sta V                   ; étoiles à leur place
        lda M
        asl a
        adc M
        eor #$FF
        sta M                   ; masque des 2 bits
        lda _scn_cur
        cmp #12
        bcs @b
        lsr a
        lsr a
        tax
        lda scn_a,x
        and M
        ora V
        sta scn_a,x
        jmp @sum
@b:     lda scn_b
        and M
        ora V
        sta scn_b
@sum:   jsr scn_sum
        sta scn_c
@adv:   lda _scn_cur
        cmp #NSCN - 1
        bcs @out
        inc _scn_cur
@out:   lda #0
        sta _scn_on
        jmp ret0
