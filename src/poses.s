; Royal Martinot — poses des joueurs (banque 3, appelée par match_draw via
; bank_call avant de dessiner les joueurs). En assembleur : la version C
; coûtait environ 2 000 cycles par trame en double.
;  - attente : rebond d'1 px ; split-step quand l'adversaire frappe ;
;  - préparation : coup droit ou revers armé pendant que la balle arrive ;
;  - frappe : armé (coup droit, revers, extension, plongeon, volée, smash),
;    impact, puis accompagnement propre au coup (lob, amortie, volée) ;
;  - course en 4 temps, pas chassés près de la balle, glissade sur terre
;    battue et sur glace ;
;  - service : rebonds de la balle avant de servir ; receveur genoux fléchis
;    qui se balance ;
;  - après le point : joie propre au personnage (pirouette de Margaux),
;    colère après une faute, mains sur les genoux après un long échange.

.export _poses_all, _pose_now, _slide_t, _dr_on, _dr_x, _dr_y, _dr_h, _dive_t, _dive_f, _dive_x, _dive_y   ; (3.98 : dive_x, dive_y aussi pour la disqualification, dq.s)
.import _pl_state, _pl_timer, _pl_walk, _pl_moving, _pl_flip, _pl_jump
.import _flip_cache, _rally_hits, _hitter, _hitter_p, _b_serve, _b_live
.import _last_shot, _ms, _ms_timer, _bx, _by, _bz, _bvy, _bvz, _plx, _ply, _bspin
.import _bounces, _sc_winner, _sc_server, _sc_swap, _srv_slot, _cfg, _npl
.import _end_reason, _ump_arm, _tired, _pending_winner, _sfx_bounce
.importzp _frame_cnt, tmp1, tmp2, ptr1, ptr2, _oam_i
.import _hit_now, _hl_mode, _dr_xs, _dr_ys
.import _oam_buf, _ball_base, _proj, _sl_ox, _sl_oy, _ice_tile
.import _pose_set, _pose_fb, _swap_on, _pl_btn, _pose_force, _dr_p
.importzp _persp, _proj_x, _proj_y

; poses (gfx.h)
P_IDLE = 0
P_RUN1 = 1
P_RUN2 = 2
P_SWING = 3
P_FOLLOW = 4
P_SERVE = 5
P_JOY = 6
P_SAD = 7
P_BACK = 8
P_REACH = 9
P_SRVHIT = 10
P_SMASHW = 32           ; (3.21) smash armé, jambes écartées
P_SMASHHW = 33          ; (3.21) impact du smash, jambes écartées
P_SLIDE = 36            ; (3.22) glissade vers la gauche (jambe gauche tendue)
P_PUMP = 37             ; (3.25) « Allez ! » : poing tiré vers la hanche
P_HEAD = 38             ; (3.25) dépit : main sur la tête
P_SLIDER = 39           ; (3.25) glissade vers la droite (raquette toujours à droite)
P_PREP = 11
P_IMPACT = 12
P_VOLLEY = 13
P_DROP = 14
P_DRIBBLE = 15
P_FIST = 16
P_ANGRY = 17
P_TIRED = 18
P_RUN3 = 19
P_RUN4 = 20
P_DIVE = 21
P_BPREP = 22
P_BIMPACT = 23
P_BFOLLOW = 24
P_BSLICE = 25
P_BIMP1 = 40            ; (3.29) revers à une main sans miroir (coupé, amortie, volée)
P_BREACH = 41           ; (3.29) balle lointaine côté revers, sans miroir
P_SRVSTEP = 26          ; (3.18) pas de réception après le service (ancienne volée de revers, identique à 23)
P_KNEEL = 27
P_SHAKE = 28
P_VICTORY = 29
P_SUPINE = 30
P_SIT = 42              ; (3.40 : la 31 est les bras levés debout)
P_CHEER = 31
SH_SLICE = 1
PAD_B = $40
LIFT = 64               ; (3.21 : pose sur 6 bits, drapeaux en bits 6-7)
DOWN = 128
ST_CHARGE = 1
ST_SWING = 2
ST_TOSS = 3
MS_SERVE = 0
MS_TOSS = 1
MS_RALLY = 2
MS_DEAD = 3
MS_OVER = 4
END_POINT = 2
SH_LOB = 2
SH_DROP = 3
SH_VOLLEY = 6
SH_SMASH = 7
CFG_MODE = 0
CFG_DOUBLES = 1
CFG_CHR = 6
CFG_SURF = 14

.import _spn
.segment "WBSS"
_pose_now: .res 4
pa_cnt:    .res 1     ; (3.72) appels de poses_all (alternance des joueurs en double)
_slide_t:  .res 4
_dr_on:    .res 1
_dr_x:     .res 1
_dr_y:     .res 1
_dr_h:     .res 1
ss_hits:   .res 4
ss_t:      .res 4
imp_t:     .res 4
imp_k:     .res 4
_dive_t:    .res 4       ; plongeon en cours (trames)
_dive_f:    .res 4       ; son miroir (balle à gauche)
fbv:       .res 1
_dive_x:    .res 8       ; position du plongeur (16 bits) : il vole, puis reste au sol
_dive_y:    .res 8
pp:        .res 1       ; joueur
pt:        .res 1       ; équipe (p & 1)
pst:       .res 1       ; état du joueur
srv:       .res 1       ; joueur au service
bxp:       .res 1       ; balle en pixels
byp:       .res 1
dxs:       .res 1       ; balle - joueur (pixels, signé)
dys:       .res 1

.segment "RODATA3"
dive_j: .byte 8, 11, 12, 12, 11, 8   ; hauteur du vol (_dive_t 34 à 39)
run4:   .byte P_RUN1, P_RUN3 | LIFT, P_RUN2, P_RUN4 | LIFT
drib_h: .byte 10, 9, 8, 6, 5, 4, 3, 1, 0, 1, 3, 4, 5, 6, 8, 9
mod3:   .byte 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1

.segment "BANK3"

