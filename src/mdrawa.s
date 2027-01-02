; Royal Martinot — boucle de dessin des joueurs de match_draw (banque 22).
; En C, cette boucle coûtait environ 2 000 cycles par trame en double ; même
; comportement, au bit près (vérifié par rejeu des entrées capturées en match).
;  - saut (smash) : hauteur j²/16 (table ; compteur décrémenté par anim_tick,
;    poses.s, depuis la 3.14) ; j/4 gardé
;    dans pose_cache (ralentis : 3.21, voir plus bas) ;
;  - lanceur invisible à l'entraînement (pose mémorisée, rien n'est dessiné) ;
;  - victoire : le vainqueur sautille (un bond toutes les 16 trames) ;
;  - poses à genoux, assis : 4 px plus bas.

.export _draw_players
.import _npl, _dr_ord, _dr_xs, _dr_ys, _jump_d, _pose_now, _pose_cache
.import _flip_cache, _pose_force, _cfg, _sc_winner, _sc_swap, _ms_timer
.import _lean_t, _oam_buf, _cer
.import _spr_person_v, _pv_x, _pv_y, _pv_c, _pv_front, _pv_pose, _pv_flip
.importzp _pj_sg, tmp1, tmp2, sp, _frame_cnt, _spr_rot, _oam_i
.import _ms, _bx, _by, _bz, _b_vis, _spr_ball, decsp4
.import _msg_timer, _sc_tiebreak
.export _draw_head

CFG_MODE = 0
CFG_CHR  = 6
CFG_EX   = 21
GM_TRAIN = 1
EX_STATIC = 6

.segment "WBSS"
party:  .res 1
syl:    .res 1          ; hauteur de la balle à l'écran (s16)
syh:    .res 1
bkz:    .res 1
di:     .res 1
dk:     .res 1
dj:     .res 1

.segment "RODATA22"
; hauteur du saut j (pl_jump, 0 à 22) en bits 0 à 3 ; code k du ralenti en
; bits 4-5 (0 : au sol ; 1 : 1 à 3 px ; 2 : 4 à 9 ; 3 : 10 et plus ; extras.c
; rp_person le redessine à 0, 2, 6 ou 13 px). 0 à 15 : j² / 16 (plongeon,
; split-step, fin du smash sauté) ; (3.49b) smash sauté : j = 22, montée en
; 2 trames (5, 10 px), 6 trames au sommet (14 px), puis la retombée
jump_h: .byte $00, $00, $00, $00, $11, $11, $12, $13, $24, $25, $26, $27, $29, $3A, $3C, $3E, $3E, $3E, $3E, $3E, $3E, $3A, $25
hop_h:  .byte 0, 1, 3, 5, 6, 7, 7, 7, 8, 7, 7, 7, 6, 5, 3, 1

.segment "BANK22"
; void __fastcall__ draw_players(u8 party)
_draw_players:
        sta party
        lda #0
        sta di
@loop:  ldy di
        cpy _npl
        bcc :+
        rts
