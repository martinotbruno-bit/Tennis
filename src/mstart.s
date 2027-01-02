; Royal Martinot — (4.03b) début du match : règles, IA adaptative remise à
; zéro, CAMERA FIXE. Déplacé de match_start (game.c) : la banque 0 est
; pleine. En assembleur : en C, deux fois et demie plus long. Banque 15.

.export _match_init
.import _hl_fin, _spn, _split_c, _npl, _tr_wait, _rules_init, _rand8, pusha
.import _ad_l, _ad_r, _ad_net, _ad_n, _ai_bias_n, _cfg, _cam_on, _cam_fix, _sc_swap
.importzp tmp1

CF_DOUBLES = 1
CF_CTRL    = 2
CF_SETS    = 16
CF_GAMES   = 17
CF_DEMO    = 20
CTRL_CPU   = 2

.segment "BANK15"
; équipe X (0 ou 1) : humaine ? -> A = 1 ou 0
human:  lda #0
        ldy _cfg+CF_CTRL,x
        cpy #CTRL_CPU
        bne @y
        ldy _cfg+CF_DOUBLES
        beq @n
        ldy _cfg+CF_CTRL+2,x
        cpy #CTRL_CPU
        beq @n
@y:     lda #1
@n:     rts

_match_init:
        lda #0
        sta _hl_fin
        sta _spn
        sta _split_c
        sta _tr_wait
        sta _cam_fix
        ldx #1
@z:     sta _ad_l,x
        sta _ad_r,x
        sta _ad_net,x
        sta _ad_n,x
        dex
        bpl @z
        lda #$FF
        sta _ai_bias_n
        sta _ai_bias_n+1
        lda #2                  ; npl : 4 en double, 2 en simple
        ldx _cfg+CF_DOUBLES
        beq :+
        asl a
:       sta _npl
        lda _cfg+CF_SETS        ; rules_init(sets, jeux, 1er serveur : au hasard en match, 1 sinon)
        jsr pusha
        lda _cfg+CF_GAMES
        jsr pusha
        lda #1
        ldx _cfg                ; (GM_MATCH = 0)
        bne :+
        jsr _rand8
        and #1
:       jsr _rules_init
        ; (3.47) CAMERA FIXE : en match, un seul camp humain ; il est en bas
        lda _cam_on
        beq @r
        lda _cfg
        ora _cfg+CF_DEMO
        bne @r
        ldx #0
        jsr human
        sta tmp1
        inx
        jsr human
        cmp tmp1
        beq @r
        lda #1
        sta _cam_fix
        eor tmp1                ; sc_swap = !humain(équipe 0)
        sta _sc_swap
@r:     rts
