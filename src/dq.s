; Royal Martinot — (3.98) coup de raquette à l'adversaire.
;
; u16 __fastcall__ dead_act(u16 p) (banque 27) : appelée par human_update
; (game.c) quand un joueur humain frappe après le point (MS_DEAD). Si lui et
; un adversaire sont face à face près du filet (chacun à moins de 28 px du
; filet, moins de 20 px d'écart en largeur), c'est un coup de raquette à
; l'adversaire : celui-ci tombe (pose du plongeon, au sol, « tchak »), coup
; de sifflet, l'agresseur est disqualifié : le match est perdu pour son
; équipe (sc_over = 2 : disqualification, lue par final_tick, highlight.c :
; portrait de l'agresseur abattu, « DISQUALIFIÉ », sans poignée de main).
; Sinon : la balle faute renvoyée (dead_hit, extra2.c, banque 30). Rend 1
; si le geste a eu lieu. Les sons et l'annonce : dq_fx (banque 18).

.export _dead_act
.import _cfg, _npl, _plx, _ply, _pose_force, _dive_t
.import _sc_over, _sc_winner, _ms, _ms_timer, _ang_t
.import _sfx_perfect, _sfx_whistle, _sfx_crowd, _music_play, _chr_nm, _set_msg
.import _dead_hit, _far_call1, pushax
.importzp _fc_bank, _fc_fn, tmp1, tmp2, tmp3

CFG_CHR   = 6
CFG_DEMO  = 20
MS_OVER   = 4
POSE_DIVE = 21
MUS_DEFEAT = 5
NET_Y     = 132
BANK_X2   = 30

.assert _ply = _plx + 8, lderror, "dq.s : ply après plx"

.segment "BANK27"

; A = (u8)(plx[X] >> 6) ; garde Y
pxx:    txa
        asl a
        tax
        lda _plx+1,x
        sta tmp2
        lda _plx,x
        asl a
        rol tmp2
        asl a
        rol tmp2
        lda tmp2
        rts
; C = 0 : le joueur X est à moins de 28 px du filet
near:   txa
        ora #4                  ; ply[X]
        tax
        jsr pxx
        sec
        sbc #NET_Y-28
        cmp #57
        rts

_dead_act:
        sta tmp1                ; p
        lda _cfg                ; match (GM_MATCH 0), hors démonstration
        ora _cfg+CFG_DEMO
        bne @no
        ldx tmp1
        jsr near
        bcs @no
        ldy #0
@lp:    tya
        eor tmp1
        lsr a
        bcc @nx                 ; même équipe
        tya
        tax
        jsr near
        bcs @nx
        tya
        tax
        jsr pxx
        sta tmp3
        ldx tmp1
        jsr pxx
        sec
        sbc tmp3
        clc
        adc #20
        cmp #41
        bcc @hit
@nx:    iny
        cpy _npl
        bcc @lp
@no:    lda #BANK_X2
        ldx #<_dead_hit
        ldy #>_dead_hit
        bne @far
@hit:   lda #POSE_DIVE          ; l'adversaire projeté au sol (le plongeon : élan, vol, glissade ; tenu au sol par dq_party)
        sta _pose_force,y
        lda #42                 ; (décompté à 41 dans la trame : la position de départ est retenue)
        sta _dive_t,y
        tya
        and #1
        sta _sc_winner
        lda #2
        sta _sc_over
        lda #MS_OVER
        sta _ms
        lda #200
        sta _ms_timer
        lda #0
        sta _ang_t
        lda #18
        ldx #<dq_fx
        ldy #>dq_fx
@far:   sta _fc_bank
        stx _fc_fn
        sty _fc_fn+1
        lda tmp1
        ldx #0
        jmp _far_call1

.segment "BANK18"
s_dq:   .byte "DISQUALIFIE", 0

; sons, musique et annonce ; A = l'agresseur
dq_fx:  tax
        lda _cfg+CFG_CHR,x
        pha
        jsr _sfx_perfect
        jsr _sfx_whistle
        lda #7
        jsr _sfx_crowd
        lda #MUS_DEFEAT
        jsr _music_play
        lda #<s_dq
        ldx #>s_dq
        jsr pushax
        pla
        jsr _chr_nm
        jsr pushax
        lda #200
        jsr _set_msg
        lda #1
        ldx #0
        rts

; (3.98) confettis qui tombent (fin du match, champion ; highlight.c, même
; banque ; en C, 100 octets) : 12 sprites, x = 21 i + 6, y = ((hl_t (1 +
; (i & 1)) + 23 i) & $BF) + 8, palette i & 3
.export _hl_confetti
.import _hl_t, _oam_buf, _lbl_n, _lbl_brk, _hl_txt
.importzp _oam_i, tmp4
.segment "BANK15"
_hl_confetti:
        ldx _oam_i
        ldy #0
        lda #6
        sta tmp1                ; x
        lda #0
        sta tmp2                ; 23 i
@l:     tya
        lsr a
        lda _hl_t
        bcc :+
        asl a
:       clc
        adc tmp2
        and #$BF
        clc
        adc #7                  ; (+ 8, - 1 : la ligne d'après)
        sta _oam_buf,x
        lda #$8B                ; (confetti_tile)
        sta _oam_buf+1,x
        tya
        and #3
        sta _oam_buf+2,x
        lda tmp1
        sta _oam_buf+3,x
        adc #21
        sta tmp1
        lda tmp2
        adc #23
        sta tmp2
        txa
        adc #4
        bcs @f                  ; (OAM pleine : oam_i reste sur le dernier)
        tax
        iny
        cpy #12
        bne @l
@f:     stx _oam_i
        rts

; (3.98) titre de l'image (highlight.c ; en C, 182 octets) : A = lettres
; montrées, X = y ; une ou deux lignes (coupure à lbl_brk, 10 pixels plus
; bas), centrées ; lettres en sprites SWAP_BASE + i, palette 2
SWAP_BASE = $B6
.export _hl_label
_hl_label:
        sta tmp3                ; lettres montrées
        stx tmp4                ; y
        lda _lbl_brk
        cmp #$FF
        bne :+
        lda _lbl_n
:       jsr @cx
        ldy #0
        ldx _oam_i
@l:     cpy _lbl_n
        bcs @e
        cpy tmp3
        bcs @e
        cpy _lbl_brk
        bne @c
        tya                     ; 2e ligne : lbl_n - i - 1 lettres
        eor #$FF
        clc
        adc _lbl_n
        jsr @cx
        lda tmp4
        adc #10
        sta tmp4
        bne @n2
@c:     lda _hl_txt,y
        cmp #' '
        beq @n
        lda tmp4
        sbc #1                  ; (C = 1 : y - 1, la ligne d'après)
        sta _oam_buf,x
        tya
        adc #SWAP_BASE-1        ; (C = 1)
        sta _oam_buf+1,x
        lda #2
        sta _oam_buf+2,x
        lda tmp1
        sta _oam_buf+3,x
        txa
        clc
        adc #4
        bcs @n                  ; (OAM pleine : oam_i reste sur le dernier)
        tax
@n:     lda tmp1
        clc
        adc #8
        sta tmp1
@n2:    iny
        bne @l
@e:     stx _oam_i
        rts
@cx:    asl a                   ; x = 128 - 4 n
        asl a
        eor #$FF
        clc
        adc #129
        sta tmp1
        rts

; (3.98) titre de la disqualification (cut_build, rendu coupé) : deux lignes
; dans le fond, rangées 2 et 3, centrées ; lettres : l'alphabet chargé en
; tuiles $B6 à $CF (cut_build) ; espace : la trame du décor ($FB)
.export _dq_title
.repeat 26, I
        .charmap $41 + I, $B6 + I
.endrep
.charmap $20, $FB
dq_txt: .byte $20, $48, "DISQUALIFIE POUR", 0
        .byte $20, $67, "AGRESSION VIOLENTE", 0, 0
_dq_title:
        ldy #0
@a:     lda dq_txt,y
        beq @r
        sta $2006
        iny
        lda dq_txt,y
        sta $2006
        iny
@c:     lda dq_txt,y
        iny
        tax
        beq @a
        sta $2007
        bne @c
@r:     rts

; (3.98) u16 dq_party(u16) (banque 0, celle de game.c) : fête de victoire en fin de match
; (game.c win_party, feux d'artifice) : quand un humain gagne contre
; l'ordinateur, ou entre humains, ou en démonstration ; jamais après une
; disqualification : la victime (pose 21 imposée) reste au sol (plongeon
; tenu à l'étape de la glissade, dive_t 20 ; divet.s charge ses tuiles)
.export _dq_party
.segment "BANK0"
_dq_party:
        lda _ms
        cmp #MS_OVER
        bne @0
        lda _sc_over
        cmp #2
        bne @n
        ldx #3
@h:     lda _pose_force,x
        cmp #POSE_DIVE
        bne :+
        lda #20
        cmp _dive_t,x
        bcc :+
        sta _dive_t,x
:       dex
        bpl @h
@0:     lda #0                  ; (u8 : A seul)
        rts
@n:     ldx _sc_winner          ; pas de fête si l'ordinateur bat un humain
        lda _cfg+2,x
        cmp #2                  ; (CTRL_CPU)
        bne @1
        txa
        eor #1
        tax
        lda _cfg+2,x
        cmp #2
        bne @0
@1:     lda #1
        rts