:       ldx _dr_ord,y           ; X = joueur p
        ldy _jump_d,x           ; (3.14) saut de la trame (anim_tick)
        lda jump_h,y            ; (3.49b) hauteur et code k
        and #15
        sta dj
        ; (3.21) pose_cache (ralentis) : pose sur 6 bits (bits 0-5) ; pendant
        ; un saut, bit 7, code k en bits 4-5 et pose sur 4 bits (le saut ne
        ; va qu'avec les poses du smash, 4, 5 et 10)
        lda jump_h,y
        and #$30
        beq @nj
        ora #$80
        sta tmp1
        lda _pose_now,x
        sta dk
        and #15
        ora tmp1
        jmp @pc
@nj:    lda _pose_now,x
        sta dk
        and #63
@pc:    sta _pose_cache,x
        lda _cfg+CFG_MODE       ; lanceur invisible
        cmp #GM_TRAIN
        bne @vis
        cpx #1
        bne @vis
        lda _cfg+CFG_EX
        cmp #EX_STATIC
        beq @vis
        jmp @next
@vis:   lda party
        beq @np
        txa
        and #1
        cmp _sc_winner
        bne @np
        lda _pose_force,x
        cmp #$FF
        bne @np
        lda _ms_timer
        and #15
        tay
        lda hop_h,y
        sta dj
@np:    lda dk                  ; POSE_LOW : 27, 29 ; (3.40) l'assise, 42
        and #63
        cmp #42
        beq @lo
        cmp #27
        beq @lo
        cmp #29
        bne @nl
@lo:
        lda dj
        sec
        sbc #4
        sta dj
@nl:    lda _dr_xs,x
        sta _pv_x
        lda #0
        sta _pv_x+1
        tay                     ; Y = extension du signe de j
        lda dj
        bpl :+
        dey
:       sty tmp1
        lda _dr_ys,x
        sec
        sbc dj
        sta _pv_y
        lda #0
        sbc tmp1
        sta _pv_y+1
        lda _cfg+CFG_CHR,x
        sta _pv_c
        txa
        and #1
        eor _sc_swap
        sta _pv_front
        lda dk
        sta _pv_pose
        lda _flip_cache,x
        sta _pv_flip
        stx _pj_sg
        lda _oam_i
        pha
        jsr _spr_person_v
        ; (3.97) texte du haut (rangées 2-3) toujours devant le joueur : ses
        ; morceaux (8 x 8) qui commencent au-dessus de la rangée 4 passent
        ; derrière le fond ; seulement pour un joueur proche du haut
        pla
        tax
        lda _pv_y+1
        bne @pe
        lda _pv_y
        cmp #56                 ; (pieds plus bas : tout le joueur sous la rangée 4)
        bcs @pe
        lda _msg_timer          ; sans annonce ni JEU DÉCISIF, le haut n'a de
        ora _sc_tiebreak        ; texte que sur les côtés (noms, points) :
        bne @pl                 ; joueur au milieu, rien à faire
        lda _pv_x
        sec
        sbc #64
        cmp #128
        bcc @pe
@pl:    ldy #0                  ; (4.00) rang du morceau : 0 et 1 = la tête
@pl2:   cpx _oam_i              ; (morceaux écrits de haut en bas : arrêt au
        beq @pe                 ; premier qui descend sous la rangée 4)
        lda _oam_buf,x
        cpy #2
        bcs @pbd
        cmp #31                 ; (3.98 : tête à cheval sur les rangées 3 et 4,
        bcs @pe                 ; joueur qui sautille ; sa partie en rangée 4 est sur le fond uni)
        bcc @pst
@pbd:   cmp #24                 ; (4.00) torse : seulement tout entier au-dessus de
        bcs @pe                 ; la rangée 4, sinon le bas du short passait derrière le court
@pst:   iny
        lda _oam_buf+2,x
        ora #$20
        sta _oam_buf+2,x
        inx
        inx
        inx
        inx
        jmp @pl2
@pe:
        ; (3.14) élan de la tête (anim_tick, poses.s) : la rangée du haut
        ; (2 premiers sprites du joueur) garde 1 px d'avance sur l'arrêt
        ldy _pj_sg
        lda _lean_t,y
        and #$7F
        beq @next
        lda #1
        ldy _pj_sg
        ldx _lean_t,y
        bpl :+
        lda #$FF
:       sta tmp1
        lda _oam_i
        sec
        sbc #24
        tax
        lda _oam_buf+3,x
        clc
        adc tmp1
        sta _oam_buf+3,x
        inx
        inx
        inx
        inx
        lda _oam_buf+3,x
        clc
        adc tmp1
        sta _oam_buf+3,x
@next:  inc di
        jmp @loop