; A = pixel (valeur 16 bits en virgule fixe 1/64 : octet haut de v << 2)
.macro PXA addr
    lda addr+1
    sta tmp1
    lda addr
    asl a
    rol tmp1
    asl a
    rol tmp1
    lda tmp1
.endmacro
.macro PXAY addr
    lda addr+1,y
    sta tmp1
    lda addr,y
    asl a
    rol tmp1
    asl a
    rol tmp1
    lda tmp1
.endmacro

_poses_all:
    inc pa_cnt
    jsr anim_mv             ; (3.14) mouvement depuis l'image précédente (animation)
    lda #0
    sta _dr_on
    ; joueur au service
    lda _sc_server
    ldx _cfg+CFG_DOUBLES
    beq :+
    tax
    lda _srv_slot,x
    asl a
    clc
    adc _sc_server
:   sta srv
    PXA _bx
    sta bxp
    PXA _by
    sta byp
    ldx #0
@loop:
    cpx _npl
    bcc @body
    jmp pose_fx
@body:
    stx pp
    txa
    and #1
    sta pt
    lda _pl_state,x
    sta pst
    ; en double, chaque joueur est recalculé un appel sur deux (les
    ; compteurs avancent à chaque trame) : moitié moins de calcul ; (3.72)
    ; compteur des appels et non des trames : dessiné une trame sur deux
    ; (pause aux chaises), un joueur sur deux n'était plus jamais recalculé
    lda _npl
    cmp #4
    bne @calc
    txa
    eor pa_cnt
    and #1
    bne @next
@calc:
    ; miroir par défaut : celui de la frappe
    ldy #0
    lda pst
    cmp #ST_SWING
    bne :+
    ldy _pl_flip,x
:   tya
    sta _flip_cache,x
    jsr choose
    ldx pp
    jsr slidep              ; (3.22) glissade sur terre battue ou sur glace
    jsr fallback            ; jeu de tuiles pas encore chargé : pose de secours
    sta _pose_now,x
@next:
    ldx pp
    inx
    jmp @loop


; (3.14) void anim_tick(void) : la part « logique » des poses, à chaque
; trame logique (main.c, avant le dessin), y compris les trames de
; rattrapage sans dessin : compteurs (split-step, impact, glissade,
; plongeon), vol du plongeon (il déplace le joueur), départ du split-step
; et du saut, puis décompte du saut (pl_jump ; la hauteur de la trame,
; avant décompte, est gardée dans jump_d pour le dessin). Avant la 3.14,
; tout cela n'avançait qu'aux trames dessinées : une image sautée
; allongeait le plongeon et le saut, et changeait la suite du point.
; Mêmes conditions que le dessin (match_draw) : rien sur une trame de
; frappe, pendant le ralenti ni pendant un gros plan.
.export _anim_tick, _jump_d, _lean_t
.segment "BSS"
_jump_d: .res 4
; (3.14) mouvement de chaque joueur, pour l'animation (affichage seulement)
mv_px:   .res 4         ; position (pixels, court à plat) à l'image précédente
mv_py:   .res 4
run_ph:  .res 4         ; phase de la course : avance avec la distance parcourue
rec_t:   .res 4         ; retour en garde après un coup (trames)
vfx:     .res 4         ; vitesse lissée (1/8 px par trame, signée)
vfy:     .res 4
_lean_t: .res 4         ; élan de la tête : trames restantes (bits 0-6), sens (bit 7 : gauche)
mv_k:    .res 1         ; 1 en double (une image sur deux par joueur)
bk_s:    .res 4         ; recul en pas chassés en cours (hystérésis)
.segment "BANK3"
anim_r:
    rts
_anim_tick:
    lda _hit_now
    bne anim_r
    lda _ms
    cmp #5                  ; MS_REPLAY
    beq anim_r
    lda _hl_mode
    bne anim_r
    ldx #0
@loop:
    cpx _npl
    bcc :+
    jmp @jd
:
    stx pp
    txa
    and #1
    sta pt
    lda _pl_state,x
    sta pst
    ; compteurs
    lda ss_t,x
    beq :+
    dec ss_t,x
:   lda imp_t,x
    beq :+
    dec imp_t,x
:   lda _slide_t,x
    beq :+
    dec _slide_t,x
:   lda _dive_t,x
    beq :+
    dec _dive_t,x
    jsr dive_step           ; plongeon : élan, vol, réception, au sol, relevé
:
    ; nouvelle frappe : impact pour le frappeur, split-step pour l'adversaire
    lda _rally_hits
    cmp ss_hits,x
    bne :+
    jmp @next
:   sta ss_hits,x
    lda _hitter_p
    cmp pp
    bne @notme
    lda _rally_hits
    beq @next
    lda _b_serve
    beq @imp
    lda #$FF                ; service : accompagnement normal
    sta imp_k,x
    bne @next
@imp:
    lda #5
    sta imp_t,x
    lda _last_shot
    sta imp_k,x
    jmp @next
@notme:
    lda _ms
    cmp #MS_RALLY
    bne @next
    lda _hitter
    cmp pt
    beq @next
    lda pst
    ora _pl_moving,x
    ora _pl_jump,x
    bne @next
    lda #14
    sta ss_t,x
    lda #7
    sta _pl_jump,x
@next:
    ldx pp
    inx
    jmp @loop
@jd:
    ldx #0
:   cpx _npl
    bcs @r
    lda _pl_jump,x
    sta _jump_d,x
    beq :+
    dec _pl_jump,x
:   inx
    jmp :--
@r: rts


