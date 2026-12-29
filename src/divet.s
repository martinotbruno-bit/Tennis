; Royal Martinot — (3.75) plongeon en 4 étapes (banque 2 depuis la 4.00)
; envol (_dive_t 39-37), vol (36-34), réception et glissade au sol (33-18),
; appui sur la main (17-13). La pose 21 a deux jeux de 6 tuiles (A vu de
; dos, B vu de face ; fin de la zone partagée, libre pendant l'échange :
; jeu R chargé) : on montre l'un (par la vue, _view_x) pendant que l'étape
; suivante se charge dans l'autre, 3 tuiles par image au plus (tampon VRAM). Un seul plongeur à la fois ; au club nudiste, le plongeon
; d'origine ; au ralenti (_dive_t à 0, pose 21 rejouée), la réception.
; Appelé par slot_tick (cer.c) après le calcul des poses, en match et au
; ralenti. Étapes : [étape * 2 + joueuse] (8-9 : au naturel), tuiles dans
; dive_chr, index dans dive_idx (banque 23, gen_assets.py).
 .import _can_hit
.export _twp                    ; (4.01) lu par hl_hit (dq.s) : coup entre les jambes
.export _dive_tick, _dive_p = dvp, _dive_have = have, _tw_try_f   ; (3.90 : étapes affichées, accessoires, sprp.s)
.import _dive_t, _pose_force, _pose_now, _swap_on, _swap_nude, _view_x, _swp_dst
.import _npl, _cfg, _char_female, _sc_swap, _bank_read, _vram_buf
.importzp _vram_len, tmp1, tmp2, tmp3, tmp4
.import _ms, _b_live, _bounces, _hitter, _bx, _by, _bz, _bvy, _plx, _ply, _pl_state, _pl_timer, _land_x, _land_y, _last_shot
.import _dive_idx, _dive_tl, _dive_chr
.import pusha, pushax

CFG_CHR = 6
BANK_DIVE = 23                  ; banque de dive_chr

.segment "SAVEWK"                ; (après les blocs sauvegardés : rien ne bouge)
have:   .res 2                  ; étape chargée dans A, B ($80 | étape : en cours ; $FF : rien)
dpos:   .res 2                  ; tuiles déjà chargées de l'étape en cours
dvp:    .res 1                  ; plongeur suivi ($FF : aucun)
gg:     .res 1                  ; 1 : joueuse
bb:     .res 1
ff:     .res 1
cnt:    .res 1
sbv:    .res 1
sfv:    .res 1
_twp:
twp:    .res 1                  ; (4.00) coup entre les jambes : joueur ($FF : aucun ; durée : pl_timer, ST_SWING ; ex-srcl, inutilisé)
srch:   .res 1
idxc:   .res 12                 ; index des tuiles de l'étape en cours, jeux A et B


.segment "RODATA2"                ; (4.00 : banque 2, place libérée en banque 30)
; phases depuis l'envol : seuil de _dive_t (envol, vol, réception, appui)
ph_t:   .byte 37, 34, 18, 13

.segment "BANK2"
_dive_tick:
    lda _swap_on
    cmp #2
    beq @on
    lda #$FF                    ; jeu C par-dessus : plus rien de chargé
    sta have
    sta have+1
@rel:
    ldx dvp
    cpx #4
    bcs :+
    lda #0
    sta _view_x,x
:   lda #$FF
    sta dvp
    rts
@on:
    jsr tw_tick                 ; (4.00) coup entre les jambes en cours : seul
    bcc :+                      ; dans les jeux A/B (aucun plongeon : tw_try_f)
    rts
:   ldx dvp
    cpx #4
    bcs @find
    lda _dive_t,x
    cmp #13
    bcs @go
    lda #0
    sta _view_x,x
@find:
    ldx #0
@fl:
    cpx _npl
    bcs @rel
    lda _dive_t,x
    cmp #13
    bcs @fd
    lda _pose_now,x
    and #63
    cmp #21
    beq @fd
    inx
    bne @fl
