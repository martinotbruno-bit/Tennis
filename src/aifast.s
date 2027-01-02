; Royal Martinot — (3.32) calculs chauds de l'IA en assembleur (banque 0,
; avec game.c). Même logique que les versions C qu'ils remplacent ; le banc
; d'équivalence (état du jeu relevé à chaque trame logique) donne des parties
; identiques avant et après.

.export _s_filet
.export _step_to_a
.import _b_vis, _dive_t, _pl_jump, _by, _ply, _bvy, _bx, _plx, _pl_moving
.importzp tmp1, tmp2, ptr1

.segment "BANK0"

; void __fastcall__ step_to_a(u8 a) : a = p | (x2 << 7)
; pas vers une balle un peu loin sur le côté (ancienne step_to, game.c) :
;   rien si la balle est invisible, pendant un plongeon ou un saut ;
;   dy = by - ply[p] dans [-40, 31[ px, et la balle ne s'éloigne pas ;
;   dx = bx - plx[p] dans [17, 27[ px (ou ]-27, -17]) : un pas de 2 px
;   (4 px pour une IA de double, x2) vers elle.
_step_to_a:
        tay
        and #$7F
        sta tmp1                ; p
        tya
        and #$80
        sta tmp2                ; x2 (bit 7)
        lda _b_vis
        beq @r
        ldx tmp1
        lda _dive_t,x
        ora _pl_jump,x
        bne @r
        txa
        asl a
        tax                     ; X = 2p
        ; dy = by - ply[p]
        sec
        lda _by
        sbc _ply,x
        sta ptr1
        lda _by+1
        sbc _ply+1,x
        sta ptr1+1
        bmi @dyneg
        ; dy >= 0 : dy >= 31 px ($07C0) -> rien
        cmp #$07
        bcc @dyok0
        bne @r
        lda ptr1
        cmp #$C0
        bcs @r
@dyok0: ; dy > 0 et bvy > 0 : elle s'éloigne
        lda ptr1
        ora ptr1+1
        beq @dx                 ; dy = 0
        lda _bvy+1
        bmi @dx
        ora _bvy
        bne @r                  ; bvy > 0
        beq @dx
@r:     rts
@dyneg: ; dy < -40 px ($F600) -> rien ; dy < 0 et bvy < 0 : elle s'éloigne
        cmp #$F6
        bcc @r
        lda _bvy+1
        bmi @r
@dx:    ; dx = bx - plx[p]
        sec
        lda _bx
        sbc _plx,x
        sta ptr1
        lda _bx+1
        sbc _plx+1,x
        sta ptr1+1
        bmi @dxneg
        ; 17 px ($0440) <= dx < 27 px ($06C0)
        lda ptr1
        cmp #$40
        lda ptr1+1
        sbc #$04
        bcc @r
        lda ptr1
        cmp #$C0
        lda ptr1+1
        sbc #$06
        bcs @r
        ; plx += x2 ? 256 : 128
        lda tmp2
        bne @p256
        clc
        lda _plx,x
        adc #$80
        sta _plx,x
        bcc @mv
        inc _plx+1,x
        bne @mv                 ; (toujours : plx+1 < $FF)
@p256:  inc _plx+1,x
        jmp @mv
@dxneg: ; -27 px < dx <= -17 px : $F941 <= dx <= $FBC0
        lda ptr1
        cmp #$41
        lda ptr1+1
        sbc #$F9
        bcc @r
        lda #$C0
        cmp ptr1
        lda #$FB
        sbc ptr1+1
        bcc @r
        ; plx -= x2 ? 256 : 128
        lda tmp2
        bne @m256
        sec
        lda _plx,x
        sbc #$80
        sta _plx,x
        bcs @mv
        dec _plx+1,x
        jmp @mv
@m256:  dec _plx+1,x
@mv:    ldx tmp1
        lda #1
        sta _pl_moving,x
        rts

; u8 __fastcall__ resp_a(u8 p) : en double, ce joueur prend-il la balle ?
; (fin de l'ancienne responsible, game.c ; les deux premiers cas, simple et
; service, restent en C). Équipier humain : l'ordinateur prend toutes les
; balles de sa moitié (marge de 8 px au centre) ; sinon, le plus proche du
; point de frappe prévu (distance |dx| + |dy| en pixels ; égalité : le
; joueur de plus petit numéro).
.export _resp_a
.import _pred_x, _pred_y, _cfg, _px6
.importzp tmp3, tmp4, ptr2, ptr3, ptr4
CFG_CTRL = 2
CTRL_CPU = 2
CENTER_X = 128

_resp_a:
        sta tmp3                ; p
        eor #2
        sta tmp4                ; m (équipier)
        tax
        lda _cfg+CFG_CTRL,x
        cmp #CTRL_CPU
        beq @dist
        ; équipier humain : PX(plx[p]) < PX(plx[m]) ?
        lda tmp4
        jsr pxx
        sta ptr2
        stx ptr2+1
        lda tmp3
        jsr pxx                 ; A:X = PX(plx[p])
        cmp ptr2
        txa
        sbc ptr2+1
        bvc :+
        eor #$80
:       bmi @left
        ; à droite : pred_x > CENTER_X - 8  <=>  CENTER_X - 8 < pred_x
        lda #<(CENTER_X - 8)
        cmp _pred_x
        lda #>(CENTER_X - 8)
        sbc _pred_x+1
        bvc :+
        eor #$80
:       bmi @one
        bpl @dist
@left:  ; à gauche : pred_x < CENTER_X + 8
        lda _pred_x
        cmp #<(CENTER_X + 8)
        lda _pred_x+1
        sbc #>(CENTER_X + 8)
        bvc :+
        eor #$80
:       bmi @one
@dist:
        lda tmp4
        jsr dist
        sta ptr4
        stx ptr4+1              ; dm
        lda tmp3
        jsr dist                ; A:X = dp
        cmp ptr4
        bne @ne
        cpx ptr4+1
        bne @ne
        ; égalité : p < m
        lda tmp3
        cmp tmp4
        bcc @one
        bcs @zero
@ne:    ; dp < dm (distances positives : comparaison non signée)
        cmp ptr4
        txa
        sbc ptr4+1
        bcc @one
@zero:  lda #0
        tax
        rts
@one:   lda #1
        ldx #0
        rts

; A:X = PX(plx[A])
pxx:    asl a
        tay
        lda _plx,y
        ldx _plx+1,y
        jmp _px6
; A:X = PX(ply[A])
pxy:    asl a
        tay
        lda _ply,y
        ldx _ply+1,y
        jmp _px6

; A:X = |PX(plx[A]) - pred_x| + |PX(ply[A]) - pred_y|  (joueur dans A)
dist:   pha
        jsr pxx
        sec
        sbc _pred_x
        sta ptr3
        txa
        sbc _pred_x+1
        sta ptr3+1
        bpl :+
        sec                     ; |dx|
        lda #0
        sbc ptr3
        sta ptr3
        lda #0
        sbc ptr3+1
        sta ptr3+1
:       pla
        jsr pxy
        sec
        sbc _pred_y
        sta ptr2
        txa
        sbc _pred_y+1
        sta ptr2+1
        bpl :+
        sec                     ; |dy|
        lda #0
        sbc ptr2
        sta ptr2
        lda #0
        sbc ptr2+1
        sta ptr2+1
:       clc
        lda ptr2
        adc ptr3
        pha
        lda ptr2+1
        adc ptr3+1
        tax
        pla
        rts

; void __fastcall__ predict_a(u8 p) : point de frappe prévu pour le joueur p
; (pred_x, pred_y, en pixels ; ancienne predict, game.c, même calcul au bit
; près, multiplication et division signées par la bibliothèque du C). Une
; trame sur quatre par joueur (ou dès qu'une nouvelle frappe vide le cache) ;
; sinon, la valeur en cache.
.export _predict_a
.import _ai_delay, _ai_err, _pcache_x, _pcache_y, _land_x, _land_y, _bvx, _bounces
.import _b_serve, _last_shot, _rnd_spread, pushax, tosmulax, tosdivax
.importzp _ai_tick, ptr1
CFG_LEVEL = 10
NET_Y = 132
SH_LOB = 2
ai_guess_t: .byte 18, 12, 5, 1          ; comme ai_guess (game.c)

; p (sauvé en haut de la pile matérielle à l'entrée) -> Y
.macro GETP
        tsx
        ldy $0101,x
.endmacro

_predict_a:
        pha                     ; p
        tay
        clc
        adc _ai_tick
        and #3
        beq @full
        lda _ai_delay,y
        bne @full
        tya
        asl a
        tax
        lda _pcache_y+1,x
        cmp #$7F
        bne @usec
        lda _pcache_y,x
        cmp #$FF
        beq @full
@usec:  lda _pcache_x,x
        sta _pred_x
        lda _pcache_x+1,x
        sta _pred_x+1
        lda _pcache_y,x
        sta _pred_y
        lda _pcache_y+1,x
        sta _pred_y+1
        pla
        rts
@full:  ; nouvelle frappe adverse : erreur d'anticipation tirée
        GETP
        tya
        asl a
        tax
        lda _pcache_y+1,x
        cmp #$7F
        bne @noerr
        lda _pcache_y,x
        cmp #$FF
        bne @noerr
        ldx _cfg+CFG_LEVEL,y
        lda ai_guess_t,x
        jsr _rnd_spread
        sta tmp4
        GETP
        lda tmp4
        sta _ai_err,y
@noerr:
        lda _bounces
        beq :+
        jmp @after
:       ; ---- avant le rebond : point de chute + 12 trames
        lda _bvx
        ldx _bvx+1
        jsr mul12
        jsr _px6
        clc
        adc _land_x
        sta _pred_x
        txa
        adc _land_x+1
        sta _pred_x+1
        lda _bvy
        ldx _bvy+1
        jsr mul12
        jsr _px6
        clc
        adc _land_y
        sta _pred_y
        txa
        adc _land_y+1
        sta _pred_y+1
        ; joueur au filet (|PX(ply) - NET_Y| < 46), pas un service, pas
        ; un lob qu'il laisse rebondir : interception de volée
        GETP
        tya
        jsr pxy
        sta ptr1
        stx ptr1+1              ; PX(ply[p])
        sec
        sbc #<NET_Y
        tay
        txa
        sbc #>NET_Y
        jsr abslt               ; (Y : bas, A : haut) ; C = 1 si < 46
        .byte 46
        bcc @lob
        lda _b_serve
        bne @lob
        jsr lobexp              ; lob, Expert, ai_err & 1 : il se fait surprendre
        and #1
        bne @lob
@vol:   lda ptr1
        sta _pred_y
        lda ptr1+1
        sta _pred_y+1
        ; q = bvy >> 2 (arithmétique) ; si non nul :
        ; pred_x = PX(bx) + ((pred_y - PX(by)) * (bvx >> 2)) / q
        lda _bvy
        ldx _bvy+1
        jsr asr2
        sta tmp4
        stx tmp3
        ora tmp3
        beq @lob
        lda tmp3                ; q sur la pile matérielle (la bibliothèque du
        pha                     ; C utilise la page zéro)
        lda tmp4
        pha
        lda _by
        ldx _by+1
        jsr _px6
        sta tmp4
        stx tmp3
        sec
        lda _pred_y
        sbc tmp4
        pha
        lda _pred_y+1
        sbc tmp3
        tax
        pla                     ; pred_y - PX(by)
        jsr pushax
        lda _bvx
        ldx _bvx+1
        jsr asr2
        jsr tosmulax
        jsr pushax
        pla
        tay
        pla
        tax
        tya                     ; q
        jsr tosdivax
        sta ptr3
        stx ptr3+1
        lda _bx
        ldx _bx+1
        jsr _px6
        clc
        adc ptr3
        sta _pred_x
        txa
        adc ptr3+1
        sta _pred_x+1
@lob:   ; Expert contre un lob pas trop profond : recule, se place 11 trames
        ; avant le point de chute pour le smash sauté
        jsr lobexp
        and #3
        bne :+
        jmp @fin
:       lda _land_y
        sec
        sbc #<NET_Y
        tay
        lda _land_y+1
        sbc #>NET_Y
        jsr abslt
        .byte 76
        bcs :+
        jmp @fin
:
        lda _bvx
        ldx _bvx+1
        jsr mul11
        jsr _px6
        sta tmp4
        stx tmp3
        sec
        lda _land_x
        sbc tmp4
        sta _pred_x
        lda _land_x+1
        sbc tmp3
        sta _pred_x+1
        lda _bvy
        ldx _bvy+1
        jsr mul11
        jsr _px6
        sta tmp4
        stx tmp3
        sec
        lda _land_y
        sbc tmp4
        sta _pred_y
        lda _land_y+1
        sbc tmp3
        sta _pred_y+1
        jmp @fin
@after: ; ---- après le rebond : 6 trames plus loin
        lda _bvx
        ldx _bvx+1
        jsr mul6
        clc
        adc _bx
        pha
        txa
        adc _bx+1
        tax
        pla
        jsr _px6
        sta _pred_x
        stx _pred_x+1
        lda _bvy
        ldx _bvy+1
        jsr mul6
        clc
        adc _by
        pha
        txa
        adc _by+1
        tax
        pla
        jsr _px6
        sta _pred_y
        stx _pred_y+1
@fin:   ; erreur d'anticipation, puis le cache
        GETP
        ldx #0
        lda _ai_err,y
        bpl :+
        dex
:       clc
        adc _pred_x
        sta _pred_x
        txa
        adc _pred_x+1
        sta _pred_x+1
        tya
        asl a
        tax
        lda _pred_x
        sta _pcache_x,x
        lda _pred_x+1
        sta _pcache_x+1,x
        lda _pred_y
        sta _pcache_y,x
        lda _pred_y+1
        sta _pcache_y+1,x
        pla
        rts

; A = 0 sauf lob (last_shot) d'un joueur Expert ou plus : alors ai_err[p]
; (le test du bit voulu suit : and #1 ou and #3 ; Z = 1 : faux)
lobexp: lda _last_shot
        cmp #SH_LOB
        bne @z
        tsx
        ldy $0103,x             ; p (sous l'adresse de retour)
        lda _cfg+CFG_LEVEL,y
        cmp #2
        bcc @z
        lda _ai_err,y
        rts
@z:     lda #0
        rts

; |Y (bas) : A (haut)| < k (octet qui suit l'appel) ? C = 1 si oui
abslt:  sty tmp3
        cmp #$80
        bcc :+
        eor #$FF                ; négatif : -v = ~v + 1
        tax
        lda tmp3
        eor #$FF
        clc
        adc #1
        sta tmp3
        txa
        adc #0
:       sta tmp4                ; |v| : tmp4 (haut), tmp3 (bas)
        pla                     ; adresse de retour : lire k, la sauter
        sta ptr2
        pla
        sta ptr2+1
        ldy #1
        lda (ptr2),y
        sta ptr4
        inc ptr2
        bne :+
        inc ptr2+1
:       lda ptr2+1
        pha
        lda ptr2
        pha
        lda tmp4
        bne @no
        lda tmp3
        cmp ptr4
        bcc @yes
@no:    clc
        rts
@yes:   sec
        rts

; A:X >> 2 (arithmétique)
asr2:   stx tmp3
        cpx #$80
        ror tmp3
        ror a
        ldx tmp3
        cpx #$80
        ror tmp3
        ror a
        ldx tmp3
        rts
; A:X x 12, 16 bits ((v << 3) + (v << 2))
mul12:  jsr x4
        lda ptr4
        asl a
        sta ptr2
        lda ptr4+1
        rol a
        sta ptr2+1              ; 8v
        clc
        lda ptr4
        adc ptr2
        pha
        lda ptr4+1
        adc ptr2+1
        tax
        pla
        rts
; A:X x 6 ((v << 2) + (v << 1))
mul6:   sta ptr2
        stx ptr2+1
        asl ptr2
        rol ptr2+1              ; 2v
        jsr x4                  ; 4v (ptr4)
        clc
        lda ptr4
        adc ptr2
        pha
        lda ptr4+1
        adc ptr2+1
        tax
        pla
        rts
; A:X x 11 (v + 2v + 8v)
mul11:  sta ptr2
        stx ptr2+1              ; v
        jsr x4                  ; 4v
        asl ptr4
        rol ptr4+1              ; 8v
        clc
        lda ptr2
        adc ptr4
        sta ptr4
        lda ptr2+1
        adc ptr4+1
        sta ptr4+1              ; 9v
        asl ptr2
        rol ptr2+1              ; 2v
        clc
        lda ptr4
        adc ptr2
        pha
        lda ptr4+1
        adc ptr2+1
        tax
        pla
        rts
; ptr4 = A:X x 4
x4:     sta ptr4
        stx ptr4+1
        asl ptr4
        rol ptr4+1
        asl ptr4
        rol ptr4+1
        rts

; ---------------------------------------------------------------------------
; (3.43) void ball_update(void) : vol de la balle à chaque trame logique
; (ancienne version C de game.c, même logique au bit près) :
;   gravité, déplacement ; passage du filet (bande effleurée : la balle passe,
;   ralentie ; sinon elle rebondit dans le filet) ; rebond au sol
;   (ball_bounce) ; sortie de l'écran (point ou faute) ; balle ratée qui
;   disparaît une fois sortie.
.export _ball_update
.import _bz, _bvz, _bgrav, _b_live, _b_netcord, _net_shake, _hitter
.import _sfx_net, _set_msg, _ball_bounce, _point_over, _serve_fault, _mulfrac, pusha

NETFP = 132 * 64                ; NET_Y * FP

; branche vers lab si var < k (16 bits signés)
.macro BLT16 var, k, lab
        lda var
        cmp #<(k)
        lda var+1
        sbc #>(k)
        bvc :+
        eor #$80
:       bmi lab
.endmacro
; branche vers lab si var >= k (16 bits signés)
.macro BGE16 var, k, lab
        lda var
        cmp #<(k)
        lda var+1
        sbc #>(k)
        bvc :+
        eor #$80
:       bpl lab
.endmacro
; var >>= 1 (arithmétique)
.macro ASR16 var
        lda var+1
        cmp #$80
        ror var+1
        ror var
.endmacro

bu_str:
_s_filet:                 ; (4.03c : partagé avec game.c)
s_filet:  .byte "AU FILET", 0
s_dehors: .byte "DEHORS"
s_vide:   .byte 0

; A = 1 si la valeur (octet haut dans A) est avant le filet (< NET_Y * FP),
; sinon 0 (l'octet bas de NET_Y * FP est nul)
bu_side:
        sec
        sbc #>NETFP
        bvc :+
        eor #$80
:       asl a                   ; signe -> retenue
        lda #0
        rol a
        rts

; filet (ball_update) : la balle passe d'un côté à l'autre sous la bande
bu_net:
        lda _by+1
        jsr bu_side
        cmp tmp3
        bne :+
@rt:    rts
:
        BGE16 _bz, 7 * 64, @rt           ; bz < NET_H * FP
        BLT16 _bz, 5 * 64, @netb            ; bz >= (NET_H - 2) * FP
        lda _b_live
        beq @netb
        ; la bande est effleurée : la balle passe, ralentie
        ASR16 _bvy
        ASR16 _bvx
        lda #40
        sta _bvz
        lda #0
        sta _bvz+1
        lda #1
        sta _b_netcord
        jsr _sfx_net
        lda #14
        sta _net_shake
        rts
@netb:  BLT16 _bx, (54 - 6) * 64 + 1, @rt    ; bx > (DBL_L - 6) * FP
        BGE16 _bx, (202 + 6) * 64, @rt2      ; bx < (DBL_R + 6) * FP
        ; dans le filet : la balle revient, freinée
        lda ptr3
        sta _by
        lda ptr3+1
        sta _by+1
        ASR16 _bvy                  ; bvy = -(bvy >> 2)
        ASR16 _bvy
        sec
        lda #0
        sbc _bvy
        sta _bvy
        lda #0
        sbc _bvy+1
        sta _bvy+1
        ASR16 _bvx
        lda _bvz+1                  ; if (bvz > 0) bvz = 0
        bmi :+
        ora _bvz
        beq :+
        lda #0
        sta _bvz
        sta _bvz+1
:       jsr _sfx_net
        lda #14
        sta _net_shake
        lda _b_live
        beq @rt2
        lda _b_serve
        bne @rt2
        lda #<s_filet
        ldx #>s_filet
        jsr pushax
        lda #<s_vide
        ldx #>s_vide
        jsr pushax
        lda #40
        jmp _set_msg
@rt2:   rts

_ball_update:
        lda _b_vis
        bne :+
        rts
:       lda _by+1               ; côté du filet avant le déplacement
        jsr bu_side
        sta tmp3
        lda _by                 ; oldy
        sta ptr3
        lda _by+1
        sta ptr3+1
        ; bvz -= bgrav ; bx += bvx ; by += bvy ; bz += bvz
        sec
        lda _bvz
        sbc _bgrav
        sta _bvz
        lda _bvz+1
        sbc #0
        sta _bvz+1
        clc
        lda _bx
        adc _bvx
        sta _bx
        lda _bx+1
        adc _bvx+1
        sta _bx+1
        clc
        lda _by
        adc _bvy
        sta _by
        lda _by+1
        adc _bvy+1
        sta _by+1
        clc
        lda _bz
        adc _bvz
        sta _bz
        lda _bz+1
        adc _bvz+1
        sta _bz+1
        jsr bu_net
@nonet:
        ; rebond : bz <= 0 et la balle descend
        BGE16 _bz, 1, @nob
        lda _bvz+1
        bpl @nob
        jsr _ball_bounce
        lda _bounces
        cmp #7
        bcc @nob
        lda #0
        sta _bvz
        sta _bvz+1
        lda _bvx
        ldx _bvx+1
        jsr pushax
        lda #200
        jsr _mulfrac
        sta _bvx
        stx _bvx+1
        lda _bvy
        ldx _bvy+1
        jsr pushax
        lda #200
        jsr _mulfrac
        sta _bvy
        stx _bvy+1
@nob:
        ; sortie de l'écran
        BLT16 _bx, 8 * 64, @out
        BGE16 _bx, 248 * 64 + 1, @out
        BLT16 _by, 20 * 64, @out
        BLT16 _by, 238 * 64 + 1, @gone
@out:   lda _b_live
        beq @gone
        lda _bounces
        bne @won
        lda #<s_dehors
        ldx #>s_dehors
        jsr pushax
        lda #<s_vide
        ldx #>s_vide
        jsr pushax
        lda #50
        jsr _set_msg
        lda _b_serve
        beq :+
        lda #<s_vide
        ldx #>s_vide
        jsr _serve_fault
        jmp @gone
:       lda _hitter
        eor #1
        jsr pusha
        lda #1
        jsr _point_over
        jmp @gone
@won:   lda _hitter
        jsr pusha
        lda #2
        jsr _point_over
@gone:
        ; la balle ratée disparaît une fois sortie de l'écran
        BLT16 _bx, 4 * 64, @hide
        BGE16 _bx, 252 * 64 + 1, @hide
        lda _by+1
        bmi @hide
        BLT16 _by, 248 * 64 + 1, @r
@hide:  lda #0
        sta _b_vis
        sta _bvx
        sta _bvx+1
        sta _bvy
        sta _bvy+1
        sta _bvz
        sta _bvz+1
@r:     rts

; (3.45) void __fastcall__ run_tick(u8 p) : vitesse récente du joueur p
; (frappe en course, shots.c) : moyenne glissante du déplacement par trame,
;   d = (|x/4 - ox| + |y/4 - oy|) / 2, 40 au plus (x, y : plx, ply en 1/64 px,
;   ox, oy : octets bas de x/4 et y/4 à la trame précédente) ;
;   pl_run = pl_run - pl_run / 4 + d
; (en C dans la boucle des joueurs, elle coûtait des images en double)
.export _run_tick
.import _pl_run, _pl_ox, _pl_oy, _ply
_run_tick:
        sta tmp3                ; bit 7 : double (une mesure toutes les 4 trames)
        and #3
        tay                     ; Y = p
        asl a
        tax                     ; X = 2p
        lda _plx+1,x            ; octet bas de plx / 4 (double : / 8)
        sta tmp1
        lda _plx,x
        lsr tmp1
        ror a
        lsr tmp1
        ror a
        bit tmp3
        bpl :+
        lsr tmp1
        ror a
:       sta ptr1
        sec
        sbc _pl_ox,y
        bpl :+
        eor #$FF
        clc
        adc #1
:       sta tmp2                ; |dx|
        lda ptr1
        sta _pl_ox,y
        lda _ply+1,x            ; octet bas de ply / 4 (double : / 8)
        sta tmp1
        lda _ply,x
        lsr tmp1
        ror a
        lsr tmp1
        ror a
        bit tmp3
        bpl :+
        lsr tmp1
        ror a
:       sta ptr1
        sec
        sbc _pl_oy,y
        bpl :+
        eor #$FF
        clc
        adc #1
:       clc
        adc tmp2                ; |dx| + |dy| (9 bits avec la retenue)
        ror a                   ; / 2
        cmp #41
        bcc :+
        lda #40
:       sta tmp2                ; d
        lda ptr1
        sta _pl_oy,y
        lda _pl_run,y
        lsr a
        bit tmp3                ; double : run - run / 2 + d (quatre trames
        bmi :+                  ; d'écart en unités de 1/8 px : d = 2 x la
        lsr a                   ; vitesse, même régime établi, 4 x la vitesse)
:       sta tmp1
        lda _pl_run,y
        sec
        sbc tmp1
        clc
        adc tmp2
        sta _pl_run,y
        rts

; ---------------------------------------------------------------------------
; (3.47) void __fastcall__ home_a(u8 a) : a = p | côté << 7.
; Replacement de l'ordinateur (fin de ai_update, game.c ; même calcul que
; l'ancienne version C, le banc d'équivalence donne des parties identiques) :
;   tx = moitié du double (CENTER_X ± 34, selon la place du partenaire), en
;        simple CENTER_X + (PX(bx) - CENTER_X) >> 2 ; plus ai_bias[o]
;        (IA adaptative, Normal et au-delà, après 6 frappes observées ;
;        recalculé en C) ;
;   ty = au filet (NET_Y + 34 / NET_Y - 30) ou au fond, reculé de
;        sty_deep[style] (BOT_BASE + recul / TOP_BASE - recul) ; point
;        mort : sa place ;
;   move_toward(p, tx * FP, ty * FP, vitesse) puis clamp_player(p).
; ---------------------------------------------------------------------------
.export _home_a
.import _npl, _ad_n, _ai_bias, _ai_net, _sty_deep, _char_style, _ms
.import _move_toward, _clamp_player, _ai_speed, _ai_x2
.importzp sreg

_home_a:
        tay
        and #$7F
        tax
        lda _cfg+10,x           ; vitesse : (ai_speed[niveau] - 20) << ai_x2
        tax
        lda _ai_speed,x
        sec
        sbc #20
        ldx _ai_x2
        beq :++
:       asl a
        dex
        bne :-
:       sta ptr2
        tya
        and #$7F
        sta sreg                ; p
        tya
        and #$80
        sta sreg+1              ; côté (bit 7 : haut)
        ; ---- tx
        lda _npl
        cmp #4
        bne @solo
        lda sreg
        eor #2
        jsr pxx                 ; PX(plx[p ^ 2])
        sta ptr3
        stx ptr3+1
        lda sreg
        jsr pxx                 ; PX(plx[p])
        sec                     ; signé : PX(plx[p]) < PX(plx[p ^ 2]) ?
        sbc ptr3
        txa
        sbc ptr3+1
        bvc :+
        eor #$80
:       bmi @lt
        lda #128 + 34
        bne @txs
@lt:    lda #128 - 34
@txs:   sta ptr3
        lda #0
        sta ptr3+1
        beq @bias
@solo:  lda _bx
        ldx _bx+1
        jsr _px6                ; PX(bx) - CENTER_X, >> 2 (arithmétique)
        sec
        sbc #128
        sta ptr3
        txa
        sbc #0
        cmp #$80
        ror a
        ror ptr3
        cmp #$80
        ror a
        ror ptr3
        sta ptr3+1
        clc                     ; + CENTER_X
        lda ptr3
        adc #128
        sta ptr3
        bcc @bias
        inc ptr3+1
@bias:  ldy sreg
        lda _cfg+10,y           ; niveau
        beq @ty
        tya
        and #1
        eor #1
        tay                     ; o
        lda _ad_n,y
        cmp #6
        bcc @ty
        ldx #0
        lda _ai_bias,y
        bpl :+
        dex
:       clc
        adc ptr3
        sta ptr3
        txa
        adc ptr3+1
        sta ptr3+1
        ; ---- ty
@ty:    ldy sreg
        lda _ms
        cmp #3                  ; MS_DEAD : sa place
        bne @live
        tya
        jsr pxy
        sta ptr4
        stx ptr4+1
        jmp @go
@live:  ldx #0
        lda _ai_net,y
        beq @base
        lda #132 + 34           ; au filet
        bit sreg+1
        bpl :+
        lda #132 - 30
:       sta ptr4
        stx ptr4+1
        jmp @go
@base:  lda _cfg+6,y            ; recul (s8)
        tay
        lda _char_style,y
        tay
        lda _sty_deep,y
        bpl :+
        dex                     ; (X : extension du signe)
:       bit sreg+1
        bmi @top
        clc                     ; BOT_BASE + recul
        adc #216
        sta ptr4
        txa
        adc #0
        sta ptr4+1
        jmp @go
@top:   sta tmp1                ; TOP_BASE - recul
        stx tmp2
        sec
        lda #48
        sbc tmp1
        sta ptr4
        lda #0
        sbc tmp2
        sta ptr4+1
@go:    lda sreg
        pha                     ; p (pour clamp_player)
        jsr pusha
        ldy #6                  ; tx * FP
:       asl ptr3
        rol ptr3+1
        dey
        bne :-
        lda ptr3
        ldx ptr3+1
        jsr pushax
        ldy #6                  ; ty * FP
:       asl ptr4
        rol ptr4+1
        dey
        bne :-
        lda ptr4
        ldx ptr4+1
        jsr pushax
        lda ptr2
        jsr _move_toward
        pla
        jmp _clamp_player

; (3.47) spin_adj_a(p) : avant le rebond, recule sur le lift (+ bv/16) et
; avance sur le slice (- bv/32 - bv/64) le point de frappe prévu (pred_x,
; pred_y) ; au fond du court seulement (|y - 132| >= 46 px) et pas sur un
; lob. Même calcul que l'ancienne version C (records.c, banque 21), en
; banque fixe : sans le changement de banque (far_call) à chaque décision
.segment "CODE"
.macro ADDP v               ; v += ptr1
        clc
        lda v
        adc ptr1
        sta v
        lda v+1
        adc ptr1+1
        sta v+1
.endmacro
.macro SUBP v               ; v -= ptr1
        sec
        lda v
        sbc ptr1
        sta v
        lda v+1
        sbc ptr1+1
        sta v+1
.endmacro
.export _spin_adj_a
.import _bspin
_spin_adj_a:
        asl a
        tay
        lda _ply+1,y            ; octet bas de ply >> 6
        sta tmp1
        lda _ply,y
        asl a
        rol tmp1
        asl a
        rol tmp1
        lda tmp1
        sec
        sbc #132
        bcs :+
        eor #$FF
        adc #1                  ; (C = 0)
:       cmp #46
        bcc @r0
        lda _last_shot
        cmp #2
        bne @go
@r0:    rts
@go:    lda _bspin
        cmp #1
        bne @sl
        ; lift : pred += bv >> 4
        lda _bvx
        ldx _bvx+1
        ldy #4
        jsr @asr
        ADDP _pred_x
        lda _bvy
        ldx _bvy+1
        ldy #4
        jsr @asr
        ADDP _pred_y
        rts
@sl:    cmp #2
        bne @r
        ; slice : pred -= (bv >> 5) + (bv >> 6)
        lda _bvx
        ldx _bvx+1
        jsr @s56
        SUBP _pred_x
        lda _bvy
        ldx _bvy+1
        jsr @s56
        SUBP _pred_y
        rts
@r:     rts
; (A, X) >> Y (arithmétique) -> ptr1
@asr:   sta ptr1
        stx ptr1+1
:       lda ptr1+1
        cmp #$80
        ror ptr1+1
        ror ptr1
        dey
        bne :-
        rts
; (A, X) -> ptr1 = (v >> 5) + (v >> 6)
@s56:   ldy #5
        jsr @asr
        lda ptr1+1              ; v >> 6 = (v >> 5) >> 1
        cmp #$80
        ror a
        sta tmp4
        lda ptr1
        ror a
        clc
        adc ptr1
        sta ptr1
        lda tmp4
        adc ptr1+1
        sta ptr1+1
        rts
