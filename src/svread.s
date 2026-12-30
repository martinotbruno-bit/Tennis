; Royal Martinot — (3.88) IA adaptative : lecture du service.
; À chaque service d'un humain en simple, sv_note retient où il sert, carré
; par carré : une tendance de - 7 (toujours à gauche de l'écran) à + 7
; (toujours à droite), qui revient vers 0 sur un service dans le corps
; (croix au neutre à la frappe). sv_lean : 4 bits signés par carré (bas :
; carré de gauche, serveur à droite du centre ; haut : l'autre).
; À la mise en place du service suivant, sv_place décale le relanceur
; ordinateur (NORMAL et plus) de ce côté : 1 px par cran, 2 en EXPERT et
; CHAMPION ; sans le dire (3.88b : plus de message) ; remise à zéro au premier point du match.
; sv_note en banque 12 (4.01 ; 15 avant), appelé par hl_serve (dq.s, far_call) ; sv_place (4.01b : 12, 24 avant) en
; banque 24, par far_call (srv_pick_f, extra2.c) : les banques qui avaient
; la place. En assembleur : en C, trois fois plus long.

.import _cheat_f, _bvy
.export _sv_note, _sv_place, _sv_lean
.importzp _pad1, _pad2, tmp1, tmp2, ptr1
.import _hl_srv, _cfg, _npl, _plx, _faults
.import _ply, _bspin, _ai_delay, _rand8
.import _sc_set_no, _sc_games, _sc_points

CF_CTRL  = 2
CF_CHR   = 6
CF_LEVEL = 10
CTRL_CPU = 2
GM_TRAIN = 1

.segment "WBSS"
_sv_lean: .res 1

.segment "BANK12"                ; (4.01 : banque 12, par far_call depuis hl_serve ; 15 avant)
rts0:   rts

; (4.01) service à la cuillère d'un humain contre l'ordinateur EXPERT ou
; CHAMPION resté loin derrière sa ligne (plus de 96 px du filet) : surpris
; une fois sur trois, il démarre tard (ai_delay) et la balle meurt avant lui
; (avant, il les reprenait toutes). FACILE et NORMAL (avant : jamais
; reprise) : 1 fois sur 3 en FACILE, 1 sur 2 en NORMAL, la cuillère rebondit
; normalement (effet plat) et il réagit vite (SPOON_E) : il peut la reprendre.
SPOON_D = 30
SPOON_E = 4
spoon_ai:
        lda _bspin
        cmp #3                  ; (SPIN_DROP)
        bne @r
        lda _hl_srv
        eor #1
        tay
        lda _cfg+CF_CTRL,y
        cmp #CTRL_CPU
        bne @r
        lda _cfg
        cmp #GM_TRAIN           ; (entraînement : la leçon de la cuillère compte l'effet)
        beq @r
        lda _cfg+CF_LEVEL,y
        cmp #2
        bcc @e                  ; FACILE, NORMAL
        tya
        asl a
        tax
        lda _ply+1,x            ; PX = ply / 64 : loin si PX < 36 ($09xx) ou PX >= 228 ($39xx)
        cmp #$09
        bcc @f
        cmp #$39
        bcc @r
@f:     sty tmp1
        jsr _rand8
        cmp #85                 ; une fois sur trois
        bcs @r
        ldy tmp1
        lda #SPOON_D
@d:     sta _ai_delay,y
@r:     rts
@e:     sty tmp1                ; FACILE (1 fois sur 3), NORMAL (1 fois sur 2) :
        lsr a                   ; cuillère qui rebondit normalement, réaction vive
        lda #96
        bcc :+
        lda #128
:       sta tmp2
        jsr _rand8
        ldy tmp1
        cmp tmp2
        bcs @r
        lda #0                  ; (SPIN_FLAT)
        sta _bspin
        lda #SPOON_E
        bne @d

_sv_note:
        jsr cht_sv
        jsr spoon_ai
        lda _npl
        cmp #2
        bne rts0
        ldy _hl_srv
        ldx _cfg+CF_CTRL,y
        cpx #CTRL_CPU
        beq rts0
        lda _pad1               ; (manette 1 ou 2 : celle du serveur)
        dex
        bne :+
        lda _pad2
:       and #3                  ; 1 droite, 2 gauche
        sta tmp2
        tya                     ; carré : serveur à droite du centre (PX > 128) ?
        asl a
        tax
        lda _plx,x
        cmp #$40
        lda _plx+1,x
        sbc #$20
        lda _sv_lean
        bcc @hi
        jsr upd
        sta tmp1
        lda _sv_lean
        and #$F0
        ora tmp1
        jmp @st
@hi:    lsr a
        lsr a
        lsr a
        lsr a
        jsr upd
        sta tmp1
        asl a
        asl a
        asl a
        asl a
        sta ptr1
        lda _sv_lean
        and #$0F
        ora ptr1
@st:    sta _sv_lean
        rts

upd:                            ; A (bas) = tendance sur 4 bits, tmp2 = croix -> A
        and #15
        ldx tmp2
        cpx #1
        bne :+
        cmp #7                  ; droite : + 1, jusqu'à 7
        beq @e
        clc
        adc #1
        bne @m                  ; (toujours)
:       cpx #2
        bne :+
        cmp #9                  ; gauche : - 1, jusqu'à - 7
        beq @e
        sec
        sbc #1
        jmp @m
:       tax                     ; corps : vers 0
        beq @e
        and #8
        bne :+
        dex
        txa
        rts
:       inx
        txa
@m:     and #15
@e:     rts

.segment "BANK12"                ; (4.01b : banque 12 ; 24 avant, place prise par le coup entre les jambes)
ret0:   lda #0
        tax
        rts
; u16 __fastcall__ sv_place(u16 a) : a = serveur | carré de gauche << 8
_sv_place:
        sta tmp1                ; serveur
        stx tmp2                ; carré de gauche
        lda _npl
        cmp #2
        bne ret0
        lda _cfg
        cmp #GM_TRAIN
        beq ret0
        lda _sc_set_no          ; premier point du match : tout oublier
        ora _sc_games
        ora _sc_games+1
        ora _sc_points
        ora _sc_points+1
        ora _faults
        bne :+
        sta _sv_lean
:       ldx tmp1
        lda _cfg+CF_CTRL,x
        cmp #CTRL_CPU
        beq ret0                 ; (serveur ordinateur)
        txa
        eor #1
        tay                     ; relanceur
        lda _cfg+CF_CTRL,y
        cmp #CTRL_CPU
        bne ret0
        lda _cfg+CF_LEVEL,y
        beq ret0
        sta tmp1                ; niveau
        lda _sv_lean
        ldx tmp2
        bne :+
        lsr a
        lsr a
        lsr a
        lsr a
:       asl a                   ; tendance * 16, signée
        asl a
        asl a
        asl a
        sta ptr1
        ldx #0
        cmp #$80
        bcc :+
        dex
:       stx ptr1+1
        asl ptr1                ; * 4 : 1 px (64) par cran
        rol ptr1+1
        asl ptr1
        rol ptr1+1
        lda tmp1
        cmp #2
        bcc :+
        asl ptr1                ; EXPERT, CHAMPION : 2 px
        rol ptr1+1
:       tya
        asl a
        tax
        clc
        lda _plx,x
        adc ptr1
        sta _plx,x
        lda _plx+1,x
        adc ptr1+1
        sta _plx+1,x
@r0:    lda #0
        tax
        rts

.segment "BANK12"
; (4.02) code secret (cheat.s) : service du joueur 2 dans un jeu qui lui
; donnerait le match : 1,5 fois plus long, faute
cht_sv:
        bit _cheat_f
        bvc :+
        lda _hl_srv
        beq :+
        lda _bvy+1
        cmp #$80
        ror a
        tax
        lda _bvy
        ror a
        clc
        adc _bvy
        sta _bvy
        txa
        adc _bvy+1
        sta _bvy+1
:       rts