@fd:
    stx dvp
@go:
    lda #3                      ; 3 tuiles par image au plus, tous chargements
    sta cnt                     ; confondus (temps de calcul du double)
    ldy _cfg+CFG_CHR,x
    lda _char_female,y
    beq :+
    lda #1
:   sta gg
    lda #0
    sta sbv
    lda _swap_nude
    beq :+
    lda #8                      ; au naturel : plongeon d'origine dans A
    bne @only
:   lda _dive_t,x
    cmp #13
    bcs :+
    lda #4                      ; ralenti : la réception dans A
@only:
    sta sfv
    lda #$FF
    sta bb
    bne @show
:   cmp #40
    bcc @fly
    lda #0                      ; élan en fente : l'envol se charge dans A
    sta bb
    lda gg
    sta ff
    jsr load
    ldx dvp
    lda #0
    sta _view_x,x
    rts
@fly:
    ldy #0
:   cmp ph_t,y
    bcs :+
    iny
    bne :-
:   tya                         ; jeu montré : A, B, A, B ; étape 2 * phase
    and #1                      ; (0 envol, 2 vol, 4 réception, 6 appui) ;
    sta sbv                     ; l'autre jeu reçoit l'étape suivante
    eor #1
    sta bb
    tya
    asl a
    sta sfv
    adc #2
    adc gg
    sta ff
    cpy #3                      ; appui : rien après
    bne @show
    lda #$FF
    sta bb
@show:
    lda sfv
    clc
    adc gg
    sta sfv
    lda bb                      ; étape montrée d'abord, puis la suivante
    pha
    lda ff
    pha
    lda sbv
    sta bb
    lda sfv
    sta ff
    jsr load
    pla
    sta ff
    pla
    sta bb
    cmp #2
    bcs :+
    ldx sbv
    lda have,x
    cmp sfv
    bne :+
    jsr load
:   ldx dvp
    txa
    and #1
    eor _sc_swap
    eor sbv
    sta _view_x,x
    rts

; (4.00) coup entre les jambes : pendant le geste (twp, pl_timer), vue inversée (dos au
; filet) et pose imposée : le dessin (étapes 10 + vue * 2 + joueuse ; de
; face, jeu B, pour le joueur du bas, de dos, jeu A, pour celui du haut)
; dès qu'il est chargé, l'amortie (pose 14) avant ; au naturel, l'amortie
; seule. Retenue : un geste en cours.
tw_tick:
    ldx twp
    cpx #4
    bcs @no
    lda _pl_state,x
    cmp #2                      ; ST_SWING
    bne @end
    lda _pl_timer,x
    cmp #2
    bcs @act
@end:
    lda #$FF
    sta twp
    sta _pose_force,x
    lda #0
    sta _view_x,x
@no:
    clc
    rts
@act:
    cmp #19                     ; 3 trames : préparation, encore face au filet
    lda #0
    bcs :+
    lda #1                      ; puis dos au filet
:   sta _view_x,x
    ldy _cfg+CFG_CHR,x
    lda _char_female,y
    beq :+
    lda #1
:   sta gg
    txa                         ; dessin de face (12) pour le joueur du bas,
    eor _sc_swap                ; de dos (10) pour l'autre ; jeu montré par
    and #1                      ; la vue inversée : B pour le joueur du bas
    eor #1
    sta bb
    asl a                       ; (retenue nulle)
    adc #10
    adc gg
    sta ff
    lda _swap_nude
    bne @p14
    lda #3
    sta cnt
    jsr load
    ldx twp
    lda _pl_timer,x
    cmp #19
    bcs @p11
    cmp #6                      ; fin du geste : l'amortie, dos au filet
    bcc @p14
    ldy bb
    lda have,y
    cmp ff
    bne @p14
    lda #21
    bne @pf
@p11:
    lda #11                     ; préparation (coup droit armé)
    bne @pf
@p14:
    lda #14
