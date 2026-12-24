; Royal Martinot — (3.88) IA adaptative : lecture du service.
; À chaque service d'un humain en simple, sv_note retient où il sert, carré
; par carré : une tendance de - 7 (toujours à gauche de l'écran) à + 7
; (toujours à droite), qui revient vers 0 sur un service dans le corps
; (croix au neutre à la frappe). sv_lean : 4 bits signés par carré (bas :
; carré de gauche, serveur à droite du centre ; haut : l'autre).
; À la mise en place du service suivant, sv_place décale le relanceur
; ordinateur (NORMAL et plus) de ce côté : 1 px par cran, 2 en EXPERT et
; CHAMPION ; à 4 (ou - 4), il l'annonce (« LEON / SERVICE LU ! ») ;
; remise à zéro au premier point du match.
; sv_note en banque 15, appelé par hl_serve (highlight.c) ; sv_place en
; banque 24, par far_call (srv_pick_f, extra2.c) : les banques qui avaient
; la place. En assembleur : en C, trois fois plus long.

.export _sv_note, _sv_place, _sv_lean
.importzp _pad1, _pad2, tmp1, tmp2, ptr1
.import _hl_srv, _cfg, _npl, _plx, _faults, _char_name, _set_msg, pushax
.import _sc_set_no, _sc_games, _sc_points

CF_CTRL  = 2
CF_CHR   = 6
CF_LEVEL = 10
CTRL_CPU = 2
GM_TRAIN = 1

.segment "WBSS"
_sv_lean: .res 1

.segment "BANK15"
rts0:   rts

_sv_note:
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

.segment "BANK24"
s_lit:  .byte "SERVICE LU !", 0      ; (14 signes au plus sur la ligne du message)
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
:       pha
        and #7
        sta tmp2                ; (4 : il l'annonce, plus bas)
        pla
        asl a                   ; tendance * 16, signée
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
        lda tmp2                ; tendance à 4 (ou - 4) : « LEON / SERVICE LU ! »
        cmp #4
        bne @r0
        lda _cfg+CF_CHR,y
        asl a
        tay
        lda _char_name,y
        ldx _char_name+1,y
        jsr pushax
        lda #<s_lit
        ldx #>s_lit
        jsr pushax
        lda #90
        jsr _set_msg
@r0:    lda #0
        tax
        rts
