; Royal Martinot — (4.02) code secret, saisi à la manette 1 sur l'écran
; « MARTINOT SOFT » (séquence d'ouverture, intro/src/story.c), validé par
; un « dong ». Seulement en match simple (manette 1 en joueur 1 ; joueur 2 à
; la manette 2 ou, 4.02h, à l'ordinateur ; ni double, ni compétition, ni
; scénario, ni démonstration) ; jamais sauvegardé, perdu à l'extinction.
;   HAUT HAUT BAS BAS A : le joueur 1 couvre la moitié du terrain : il
;     glisse seul vers la balle (cht_glide), qui vient au besoin à la
;     raquette jusqu'à 4 fois la distance habituelle ; ni coup parfait (balle
;     prise à 16 px), ni plongeon (cht_dive) ; (4.02h) sauf une frappe sur
;     quatre : glissement 1,5 fois plus rapide et coup parfait.
;   (4.02g : le code GAUCHE DROITE GAUCHE DROITE B, le joueur 2 ne conclut
;     jamais, a été retiré)
; cheat_f (boot.c, RAM de cartouche) : bit 0 saisi, bit 7 actif dans ce
; match. cht_f : à chaque trame, pour chaque joueur humain (rcv_free_f,
; chal.c, far_call) ; remise à zéro (rain_reset).
.export _cht_f
.import _cheat_f, _cht_p, _cht_pad, _cht_sx, _cht_sy
.import _cfg, _c_active, _scn_on
.import _ms
.import _bounces
.import _pl_hit, _pl_state, _pl_timer, _pl_btn, _can_hit, _bx, _by, _plx, _ply
.importzp ptr1, ptr2, tmp1

.segment "BANK23"

; u16 __fastcall__ cht_f(u16 a) : a = joueur | manette << 8
rt0:    rts
_cht_f:
        sta _cht_p
        stx _cht_pad
        lda _cheat_f
        and #7                  ; (bit 0 : saisi ; bits 1-2 : compteur des frappes)
        sta _cheat_f
        lsr a
        bcc rt0
        lda _cfg                ; mode GM_MATCH (0), pas de double,
        ora _cfg+1              ; pas de démonstration, manette 1 en
        ora _cfg+20             ; joueur 1 (CTRL_PAD1 = 0), ni
        ora _cfg+2              ; compétition, ni scénario
        ora _c_active
        ora _scn_on
        bne rt0
        ldx _cfg+3              ; joueur 2 : manette 2 (CTRL_PAD2 = 1) ou
        dex                     ; (4.02h) l'ordinateur (CTRL_CPU = 2)
        beq :+
        dex
        bne rt0
:
        lda _cheat_f
        lsr a
        bcc :+
        lda #$80
        ora _cheat_f
        sta _cheat_f
:       lda _ms
        cmp #2                  ; MS_RALLY
        bne @ret
        lda _cht_p
        bne @ret
        ; portée x 4 : raquette armée (ou geste à son début), balle hors de
        ; portée habituelle mais à moins de 4 fois : elle vient à la raquette
        bit _cheat_f
        bpl @ret
        lda _cheat_f            ; (4.02h) 4e frappe : seulement après le
        and #6                  ; rebond (le coup parfait n'existe pas de
        cmp #6                  ; volée), sans attirer la balle ; une volée
        bne :+                  ; ne compte pas, la suivante sera la bonne
        lda _bounces
        beq @ret
:       lda _pl_hit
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
        bne @hit
        lda _cheat_f            ; (4.02h) 4e frappe : balle laissée venir
        and #6                  ; à 10 px (pas d'attraction, qui réduirait
        cmp #6                  ; l'écart au quart)
        beq @ret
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
        bne @hit
        ldx #1
:       lda _cht_sx,x
        sta _bx,x
        lda _cht_sy,x
        sta _by,x
        dex
        bpl :-
@ret:   rts
        ; (4.02h) la frappe part à cette trame : une sur quatre (compteur,
        ; bits 1-2 de cheat_f, remis à zéro à chaque match par rain_reset),
        ; coup parfait : geste déclenché à l'instant idéal (pl_timer 14 :
        ; swing_early >= 12, perfect_hit, shots.c) ; raquette encore armée,
        ; bouton « relâché » (pl_btn 0 : game.c passe au geste, frappe de type A)