@pf:
    ldx twp
    sta _pose_force,x
    sec
    rts

; charge l'étape ff dans le jeu bb (cnt tuiles au plus), copiées
; de la banque 23 (bank_read) directement dans le tampon VRAM (même format
; que swap_put : adresse, 16, 16 octets ; fin $FF)
load:
    ldx bb
    lda have,x
    cmp ff
    bne :+
    rts
:   lda ff
    ora #$80
    cmp have,x
    beq @go
    sta have,x
    lda #0
    sta dpos,x
    lda #BANK_DIVE              ; index des 6 tuiles de l'étape (une fois)
    jsr pusha
    lda bb
    beq :+
    lda #6
:   clc
    adc #<idxc
    ldx #>idxc
    bcc :+
    inx
:   jsr pushax
    lda ff
    asl a
    adc ff
    asl a
    clc
    adc #<_dive_idx
    ldx #>_dive_idx
    bcc :+
    inx
:   jsr pushax
    lda #6
    ldx #0
    jsr _bank_read
@go:
@lp:
    lda cnt                     ; budget de l'image épuisé
    bne :+
    rts
:   ldx bb
    lda dpos,x
    cmp #6
    bcc :+
    jmp @done
:   ldy _vram_len
    cpy #96 - 19
    bcc :+
    rts                         ; tampon plein : la suite à l'image suivante
:   ; destination : $1000 + 16 * (dive_tl + 6 * jeu + i)
    cpx #0
    beq :+
    clc
    adc #6
:   pha                         ; (6 * jeu + i : index dans idxc)
    clc
    adc _dive_tl
    ldy #$01
    jsr mul16
    ldx _vram_len
    sta _vram_buf+1,x
    tya
    sta _vram_buf,x
    lda #16
    sta _vram_buf+2,x
    ; source : dive_chr + 16 * idxc[6 * jeu + i]
    lda #BANK_DIVE
    jsr pusha
    lda _vram_len
    clc
    adc #<(_vram_buf + 3)
    ldx #>(_vram_buf + 3)
    bcc :+
    inx
:   jsr pushax
    pla
    tay
    lda idxc,y
    ldy #0
    jsr mul16
    clc
    adc #<_dive_chr
    pha
    tya
    adc #>_dive_chr
    tax
    pla
    jsr pushax
    lda #16
    ldx #0
    jsr _bank_read
    lda _vram_len
    clc
    adc #19
    tax
    lda #$FF
    sta _vram_buf,x
    stx _vram_len
    ldx bb
    inc dpos,x
    dec cnt
    beq @done
    jmp @lp
@done:
    lda dpos,x
    cmp #6
    bne @ret
    lda ff
    sta have,x
@ret:
    rts

; A (+ Y : octet fort de départ) * 16 -> A (faible), Y (fort)
mul16:
    sty srch
    asl a
    rol srch
    asl a
    rol srch
    asl a
    rol srch
    asl a
    rol srch
    ldy srch
    rts

