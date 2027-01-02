; Royal Martinot — (3.38) le coup de colère : la scène (banque 19).
; La décision est prise par ump_point_f (ump.c, banque 7).
; (3.80 : en assembleur ; en C, 468 octets : la place libérée sert à la
; caméra x 2 des balles limites, trk.s, même banque.)
;
; u16 __fastcall__ ump_dead_f(u16) : chaque trame logique du point joué,
; pendant la scène de colère : trois fois la raquette levée puis fracassée
; au sol (« tchak » et éclat), puis l'arbitre : avertissement, ensuite un
; point de pénalité. (3.77b) Colère retenue pendant la contestation
; (ptover.c) : elle a lieu quand la fenêtre se ferme et que l'appel reste
; (balle bonne : chal.c efface ang_w). Rend 0.

.export _ump_dead_f
.import _ang_p, _ang_t, _ang_v, _pen_pend, _ms, _st_warn, _st_sanc, _ang_w, _ch_st, _ms_timer
.import _pose_force, _perf_t, _perf_x, _perf_y, _plx, _ply
.import _set_msg, _sfx_perfect, _sfx_fault, pushax, _pen_set_f, _far_call1
.importzp _fc_bank, _fc_fn
.importzp tmp1, tmp2, tmp3

MS_DEAD     = 3
POSE_SRVHIT = 10
POSE_ANGRY  = 17

.segment "BANK19"
s_avert: .byte "AVERTISSEMENT.", 0
s_abus:  .byte "RAQUETTE JETEE", 0

_ump_dead_f:
        lda _ang_w
        beq @live
        lda _ch_st              ; (vidéo : ch_st 2 ; fermée, toujours au point mort)
        bne @ret
        sta _ang_w
        lda #1
        sta _ang_t
        lda #140
        sta _ms_timer
@live:  ldx _ang_p
        lda _ms
        cmp #MS_DEAD
        beq @dead0
        lda #$FF
        sta _pose_force,x
        lda #0
        sta _ang_t
@ret:   lda #0
        tax
        rts
@dead0:
        ldy _ang_t
        dey
        sty tmp2                ; k
        cpy #60
        bcs @angry
        tya                     ; (3.39) 10 trames raquette levée, 10 au sol, 3 fois
@mod:   cmp #20
        bcc @ph
        sbc #20
        bcs @mod
@ph:    sta tmp1                ; k % 20
        ldy #POSE_SRVHIT
        cmp #10
        bcc :+
        ldy #POSE_ANGRY
:       tya
        sta _pose_force,x
        lda tmp1
        cmp #10
        bne @k70
        jsr _sfx_perfect        ; raquette au sol : « tchak » et éclat
        lda #8
        sta _perf_t
        lda _ang_p
        asl a
        tax
        lda _plx+1,x            ; (u8)(plx >> 6) + 8
        sta tmp3
        lda _plx,x
        asl a
        rol tmp3
        asl a
        rol tmp3
        lda tmp3
        clc
        adc #8
        sta _perf_x
        lda _ply+1,x            ; (u8)(ply >> 6) - 2
        sta tmp3
        lda _ply,x
        asl a
        rol tmp3
        asl a
        rol tmp3
        lda tmp3
        sec
        sbc #2
        sta _perf_y
        jmp @inc
@angry: lda #POSE_ANGRY
        sta _pose_force,x
@k70:   lda tmp2
        cmp #70
        bne @inc
        jsr _sfx_fault
        lda _ang_p
        and #1
        tax                     ; équipe
        lda _ang_v,x
        bne @pen
        lda #1
        sta _ang_v,x
        inc _st_warn,x
        lda #<s_avert
        ldx #>s_avert
        jsr pushax
        lda #<s_abus
        ldx #>s_abus
        jmp @msg
; (4.00) ensuite, l'escalade : point, point, jeu, disqualification (pen.c,
; banque 22 : sanction et message de l'arbitre) ; X : l'équipe
@pen:   inc _st_sanc,x
        lda #22
        sta _fc_bank
        lda #<_pen_set_f
        sta _fc_fn
        lda #>_pen_set_f
        sta _fc_fn+1
        txa
        ldx #0
        jsr _far_call1
        jmp @inc
@msg:   jsr pushax
        lda #90
        jsr _set_msg
@inc:   lda _ang_t
        cmp #255
        beq :+
        inc _ang_t
:       lda #0
        tax
        rts
