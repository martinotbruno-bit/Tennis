; Royal Martinot — (3.32) calculs chauds de l'IA en assembleur (banque 0,
; avec game.c). Même logique que les versions C qu'ils remplacent ; le banc
; d'équivalence (état du jeu relevé à chaque trame logique) donne des parties
; identiques avant et après.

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