; A, X (octets bas, haut d'un s16) >> 6, arithmétique : résultat dans tmp1
; (bas), tmp2 (haut). Comme PX(v) en C (asrax4 + asrax2), sans les boucles.
.macro ASR6 lo, hi
        lda hi
        sta tmp1
        ldy #0
        cmp #$80
        bcc :+
        dey
:       sty tmp2
        lda lo
        asl a
        rol tmp1
        rol tmp2
        asl a
        rol tmp1
        rol tmp2
.endmacro

; void draw_head(void) : début de match_draw après draw_order — rotation
; des sprites (au moins 3 joueurs sur une bande de 24 px), spr_begin, balle
; et ombre en tête. Même calcul que le C (PX, x 9/16 du lancer du haut).
_draw_head:
        lda #0
        sta _spr_rot
        lda _cer                ; (3.74) pas de rotation pendant les séquences
        bne @nrot               ; (fin du match, pauses) : à 4 joueurs, 8 sprites
        lda _npl                ; par ligne au plus, dessinés en premier ;
        cmp #4                  ; seuls confettis, drapeaux ou arbitre, après
        bne @nrot               ; eux, peuvent manquer (avant : les joueurs clignotaient)
        ldy _dr_ord
        ldx _dr_ord+2
        lda _dr_ys,y
        sec
        sbc _dr_ys,x
        cmp #24
        bcc @rot
        ldy _dr_ord+1
        ldx _dr_ord+3
        lda _dr_ys,y
        sec
        sbc _dr_ys,x
        cmp #24
        bcs @nrot
@rot:   lda _frame_cnt          ; frame_cnt x 36 (octet)
        asl a
        asl a
        sta tmp1
        asl a
        asl a
        asl a
        clc
        adc tmp1
        sta _spr_rot
@nrot:  lda _spr_rot            ; spr_begin
        sta _oam_i
        lda _cer                ; (3.74) fin du match (joie, filet, poignée de
        sec                     ; main, salut : 7 à 10) : balle cachée ; posée
        sbc #7                  ; au bord du court, elle prenait 2 des 8 places
        cmp #4                  ; de la ligne des 4 joueurs du double
        bcc @nb
        lda _b_vis
        bne :+
@nb:    rts
:       lda #0                  ; sy = bz < 0 ? 0 : PX(bz)
        sta syl
        sta syh
        lda _bz+1
        bmi @z0
        ASR6 _bz, _bz+1
        lda tmp1
        sta syl
        lda tmp2
        sta syh
@z0:    lda syl
        sta bkz
        lda _ms                 ; lancer du serveur du haut : x 9/16
        cmp #1
        bne @nt
        lda _by
        cmp #<(132*64)
        lda _by+1
        sbc #>(132*64)
        bvc :+
        eor #$80
:       bpl @nt
        lda syl                 ; (sy + sy x 8) >> 4
        sta tmp1
        lda syh
        sta tmp2
        asl tmp1
        rol tmp2
        asl tmp1
        rol tmp2
        asl tmp1
        rol tmp2
        lda tmp1
        clc
        adc syl
        sta syl
        lda tmp2
        adc syh
        cmp #$80                ; >> 4 arithmétique
        ror a
        ror syl
        cmp #$80
        ror a
        ror syl
        cmp #$80
        ror a
        ror syl
        cmp #$80
        ror a
        ror syl
        sta syh
@nt:    jsr decsp4
        ASR6 _bx, _bx+1
        lda tmp1
        ldy #3
        sta (sp),y
        ASR6 _by, _by+1
        lda tmp1                ; PX(by) - sy - 3
        sec
        sbc syl
        tax
        lda tmp2
        sbc syh
        sta tmp2
        txa
        sec
        sbc #3
        ldy #1
        sta (sp),y
        lda tmp2
        sbc #0
        iny
        sta (sp),y
        ASR6 _by, _by+1
        lda tmp1
        ldy #0
        sta (sp),y
        lda bkz
        jmp _spr_ball