@hit:   lda _cheat_f
        and #6
        cmp #6
        bne @cnt
        lda #0
        sta _pl_btn
        lda #14
        sta _pl_timer
@cnt:   lda _cheat_f
        clc
        adc #2
        and #7
        ora #$80
        sta _cheat_f
        rts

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

; (4.02f) code de la portée : le joueur 1 glisse seul vers la balle, bien
; plus vite que la normale (jusqu'à 6 px par trame), pour la prendre sur le
; côté, à 16 px : bien à portée, mais hors de la zone du coup parfait (6 à
; 13 px, perfect_hit, shots.c) ; sa profondeur reste à la manette. (4.02h)
; Une frappe sur quatre : 9 px par trame, balle à 10 px, coup parfait.
; (4.02h) Appelée à chaque trame par la boucle du jeu (game.c), après la
; mise à jour de tous les joueurs : vaut aussi contre l'ordinateur ; balle
; en jeu frappée par le joueur 2.
.export _cht_glide, _cht_dive
.import _clamp_player, _hitter, _b_live, _bvx
.import _dive_try, _sh_p, _sh_short, _bank_call, pusha

.segment "BANK25"
gr:     rts
_cht_glide:
        bit _cheat_f
        bpl gr
        lda _ms
        cmp #2                  ; MS_RALLY
        bne gr
        lda _b_live
        beq gr
        lda _hitter
        beq gr
        ldy #0                  ; (4.02h) k : 1 pour la 4e frappe (coup
        lda _cheat_f            ; parfait, cht_f) : 1,5 fois plus vite et
        and #6                  ; balle à 10 px, au cœur de la zone du coup
        cmp #6                  ; parfait ; sinon 16 px, hors de la zone
        bne :+
        iny
:       lda _plx                ; cible : balle sur le côté (gl_off)
        cmp _bx
        lda _plx+1
        sbc _bx+1
        bvc :+
        eor #$80
:       bmi @lt
        clc
        lda _bx
        adc gl_off,y
        tax
        lda _bx+1
        adc gl_offh,y
        jmp @st
@lt:    sec
        lda _bx
        sbc gl_off,y
        tax
        lda _bx+1
        sbc gl_offh,y
@st:    stx _cht_sx             ; + déplacement de la balle à la trame
        sta _cht_sx+1           ; suivante : aucun retard sur une balle
        clc                     ; qui file sur le côté
        txa
        adc _bvx
        sta _cht_sx
        lda _cht_sx+1
        adc _bvx+1
        sta _cht_sx+1
        sec                     ; d = cible - plx, limité (gl_lo/gl_hi)
        lda _cht_sx
        sbc _plx
        sta tmp1
        lda _cht_sx+1
        sbc _plx+1
        tax
        bmi @n
        lda tmp1                ; d > lim : d = lim
        cmp gl_lo,y
        txa
        sbc gl_hi,y
        bcc @ok
        lda gl_lo,y
        sta tmp1
        ldx gl_hi,y
        jmp @ok
@n:     lda tmp1                ; d < -lim : d = -lim
        cmp gl_nlo,y
        txa
        sbc gl_nhi,y
        bcs @ok
        lda gl_nlo,y
        sta tmp1
        ldx gl_nhi,y
@ok:    clc
        lda _plx
        adc tmp1
        sta _plx
        txa
        adc _plx+1
        sta _plx+1
        lda #0
        jmp _clamp_player
gl_off: .byte <1024, <640            ; 16 px, 10 px (1/64 px)
gl_offh: .byte >1024, >640
gl_lo:  .byte <384, <576              ; 6 px, 9 px par trame
gl_hi:  .byte >384, >576
gl_nlo: .byte <(-384), <(-576)
gl_nhi: .byte >(-384), >(-576)

; (4.02f) code de la portée : jamais de plongeon pour le joueur 1 (appel du
; plongeon des joueurs humains, game.c, à la place de dive_try)
.segment "BANK23"
_cht_dive:
        bit _cheat_f
        bpl :+
        lda _sh_p
        bne :+
        sta _sh_short
        rts
:       lda #13                 ; BANK_SWAP
        jsr pusha
        lda #<_dive_try
        ldx #>_dive_try
        jmp _bank_call
