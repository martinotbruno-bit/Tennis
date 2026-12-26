; Royal Martinot — (3.96) « BALLE DE SET » et « BALLE DE MATCH » plus
; visibles : à l'annonce (set_msg, ptmsg.c, texte centré sur 14 cases), le
; public se tait et une note monte ; puis l'annonce clignote, toutes les
; 16 trames, tant qu'elle est affichée. Appelée par decor_tick (extra2.c,
; banque 30 ; ici banque 26) à chaque trame hors de l'échange ; en assembleur : la version
; C faisait 108 octets.
.export _msg_blink
.import _msg_timer, _msg1, _sign_nt, _sfx_hush, _sfx_fw_launch, _vbuf_text
.import pusha, pushax

.segment "BANK26"

_msg_blink:
    lda _msg_timer
    beq @r
    lda _msg1+10            ; « BALLE DE SET » (une case à gauche)
    cmp #'S'
    bne @m
    lda _msg1+7
    cmp #'D'
    beq @ok
@m: lda _msg1+9             ; « BALLE DE MATCH » (14 lettres)
    cmp #'M'
    bne @r
    lda _msg1+6
    cmp #'D'
    bne @r
@ok:
    lda _msg_timer
    cmp #69                 ; (set_msg : 70, une trame décomptée)
    bne @n
    jsr _sfx_hush
    jsr _sfx_fw_launch
@n: lda _msg_timer
    and #15
    bne @r
    lda _sign_nt            ; colonne des annonces (extras.c) : 11 avec un panneau de club, sinon 9
    beq :+
    lda #2
:   clc
    adc #9
    jsr pusha
    lda #2
    jsr pusha
    lda _msg_timer
    and #16
    beq @show
    lda #<empty
    ldx #>empty
    bne @p
@show:
    lda #<_msg1
    ldx #>_msg1
@p: jsr pushax
    lda #14
    jmp _vbuf_text
@r: rts
empty: .byte 0