.segment "BANK24"
; (4.00) u16 tw_try_f(u16 p | pad << 8) : coup entre les jambes (A + B,
; game.c) ? 1 seulement sur un lob haut, joué du fond du court (derrière la
; ligne de service), quand le joueur est dépassé : la balle adverse a rebondi
; une fois ; (4.01b) elle n'est pas jouable en coup classique (can_hit), mais
; à la même portée de côté (moins de 23 px) et de hauteur (moins de 40 px),
; et derrière lui (entre elle et le filet : il est dépassé), à moins de 26 px
; (la profondeur de la zone d'un coup classique) ; elle s'éloigne du filet,
; et il court vers elle, vers le fond du court (croix BAS pour le joueur du
; bas, HAUT pour l'autre) ; sans plongeon en cours (mêmes jeux A/B) : le geste
; commence (twp, pl_timer), le joueur frappe (dive_hit, game.c) ; banque 24
tw_no:
    lda #0
    tax
    rts
_tw_try_f:
    sta tmp3
    stx tmp4                    ; manette
    lda _ms
    cmp #2                      ; MS_RALLY
    bne tw_no
    lda _b_live
    beq tw_no
    lda _bounces
    cmp #1
    bne tw_no
    lda tmp3
    and #1
    cmp _hitter
    beq tw_no
    lda dvp
    cmp #4
    bcc tw_no
    lda _swap_on
    cmp #2
    bne tw_no
    lda _last_shot              ; un lob (SH_LOB ; haut : voir bvy plus bas)
    cmp #2
    bne tw_no
    lda tmp3                    ; (4.01b) une balle jouable en coup classique :
    pha                         ; pas d'entre-jambes (can_hit écrase tmp3, tmp4)
    lda tmp4
    pha
    lda tmp3
    jsr _can_hit
    tay
    pla
    sta tmp4
    pla
    sta tmp3
    tya
    bne tw_no
    lda _bz+1                   ; balle basse : bz < 40 * 64 (comme un coup classique)
    cmp #>(40 * 64)
    bcs tw_no
    lda tmp3
    asl a
    tax
    sec                         ; |bx - plx| < 23 px (comme un coup classique)
    lda _bx
    sbc _plx,x
    sta tmp1
    lda _bx+1
    sbc _plx+1,x
    bpl :+
    eor #$FF                    ; (valeur absolue, à 1 près : sans importance)
    sta tmp2
    lda tmp1
    eor #$FF
    sta tmp1
    lda tmp2
:   cmp #>(23 * 64)
    bcc :+
    bne tw_n2
    lda tmp1
    cmp #<(23 * 64)
    bcc :+
tw_n2:
    jmp @no
:   sec                         ; dy = by - ply (fond : vers le bas pour le
    lda _by                     ; joueur du bas, vers le haut pour l'autre)
    sbc _ply,x
    sta tmp1
    lda _by+1
    sbc _ply+1,x
    sta tmp2
    lda tmp3
    eor _sc_swap
    and #1
    beq @bot
    lda tmp4                    ; joueur du haut : court vers le haut
    and #$08                    ; PAD_UP
    beq @no
    lda _ply+1,x                ; derrière la ligne de service (ply < 84 px)
    cmp #$15
    bcs @no
    sec
    lda #0
    sbc tmp1
    sta tmp1
    lda #0
    sbc tmp2
    sta tmp2
    lda _bvy+1                  ; s'éloigne du filet, lentement : lob haut
    cmp #$FF                    ; (-112 < bvy < 0 ; mesuré après le rebond :
    bne @no                     ; lobs hauts 50 à 105, lobs d'attaque bas
    lda _bvy                    ; 117 et plus)
    cmp #256 - 112
    bcs @dy
    bcc @no
@bot:
    lda tmp4                    ; joueur du bas : court vers le bas
    and #$04                    ; PAD_DOWN
    beq @no
    lda _ply+1,x                ; derrière la ligne de service (ply >= 180 px)
    cmp #$2D
    bcc @no
    lda _bvy+1                  ; 0 <= bvy < 112
    bne @no
    lda _bvy
    cmp #112
    bcs @no
@dy:
    lda tmp2                    ; 0 < dy < 26 px : la balle derrière le joueur
    bmi @no                     ; (entre elle et le filet), au plus aussi loin
    cmp #>(26 * 64)             ; que la zone d'un coup classique est profonde
    bcc :+                      ; (15 devant + 10 derrière)
    bne @no
    lda tmp1
    cmp #<(26 * 64)
    bcs @no
:   lda tmp1
    ora tmp2
    beq @no
    ldx tmp3
    stx twp
    stx dvp                     ; (slot_tick n'appelle dive_tick pendant l'échange que pour un plongeur suivi)
    lda #2                      ; ST_SWING : le geste dure pl_timer trames
    sta _pl_state,x
    lda #22
    sta _pl_timer,x
    lda #1
    ldx #0
    rts
@no:
    lda #0
    tax
    rts