; (3.14) mouvement depuis l'image dessinée précédente, pour l'animation
; (appelé par poses_all : rien de ce qui est calculé ici n'est relu par la
; logique du jeu, et les trames de rattrapage sans dessin n'en paient rien) :
;  - cadence de la course : la phase avance avec la distance parcourue (le
;    plus grand des deux axes, 4 px par image) : foulées rapides au sprint,
;    plus lentes au replacement (avant : une image toutes les 4 trames) ;
;  - vitesses lissées (moyenne sur deux images) : recul en pas chassés ;
;  - élan de la tête : arrêt net ou demi-tour après une course latérale
;    (plus d'1 px par image) : la rangée de la tête garde 1 px d'avance
;    pendant 6 images (draw_players, mdrawa.s) ;
;  - retour en garde : 8 trames genoux fléchis à la fin d'un coup.
; A (s8) / 2, arithmétique
.macro HALF
    cmp #$80
    ror a
.endmacro
; A = |A| (s8)
.macro ABS8
    bpl :+
    eor #$FF
    clc
    adc #1
:
.endmacro

anim_mv:
    ; double : chaque joueur une image sur deux (comme le choix des poses) ;
    ; écarts sur deux images, échelles divisées par deux (mv_k)
    ldy #0
    lda _npl
    cmp #4
    bne :+
    iny
:   sty mv_k
    ldx #0
@l: cpx _npl
    bcc :+
    rts
:   lda mv_k
    beq :+
    txa
    eor _frame_cnt
    and #1
    beq :+
    jmp @nx
:   lda _pl_state,x         ; retour en garde : 9 pendant le coup, puis 8 images
    cmp #ST_SWING
    bne :+
    lda #9
    ldy mv_k
    beq @r9
    lda #5
@r9:sta rec_t,x
:   lda rec_t,x
    beq :+
    dec rec_t,x
:   ; écarts depuis l'image précédente (pixels, positions de draw_order) ;
    ; plus de 15 px : mise en place, comptée nulle
    lda _dr_xs,x
    sec
    sbc mv_px,x
    sta ptr1
    clc
    adc #15
    cmp #31
    bcc :+
    lda #0
    sta ptr1
:   lda _dr_xs,x
    sta mv_px,x
    lda _dr_ys,x
    sec
    sbc mv_py,x
    sta ptr1+1
    clc
    adc #15
    cmp #31
    bcc :+
    lda #0
    sta ptr1+1
:   lda _dr_ys,x
    sta mv_py,x
    ; immobile, vitesses nulles, pas d'élan : rien à mettre à jour
    lda ptr1
    ora ptr1+1
    ora vfx,x
    ora vfy,x
    ora _lean_t,x
    bne :+
    jmp @nx
:   ; cadence : phase += 6 x le plus grand écart (4 px par image de course)
    lda ptr1
    ABS8
    sta ptr2
    lda ptr1+1
    ABS8
    cmp ptr2
    bcs :+
    lda ptr2
:   sta ptr2                ; m (15 au plus)
    asl a
    asl a
    asl a
    sec
    sbc ptr2                ; 7 m : 1 px par image -> une image de course toutes les 4,6
    ldy mv_k                ; (double : l'écart couvre deux images, 7 m / 2)
    beq :+
    lsr a
:   clc
    adc run_ph,x
    sta run_ph,x
    ; vitesses lissées (1/8 px par image) : v = v / 2 + écart x 4
    lda vfx,x
    sta ptr2                ; (ancienne vitesse x, pour l'élan)
    HALF
    sta ptr2+1
    lda ptr1
    asl a
    ldy mv_k
    bne :+
    asl a
:   clc
    adc ptr2+1
    sta vfx,x
    lda vfy,x
    HALF
    sta ptr2+1
    lda ptr1+1
    asl a
    ldy mv_k
    bne :+
    asl a
:   clc
    adc ptr2+1
    sta vfy,x
    ; élan de la tête
    lda _lean_t,x
    and #$7F
    beq @nl
    dec _lean_t,x
    jmp @nx
@nl:
    lda ptr2                ; |ancienne| >= 8 (1 px par image) ?
    ABS8
    cmp #8
    bcc @nx
    lda vfx,x               ; nouvelle : arrêt (presque nulle sur les deux
    ABS8                    ; axes), ou demi-tour (sens contraire)
    cmp #3
    bcs @rev
    lda vfy,x
    ABS8
    cmp #3
    bcc @lean
@rev:
    lda vfx,x
    eor ptr2
    bpl @nx
    lda vfx,x               ; (demi-tour franc, pas un simple ralenti)
    ABS8
    cmp #3
    bcc @nx
@lean:
    lda #6                  ; (double : 3 mises à jour, 6 images)
    ldy mv_k
    beq :+
    lda #3
:   sta ptr2+1
    lda ptr2
    and #$80
    ora ptr2+1
    sta _lean_t,x
@nx:
    inx
    jmp @l

; balle qui rebondit avant le service et poussière des glissades (sprites
; écrits avant ceux des joueurs : devant eux)
pose_fx:
    lda _dr_on
    beq @nodr
    ldx _oam_i
    lda _dr_y
    sec
    sbc #4 + 1
    sec
    sbc _dr_h
    sta _oam_buf,x
    lda _ball_base
    sta _oam_buf+1,x
    lda #3
    sta _oam_buf+2,x
    lda _dr_x
    sec
    sbc #3
    sta _oam_buf+3,x
    txa
    clc
    adc #4
    sta _oam_i
@nodr:
    ldx #0
@sl:
    cpx _npl
    bcc :+
    rts
:   lda _slide_t,x
    bne :+
    sta _sl_ox,x            ; effet fini : plus de trace
    jmp @nx
:   stx pp
    txa
    asl a
    tay
    PXAY _ply
    sta tmp2                ; pieds (y à plat)
    PXAY _plx               ; A = x à plat
    ldy _persp
    beq :+
    ldx tmp2
    jsr _proj               ; vue en perspective
    lda _proj_y
    sta tmp2
    lda _proj_x
:   ldx _oam_i
    sec
    sbc #4
    sta _oam_buf+3,x
    lda tmp2
    sec
    sbc #6 + 1
    sta _oam_buf,x
    jsr fxtile              ; poussière (terre, sable) ou éclats (glace)
    sta _oam_buf+1,x
    lda #2
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    sta _oam_i
    ; trace au départ de la glissade (terre battue, glace), début de l'effet
    ldx pp
    lda _slide_t,x
    cmp #5
    bcc @notr
    lda _cfg+CFG_SURF
    beq @tr
    cmp #5
    bne @notr
@tr:
    lda _sl_oy,x
    sta tmp2
    lda _sl_ox,x
    beq @notr               ; (pas de départ connu : glissade de frappe)
    ldy _persp
    beq :+
    ldx tmp2
    jsr _proj
    lda _proj_y
    sta tmp2
    lda _proj_x
:   ldx _oam_i
    sec
    sbc #4
    sta _oam_buf+3,x
    lda tmp2
    sec
    sbc #6 + 1
    sta _oam_buf,x
    lda _cfg+CFG_SURF
    beq :+
    lda _ice_tile           ; glace : rayure blanche
    bne :++
:   lda #6                  ; terre : petit nuage
:   sta _oam_buf+1,x
    lda #2
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    sta _oam_i
@notr:
    ldx pp
@nx:
    inx
    jmp @sl

; plongeon du joueur X, une fois par trame (_dive_t vient d'être décrémenté).
; Le moteur (game.c, shots.c) le déclenche AVANT la frappe (_dive_t = 42)
; quand une balle arrive trop loin sur le côté ; la frappe part en vol (ou
; au plus tard 3 trames après la réception, _dive_t >= 30), dès que la
; raquette atteint la balle.
;   41 : position de départ retenue ; 41-40 élan (fente) ;
;   39-34 vol : 3 px par trame vers la balle (18 px), corps à l'horizontale,
;         en arc (hauteur 4, 7, 9, 9, 7, 4 px : pl_jump) ;
;   33 réception (poussière, sable ou éclats) ; 33-18 au sol ;
;   17-10 relevé, un genou à terre ; 9-8 en garde ; ensuite le jeu reprend.
; Jusqu'au relevé complet, le joueur ne peut pas bouger (le prix d'une
; balle rattrapée : il est hors de position pour la suivante).
dive_step:
    lda _dive_t,x
    cmp #41
    bne :+
    txa                     ; départ : position retenue
    asl a
    tay
    lda _plx,y
    sta _dive_x,y
    lda _plx+1,y
    sta _dive_x+1,y
    lda _ply,y
    sta _dive_y,y
    lda _ply+1,y
    sta _dive_y+1,y
:   lda _dive_t,x
    cmp #34
    bcc @nofly
    cmp #40
    bcs @nofly
    tay                     ; hauteur du vol (j : j²/16 px)
    lda dive_j-34,y
    sta _pl_jump,x
    txa
    asl a
    tay
    lda _dive_f,x
    bne @dl
    clc
    lda _dive_x,y
    adc #192
    sta _dive_x,y
    lda _dive_x+1,y
    adc #0
    sta _dive_x+1,y
    cmp #>(208 * 64)
    bcc @nofly
    lda #<(208 * 64)
    sta _dive_x,y
    lda #>(208 * 64)
    sta _dive_x+1,y
    bne @nofly
@dl:
    sec
    lda _dive_x,y
    sbc #192
    sta _dive_x,y
    lda _dive_x+1,y
    sbc #0
    sta _dive_x+1,y
    cmp #>(48 * 64)
    bcs @nofly
    lda #<(48 * 64)
    sta _dive_x,y
    lda #>(48 * 64)
    sta _dive_x+1,y
@nofly:
    lda _dive_t,x
    cmp #33
    bne @noland
    lda #0
    sta _pl_jump,x
    sta _sl_ox,x            ; (pas de trace de glissade)
    lda _cfg+CFG_SURF
    beq @land
    cmp #4
    beq @land
    cmp #5
    bne @noland
@land:
    lda #10
    sta _slide_t,x          ; réception : poussière, sable ou éclats
@noland:
    lda _dive_t,x
    cmp #8
    bcc @free
    txa
    asl a
    tay
    lda _dive_x,y
    sta _plx,y
    lda _dive_x+1,y
    sta _plx+1,y
    lda _dive_y,y
    sta _ply,y
    lda _dive_y+1,y
    sta _ply+1,y
@free:
    rts

; (3.22) glissade : sur terre battue et sur glace, juste après un arrêt
; brusque ou un demi-tour (slip.s : slide_t, départ sl_ox / sl_oy), le
; joueur en garde (pose d'attente ou fente de garde) glisse jambe tendue
; dans le sens de la glissade (miroir vers la droite), tant qu'il n'est pas
; reparti ni en train de frapper. Glissade surtout en profondeur : pas de
; jambe tendue sur le côté. A = pose (X = joueur), rendue telle quelle ou
; remplacée.
slidep:
    sta fbv
    and #63
    beq @c                  ; P_IDLE
    cmp #P_JOY
    bne @r
@c: lda _swap_on            ; (3.24) tuiles de la glissade (jeu R) chargées :
    cmp #2                  ; sinon la pose de secours garderait le corps
    bne @r                  ; abaissé
    lda _slide_t,x
    cmp #2
    bcc @r
    lda _cfg+CFG_SURF
    beq @s
    cmp #5
    bne @r
@s: lda _pl_moving,x       ; (3.26) le joueur repart (pas chassés, demi-tour) :
    beq :+                  ; la glissade cède tout de suite et ne revient pas
    lda #0                  ; s'il s'arrête de nouveau (départ oublié ; la
    sta _sl_ox,x            ; poussière finit)
:   lda _sl_ox,x
    beq @r                  ; (pas de départ connu : plongeon, frappe)
    txa
    asl a
    tay
    PXAY _ply
    sec
    sbc _sl_oy,x
    ABS8
    sta tmp2                ; |dy|
    PXAY _plx
    sec
    sbc _sl_ox,x
    beq @r
    sta tmp1                ; dx
    ABS8
    cmp tmp2
    bcc @r
    lda #0                  ; (3.25) plus de miroir : la raquette restait
    sta _flip_cache,x       ; dans la main gauche le temps de la glissade
    lda tmp1
    bmi :+
    lda #P_SLIDER | DOWN    ; vers la droite : jambe droite tendue
    rts
:   lda #P_SLIDE | DOWN     ; vers la gauche (3.22 : corps abaissé d'1 px, genoux fléchis)
    rts
@r: lda fbv
    rts

; pose A (avec ses drapeaux) affichable ? Si elle fait partie d'un jeu de
; tuiles par phase qui n'est pas entièrement chargé (swap_on, extras.c),
; on montre sa pose de secours (pose_fb), avec les mêmes drapeaux
fallback:
    sta fbv
    and #63
    tay
    lda _pose_set,y
    beq @ok
    cmp _swap_on
    beq @ok
    lda fbv
    and #$C0
    ora _pose_fb,y
    rts
@ok:
    lda fbv
    rts

; tuile de l'effet de glissade du joueur pp : éclats sur glace et grains de
; sable (15),
; sinon petit nuage puis nuage plus large (6, 7)
fxtile:
    lda _cfg+CFG_SURF
    cmp #4                  ; plage : grains de sable clairs (la poussière
    beq :+                  ; beige se perdrait sur le sable jaune)
    cmp #5
    bne :++
:   lda _ice_tile
    rts
:   lda #6
    ldy pp
    cmp _slide_t,y
    adc #0                  ; (retenue : slide_t <= 6 -> 7)
    rts

; écarts balle - joueur (pixels, signés) : seulement quand ils servent
calcd:
    txa
    asl a
    tay
    PXAY _plx
    sta tmp2
    lda bxp
    sec
    sbc tmp2
    sta dxs
    PXAY _ply
    sta tmp2
    lda byp
    sec
    sbc tmp2
    sta dys
    rts

; choisit la pose du joueur pp (X = pp), résultat dans A ; une séquence
; animée (cer.c) peut imposer la pose : pose_force (bit 7 : miroir)
choose:
    lda _pose_force,x
    cmp #$FF
    beq @nforce
    asl a                   ; retenue = miroir
    lda #0
    rol a
    sta _flip_cache,x
    lda _pose_force,x
    and #$3F
    rts
@nforce:
    lda _ms
    cmp #MS_OVER
    bne @notover
    lda pt
    cmp _sc_winner
    bne @sad
    lda _ms_timer
    jmp celebrate
@sad:
    lda #P_SAD
    rts
@notover:
    ; plongeon (_dive_t de 41 à 8) : élan en fente (41-40), envol, vol,
    ; réception et glissade au sol puis appui sur la main (39-13 : pose 21,
    ; étapes chargées par dive_tick, extra2.c), un genou à terre (12-10)
    ; puis en garde (9-8)
    lda _dive_t,x
    cmp #8
    bcc @nodive2
    lda _dive_f,x
    sta _flip_cache,x
    lda _dive_t,x
    cmp #40
    bcs @dreach
    cmp #13
    bcs @ddive
    cmp #10
    bcc @dprep
    lda #P_KNEEL            ; relevé : un genou à terre, puis en garde
    jmp nofl                ; (3.29 : sans miroir, raquette à droite)
@dprep:
    lda _dive_f,x           ; (3.29) après un plongeon à gauche : préparation du revers (deux mains, miroir)
    beq :+
    lda #P_BPREP
    rts
:   lda #P_PREP
    rts
@ddive:
    lda #P_DIVE
    rts
@dreach:
    lda _dive_f,x           ; (3.29) vers la gauche : fente sans miroir
    beq :+
    lda #P_BREACH
    jmp nofl
:   lda #P_REACH
    rts
@nodive2:
    lda pst
    cmp #ST_TOSS
    bne @nottoss
    lda _spn                ; (4.03c) cuillère armée (compte à rebours 15 -> 0) :
    and #$3C                ; balle rattrapée (4 trames), raquette descendue
    beq :++                 ; derrière (4), puis jambes fléchies, raquette au
    ldy #P_IDLE             ; ras du sol : le signe pour le receveur
    cmp #12 << 2
    bcs :+
    ldy #P_DROP
    cmp #8 << 2
    bcs :+
    ldy #P_REACH
:   tya
    jmp nofl
:
    lda _bvz+1
    bmi @srvhit
    bne @tdown
    lda _bvz
    beq @srvhit
    ; (3.14) lancer : genoux fléchis au départ de la balle, extension sur la
    ; pointe des pieds près du sommet (bvz : 172 au départ, -6 par trame)
    cmp #130
    bcs @tdown
    cmp #40
    bcs :+
    lda #P_SERVE | LIFT
    rts
:   lda #P_SERVE
    rts
@tdown:
    lda #P_SERVE | DOWN
    rts
@srvhit:
    lda #P_SRVHIT
    rts
@nottoss:
    cmp #ST_SWING
    beq @swing
    jmp @notswing
@swing:
    ; (3.14) trame même de la frappe (dessinée en simple) : impact du frappeur
    lda _hit_now
    beq :+
    cpx _hitter_p
    bne :+
    lda _b_serve
    bne :+
    lda _last_shot
    sta imp_k,x
    jmp @kimp
:   lda imp_t,x
    beq @noimp
@kimp:
    ; impact : geste propre au coup
    lda imp_k,x
    cmp #SH_VOLLEY
    beq @volley
    cmp #SH_SMASH
    beq @smhit
    cmp #SH_DROP
    beq @drop
    ; revers (balle à gauche) : à deux mains (miroir : les deux mains sur le
    ; manche) ; le coupé à une main, sans miroir (3.29 : la raquette reste
    ; dans la main droite)
    ldy _pl_flip,x
    beq @fimp
    cmp #SH_SLICE
    beq @b1
    lda #P_BIMPACT
    rts
@fimp:
    lda #P_IMPACT
    rts
@smhit:                     ; (3.21) impact du smash : au sol jambes écartées
    lda _pl_jump,x          ; (3.29 : jamais en miroir, raquette à droite)
    bne @srvnf
    lda #P_SMASHHW
    jmp nofl
@volley:
    ldy _pl_flip,x
    beq :+
@b1:
    lda #P_BIMP1            ; (3.29) volée de revers et coupé : à une main, sans miroir
    jmp nofl
:   lda #P_VOLLEY
    rts
@drop:
    ldy _pl_flip,x
    bne @b1                 ; (3.29) amortie de revers : à une main, sans miroir
    lda #P_DROP
    rts
@srvnf:
    lda #P_SRVHIT
    jmp nofl
@noimp:
    lda _pl_timer,x
    cmp #7
    bcs @armed
    ; accompagnement
    lda imp_k,x
    cmp #$FF                ; (3.18) service : fin du geste en faisant un pas dans le court
    bne :++
    lda _bspin              ; (4.03c) cuillère : accompagnement vers le haut
    cmp #3
    lda #P_SRVSTEP          ; (3.29 : sans miroir)
    bcc :+
    lda #P_FOLLOW
:   jmp nofl
:   lda imp_k,x
    cmp #SH_LOB
    beq @srvnf              ; la raquette finit vers le ciel (3.29 : sans miroir)
    cmp #SH_DROP
    beq @drop
    cmp #SH_VOLLEY
    beq @volley
    ldy _pl_flip,x          ; fin du revers à deux mains (sauf coupé)
    beq @ffol
    cmp #SH_SLICE
    bne :+
    lda #P_FOLLOW           ; (3.29) fin du coupé à une main : raquette au-dessus de l'épaule droite, bras gauche en arrière, sans miroir
    jmp nofl
:   lda #P_BFOLLOW
    rts
@ffol:
    lda #P_FOLLOW
    rts
@armed:
    lda _b_serve
    beq @shot
    lda _hitter
    cmp pt
    bne @shot
    lda _bspin              ; (4.03c) service à la cuillère : frappe par en
    cmp #3                  ; dessous, raquette basse devant (3 trames), puis
    bne :++                 ; impact (3 trames)
    lda _pl_timer,x
    cmp #10
    lda #P_SRVSTEP
    bcs :+
    lda #P_IMPACT
:   jmp nofl
:   jmp @srvnf              ; (3.29 : service, sans miroir)
@shot:
    jsr calcd
    lda dxs
    clc
    adc #12
    cmp #25
    bcc @noreach
    lda _pl_flip,x          ; (3.29) balle lointaine côté revers : fente à gauche, sans miroir
    beq :+
    lda #0
    sta _flip_cache,x
    lda #P_BREACH
    jmp @slide
:   lda #P_REACH
    jmp @slide
@noreach:
    lda _bz+1
    bmi @low
    cmp #6                  ; bz >= 24 px avant le rebond : smash armé
    bcc @nosmash            ; (geste du service)
    ldy _bounces
    bne @low
    lda _pl_jump,x          ; (3.21) au sol : jambes écartées ; en l'air, le geste du service
    bne :+
    lda #P_SMASHW           ; (3.29 : jamais en miroir, raquette à droite)
    jmp nofl
:   lda #P_SERVE
    jmp nofl
@nosmash:
    cmp #1                  ; balle en l'air (> 4 px) avant le rebond : volée
    bcc @low
    lda _bounces
    bne @low
    lda _pl_flip,x          ; (3.29) volée de revers : à une main, sans miroir
    beq :+
    lda #P_BIMP1
    jmp nofl
:   lda #P_VOLLEY
    rts
@low:
    lda _pl_flip,x
    beq :+
    lda _pl_btn,x           ; revers coupé (B) : à une main, raquette haute
    cmp #PAD_B
    bne @bk2
    lda #P_BSLICE           ; (3.29) dessin sans miroir : raquette haute à gauche, tenue par le bras droit croisé
    jmp nofl

@bk2:
    lda #P_BACK
    rts
:   lda #P_SWING
    rts
@slide:
    ; glissade sur terre battue et sur glace (en mouvement)
    tay
    lda _pl_moving,x
    beq @sl
    lda _cfg+CFG_SURF
    beq @sl1
    cmp #4                  ; plage : gerbe de sable
    beq @sl1
    cmp #5
    bne @sl
@sl1:
    lda #8
    sta _slide_t,x
@sl:
    tya
    rts

@notswing:
    cmp #ST_CHARGE
    bne @notcharge
    lda #P_JOY
    rts
@notcharge:
    lda _pl_moving,x
    bne :+
    jmp @still
:
    ; pas chassés : la balle arrive et elle est tout près
    lda _ms
    cmp #MS_RALLY
    bne @run
    lda _hitter
    cmp pt
    beq @run
    jsr calcd
    lda dxs
    clc
    adc #23
    cmp #47
    bcs @run
    lda dys
    clc
    adc #30
    cmp #61
    bcc @run
    lda _pl_walk,x
    and #4
    beq :+
    lda #P_JOY
    rts
:   lda #P_IDLE
    rts
@run:
    ; (3.14) recul vers sa ligne de fond (lob), face au filet : pas chassés.
    ; Départ : surtout en profondeur, à plus de 3/4 px par image ; il dure
    ; tant que le joueur recule encore d'au moins 3/8 px par image
    ; (hystérésis : sans elle, course et pas chassés alternaient)
    lda _ms
    cmp #MS_RALLY
    bne @nbk
    lda pt
    eor _sc_swap            ; côté : 0 bas (recule vers le bas : vy > 0), 1 haut
    beq :+
    lda vfy,x
    eor #$FF                ; (haut : recule vers le haut, vy < 0)
    clc
    adc #1
    jmp :++
:   lda vfy,x
:   bmi @nbk                ; vers le filet
    sta tmp1                ; recul (positif)
    lda bk_s,x
    beq :+
    lda tmp1
    cmp #3
    bcs @back
    bcc @nbk
:   lda tmp1
    cmp #6
    bcc @nbk
    lda vfx,x
    ABS8
    cmp tmp1
    bcs @nbk
    lda #1
    sta bk_s,x
    bne @back
@nbk:
    lda #0
    sta bk_s,x
    jmp @frun
@back:
    lda run_ph,x
    and #32
    beq :+
    lda #P_JOY
    rts
:   lda #P_IDLE
    rts
@frun:
    ; (3.14) image de course selon la distance parcourue (4 px par image)
    lda run_ph,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #3
    tay
    lda run4,y
    rts

@still:
    ; après le point (match) : joie, fatigue, colère ou déception
    lda _ms
    cmp #MS_DEAD
    bne @notdead
    lda _end_reason
    cmp #END_POINT
    bne @notdead
    lda _cfg+CFG_MODE
    bne @notdead
    lda _ms_timer
    cmp #60
    bcs @notdead
    lda pt
    cmp _pending_winner
    bne @loser
    lda _ms_timer
    jmp celebrate
@loser:
    lda _tired
    cmp #5
    bcc :+
    lda #P_TIRED
    rts
:   lda _ump_arm
    beq @sad2
    lda _ms_timer           ; faute : la raquette tape le sol
    and #8
    beq @sad2
    lda #P_ANGRY
    rts
@sad2:
    lda _cfg+CFG_CHR,x      ; (3.25) un personnage sur deux : main sur la tête
    and #1
    beq :+
    lda #P_HEAD
    rts
:   lda #P_SAD
    rts

@notdead:
    lda _cfg+CFG_MODE
    beq :+
    jmp @nosrv
:   lda _ms
    cmp #MS_SERVE
    bne @notserve
    cpx srv
    bne @recv
    ; rebonds de la balle (1 à 4 selon le point, 3.70), puis elle reste dans la main
    lda #1
    sta _dr_on
    txa
    asl a
    tay
    PXAY _plx
    sec
    sbc #4
    sta _dr_x
    PXAY _ply
    sta _dr_y
    lda _persp              ; vue en perspective : main projetée
    beq :+
    ldx _dr_y
    lda _dr_x
    jsr _proj
    lda _proj_x
    sta _dr_x
    lda _proj_y
    sta _dr_y
    ldx pp
:   lda _dr_p               ; (3.70) phase tenue par game.c : 1 à 4 rebonds selon le point
    cmp #32
    bcc :+
    lda #10
    bne @dh
:   pha
    and #15
    tay
    lda drib_h,y
    sta _dr_h
    pla
    cmp #8
    beq @bnc
    cmp #24
    bne @dd
@bnc:
    jsr _sfx_bounce
    jmp @dd
@dh:
    sta _dr_h
@dd:
    lda #P_DRIBBLE
    rts
@notserve:
    cmp #MS_TOSS
    bne @nosrv
@recv:
    ; receveur : genoux fléchis, il se balance d'un pied sur l'autre
    lda pt
    cmp _sc_server
    beq @nosrv
    txa
    asl a
    asl a
    asl a
    clc
    adc _frame_cnt
    and #16
    beq :+
    lda #P_JOY | DOWN
    rts
:   lda #P_JOY
    rts
@nosrv:
    lda ss_t,x
    beq @noss
    cmp #7
    bcs :+
    lda #P_JOY
    rts
:   lda #P_IDLE
    rts
@noss:
    ; préparation : la balle arrive vers le joueur, à moins de 40 px
    lda _ms
    cmp #MS_RALLY
    bne @bob
    lda _hitter
    cmp pt
    beq @bob
    lda _b_live
    beq @bob
    jsr calcd
    lda dys
    clc
    adc #39
    cmp #79
    bcs @bob
    ; la balle va vers le joueur : vers le bas (bvy > 0) pour le joueur du bas
    lda pt
    eor _sc_swap            ; côté : 0 bas, 1 haut
    tay
    lda _bvy+1
    bmi @up
    ora _bvy
    beq @bob
    cpy #0
    bne @bob
    beq @prep
@up:
    cpy #0
    beq @bob
@prep:
    lda dxs
    bpl :+
    lda #1
    sta _flip_cache,x
    lda #P_BPREP            ; préparation du revers
    rts
:   lda #P_PREP
    rts
@bob:
    lda rec_t,x             ; (3.14) retour en garde après un coup
    beq :+
    lda #P_JOY | DOWN
    rts
:   txa
    asl a
    asl a
    asl a
    clc
    adc _frame_cnt
    and #16
    beq :+
    lda #P_IDLE | LIFT
    rts
:   lda #P_IDLE
    rts

; (3.29) pose dans A, sans miroir (raquette dans la main droite)
nofl:
    pha
    lda #0
    sta _flip_cache,x
    pla
    rts

; joie du gagnant (X = joueur, A = minuterie) : propre au personnage ;
; Margaux fait une pirouette (miroir qui alterne)
celebrate:
    sta tmp1
    lda _cfg+CFG_CHR,x
    cmp #16
    bne @notm
    lda tmp1
    lsr a
    lsr a
    and #1
    sta _flip_cache,x
    lda #P_JOY
    rts
@notm:
    tay
    lda _rally_hits         ; (3.40) après un très long échange (12 frappes ou
    cmp #12                 ; plus), tout le monde lève les bras
    bcs @c1
    lda mod3,y
    beq @c0
    cmp #1
    beq @c1
    lda tmp1                ; poing serré, il sautille
    and #8
    asl a
    asl a
    asl a                   ; (3.21 : LIFT = 64)
    ora #P_FIST
    rts
@c0:
    ; (3.25) « Allez ! » : poing levé puis tiré vers la hanche, genoux
    ; fléchis, deux fois, puis la joie
    lda tmp1
    and #32
    beq :+
    lda #P_JOY
    rts
:   lda tmp1
    and #8
    beq :+
    lda #P_FIST
    rts
:   lda #P_PUMP | DOWN
    rts
@c1:
    ; (3.40) bras levés debout, raquette brandie, en sautillant ; puis la joie
    lda tmp1
    and #32
    bne :+
    lda tmp1
    and #8
    asl a
    asl a
    asl a                   ; (LIFT = 64)
    ora #P_CHEER
    rts
:   lda #P_JOY
    rts

; ---------------------------------------------------------------------------
; void ump_draw(void) : petit arbitre de chaise, assis de profil sur la
; chaise du décor (x 32-47, y 112-143, centrée sur le filet), tourné vers le court. Tête 11 (regard
; vers le bas du court) ou 12 (vers le haut), selon la balle ; buste 13 au
; repos ou coupe + 0 bras tendu, avec la main (coupe + 1) ; bras levé (coupe
; + 2) sur un let (il s'agite) et à la fin du match (il salue). Appelé aussi
; pendant les ralentis. En assembleur : peu coûteux à chaque trame.
.export _ump_draw
.import _trophy_tile, _ump_princess, _ump_side
.importzp tmp4, tmp3
UMP_X = 34                  ; au bord du court, contre le poteau du filet
UMP_Y = 116                 ; arbitre et chaise centrés sur le filet

.segment "BANK3"
_ump_draw:
    lda #11                 ; tête : regard vers le bas du court
    ldy _by+1
    cpy #$21                ; by < NET_Y * FP (132 * 64 = $2100) : moitié du haut
    bcs @hd
    lda #12
@hd:
    sta tmp4
    lda #13
    sta tmp1                ; buste
    lda #0
    sta tmp2                ; 3e sprite : 0 aucun, 1 main, 2 bras levé
    lda _ms
    cmp #4                  ; MS_OVER : bras levé qui salue
    beq @up
    cmp #3                  ; MS_DEAD
    bne @draw
    lda _end_reason
    cmp #3                  ; END_LET : bras levé qui s'agite
    beq @up
    lda _ump_arm            ; faute, balle dehors : bras tendu
    beq @draw
    lda _ms_timer
    cmp #16
    bcc @draw
    lda _trophy_tile
    sta tmp1
    lda #1
    sta tmp2
    bne @draw
@up:
    lda #2
    sta tmp2
@draw:
    ; (3.47) option CAMERA FIXE : chaise à droite (ump_side), arbitre en
    ; miroir (x' = 248 - x, retourné), tourné vers le court à gauche
    lda _ump_side
    beq :+
    lda #$40
:   ora #2
    sta tmp3                ; attributs : palette 2, miroir
    ldx _oam_i
    lda #UMP_Y - 1          ; tête (le PPU affiche une ligne plus bas)
    sta _oam_buf,x
    lda tmp4
    sta _oam_buf+1,x
    lda tmp3
    sta _oam_buf+2,x
    lda #UMP_X
    jsr @ux
    sta _oam_buf+3,x
    inx
    inx
    inx
    inx
    lda #UMP_Y + 8 - 1      ; buste
    sta _oam_buf,x
    lda tmp1
    sta _oam_buf+1,x
    lda tmp3
    sta _oam_buf+2,x
    lda #UMP_X
    jsr @ux
    sta _oam_buf+3,x
    inx
    inx
    inx
    inx
    lda tmp2
    beq @end
    cmp #1
    bne @raise
    lda #UMP_Y + 8 - 1      ; main du bras tendu
    sta _oam_buf,x
    lda _trophy_tile
    clc
    adc #1
    sta _oam_buf+1,x
    lda #UMP_X + 8
    jsr @ux
    sta _oam_buf+3,x
    jmp @attr
@raise:
    lda _frame_cnt          ; s'agite / salue : monte et descend d'un pixel
    lsr a
    lsr a
    lsr a
    and #1
    eor #$FF
    sec
    adc #UMP_Y - 2          ; UMP_Y - 1 - 1 - bob
    sta _oam_buf,x
    lda _trophy_tile
    clc
    adc #2
    sta _oam_buf+1,x
    lda #UMP_X + 2          ; contre l'épaule, devant le visage
    jsr @ux
    sta _oam_buf+3,x
@attr:
    lda tmp3
    sta _oam_buf+2,x
    inx
    inx
    inx
    inx
@end:
    ; princesse au repos : baguette magique tenue devant elle (4e tuile)
    lda _ump_princess
    beq @fin
    lda tmp2
    bne @fin
    lda #UMP_Y + 3 - 1
    sta _oam_buf,x
    lda _trophy_tile
    clc
    adc #3
    sta _oam_buf+1,x
    lda tmp3
    sta _oam_buf+2,x
    lda #UMP_X + 6
    jsr @ux
    sta _oam_buf+3,x
    inx
    inx
    inx
    inx
@fin:
    stx _oam_i
    rts
@ux:                        ; x de l'arbitre à gauche -> du côté de la chaise
    ldy _ump_side
    beq :+
    eor #$FF
    sec
    sbc #7                  ; 248 - x
:   rts


; ---------------------------------------------------------------------------
; (3.14) void fx_shadows(void) : ombres de tous les joueurs (match_fx,
; extras.c ; la boucle C, 4 appels à spr1, coûtait environ 600 cycles par
; image en double). Même sprite (tuile 5, palette 2), sous les pieds,
; décalée vers la droite ; perspective : x projeté par spr_person (psh_x),
; y du sol lu dans la table de projection. Lanceur invisible à
; l'entraînement : pas d'ombre.
.export _fx_shadows
.import _psh_x, _proj_ram
.segment "BANK3"
_fx_shadows:
    ldx #0
@l: cpx _npl
    bcc :+
    rts
:   lda _cfg+CFG_MODE
    cmp #1                  ; GM_TRAIN
    bne @v
    cpx #1
    bne @v
    lda _cfg+21             ; cfg.ex
    cmp #6                  ; EX_STATIC
    bne @nx
@v: lda _pose_force,x       ; (3.98) allongé sur le dos (fin de match,
    cmp #30                 ; (POSE_SUPINE) victime d'une disqualification) : pas d'ombre
    beq @nx                 ; sous les pieds, à côté du corps
    lda _persp
    beq @flat
    lda _psh_x,x
    sta tmp1
    ldy _dr_ys,x
    lda _proj_ram,y
    jmp @put
@flat:
    lda _dr_xs,x
    sta tmp1
    lda _dr_ys,x
@put:
    ldy _oam_i
    sec
    sbc #1                  ; (comme spr1 : une ligne plus haut)
    sta _oam_buf,y
    lda #5
    sta _oam_buf+1,y
    lda #2
    sta _oam_buf+2,y
    lda tmp1
    sec
    sbc #3
    sta _oam_buf+3,y
    tya
    clc
    adc #4
    sta _oam_i
@nx:
    inx
    jmp @l
