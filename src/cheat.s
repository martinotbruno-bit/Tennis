; Royal Martinot — (4.02) codes secrets, saisis à la manette 1 sur l'écran
; « MARTINOT SOFT » (séquence d'ouverture, intro/src/story.c), validés par
; un couinement. Seulement en match simple entre deux humains (manette 1 en
; joueur 1, manette 2 en joueur 2 ; ni double, ni compétition, ni
; scénario, ni démonstration) ; jamais sauvegardés, perdus à l'extinction.
;   HAUT HAUT BAS BAS A : le joueur 1 rattrape toutes les balles jusqu'à
;     4 fois la distance habituelle (la balle vient à la raquette).
;   GAUCHE DROITE GAUCHE DROITE B : le joueur 2 ne conclut jamais un match :
;     dans un jeu qui lui donnerait le match, ses coups et ses services
;     sortent, il se déplace lentement ou à contresens, et le joueur 1 ne
;     fait plus de faute (ni balle dehors, ni double faute).
; cheat_f (boot.c, RAM de cartouche) : bits 0 et 1 saisis, bits 7 et 6
; actifs dans ce match. cht_f : à chaque trame, pour chaque joueur humain
; (rcv_free_f, chal.c, far_call). Ailleurs : les coups (perf_adj, dq.s), le
; service du joueur 2 (sv_note, svread.s), remise à zéro (rain_reset).
.export _cht_f
.import _cheat_f, _cht_p, _cht_pad, _cht_sx, _cht_sy
.import _cfg, _c_active, _scn_on, _sc_sets, _sc_sets_to_win, _sc_tiebreak
.import _sc_games, _sc_games_per_set, _sc_server, _faults, _ms
.import _tired
.import _pl_hit, _pl_state, _pl_timer, _can_hit, _bx, _by, _plx, _ply
.importzp _frame_cnt, ptr1, ptr2, tmp1

.segment "BANK23"

; u16 __fastcall__ cht_f(u16 a) : a = joueur | manette << 8
rt0:    rts
_cht_f:
        sta _cht_p
        stx _cht_pad
        lda _cheat_f
        and #3
        sta _cheat_f
        beq rt0
        lda _cfg                ; mode GM_MATCH (0), pas de double,
        ora _cfg+1              ; pas de démonstration, manette 1 en
        ora _cfg+20             ; joueur 1 (CTRL_PAD1 = 0), ni
        ora _cfg+2              ; compétition, ni scénario
        ora _c_active
        ora _scn_on
        bne rt0
        ldx _cfg+3              ; manette 2 en joueur 2 (CTRL_PAD2 = 1)
        dex
        bne rt0
        lda _cheat_f
        lsr a
        bcc :+
        lda #$80
        ora _cheat_f
        sta _cheat_f
:       lda _cheat_f
        and #2
        beq @rally
        ldx _sc_sets+1          ; un set de plus lui donnerait le match
        inx
        cpx _sc_sets_to_win
        bcc @rally
        lda _sc_tiebreak        ; et ce jeu lui donnerait le set
        bne @mp
        ldx _sc_games+1
        inx
        cpx _sc_games_per_set
        bcc @rally
        txa
        sec
        sbc _sc_games
        bcc @rally
        cmp #2
        bcc @rally
@mp:    lda #$40
        ora _cheat_f
        sta _cheat_f
        lda _sc_server          ; joueur 1 au service : jamais de double faute
        bne @rally
        sta _faults
@rally: lda _ms
        cmp #2                  ; MS_RALLY
        bne @ret
        lda _cht_p
        bne @ret
        ; joueur 2 (mis à jour juste après le joueur 1, sa vitesse se calcule
        ; sur tired, remis à jour à chaque trame : 140 - 3 x tired) : par
        ; phases d'un quart de seconde, très lent (32), à contresens (-100),
        ; très lent, en dérive à contresens (-34)
        bit _cheat_f
        bvc @p1
        lda _frame_cnt
        lsr a
        lsr a
        lsr a
        lsr a
        and #3
        tax
        lda tired_t,x
        sta _tired
@p1:
        ; portée x 4 : raquette armée (ou geste à son début), balle hors de
        ; portée habituelle mais à moins de 4 fois : elle vient à la raquette
        bit _cheat_f
        bpl @ret
        lda _pl_hit
        bne @ret
        lda _pl_state
        cmp #1                  ; ST_CHARGE
        beq @ok
        cmp #2                  ; ST_SWING, pl_timer > 4
        bne @ret
        lda _pl_timer
        cmp #5
        bcc @ret
@ok:    lda #0
        jsr _can_hit
        tay
        bne @ret
        ldx #1
:       lda _bx,x
        sta _cht_sx,x
        lda _by,x
        sta _cht_sy,x
        dex
        bpl :-
        lda #<_bx
        ldx #>_bx
        ldy #<_plx
        jsr quart
        lda #<_by
        ldx #>_by
        ldy #<_ply
        jsr quart
        lda #0
        jsr _can_hit
        tay
        bne @ret
        ldx #1
:       lda _cht_sx,x
        sta _bx,x
        lda _cht_sy,x
        sta _by,x
        dex
        bpl :-
@ret:   rts
tired_t: .byte 36, 80, 36, 58

; quart : balle (A/X) = joueur 1 (Y : octet bas de l'adresse, même page
; que la balle exigée : vérifié par l'assertion) + (balle - joueur 1) / 4
quart:  sta ptr1
        stx ptr1+1
        sty ptr2
        stx ptr2+1
        ldy #0
        sec
        lda (ptr1),y
        sbc (ptr2),y
        sta tmp1
        iny
        lda (ptr1),y
        sbc (ptr2),y
        ldx #2
:       cmp #$80
        ror a
        ror tmp1
        dex
        bne :-
        tax
        dey
        clc
        lda tmp1
        adc (ptr2),y
        sta (ptr1),y
        iny
        txa
        adc (ptr2),y
        sta (ptr1),y
        rts

.assert >_bx = >_plx, lderror, "cheat.s : bx et plx dans la même page"
.assert >_by = >_ply, lderror, "cheat.s : by et ply dans la même page"
