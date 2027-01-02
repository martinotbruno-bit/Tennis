; Royal Martinot — (3.94b) saison mondiale (banque 25) : la une du journal
; après un Chelem gagné (gmnews.c, gmnews3.c, newsart.c) et la météo des
; étapes (ptmsg.c ; sea_wx_f, banque 9). En assembleur : en C, le double
; de place.
;
; u16 sea_news_f(u16 i) :
;   0 : gros titre « CHELEM DE MAI ! » (comp_l2, rendu)
;   5 : « CHELEM MAI » (colonne de 16 signes ; comp_l2, rendu)
;   1 à 4 : l'article du bas, rangée 24 + i : les points gagnés, le nouveau
;       rang, l'étape (ou la fin de la saison), rien ; rend 0 hors de la
;       saison mondiale (newsart.c écrit alors son article)
; u16 sea_wx_f(u16 a) (banque 9 ; a & 2 : une compétition) : météo : avril (étape 3), dehors, une
;   chance sur deux de pluie ; août (étape 6), de jour : la canicule (la
;   fatigue en jeu dès 5 frappes : cfg.fatigue = 5, le seuil)

.export _sea_news_f, _sea_wx_f, _pod_fix
.import _c_pl, _c_pl2, _c_pod
.importzp _HM, _c_hc
.import _sea_f, _sea_cal_f, _sea_gain_f, _far_call1, _rand8, _vbuf_text, _cfg, _comp_l2, _opt_val, pusha, pushax
.importzp _fc_bank, _fc_fn, _c_nh, _c_me, tmp1, tmp2, tmp3, tmp4

CFG_COND = 15                   ; (champs de MatchCfg, game.h)
CFG_ENV  = 18
CFG_FAT  = 27

.segment "RODATA25"
; mois des étapes, puis les gabarits (# : le nombre, $ : le mois), à la suite
T:      .byte "JANVIER",0,"FEVRIER",0,"MARS",0,"AVRIL",0,"MAI",0,"JUIN",0,"AOUT",0,"SEPTEMBRE",0
        .byte "CHELEM DE $ !",0,"+# PTS MONDIAL",0,"RANG MONDIAL : #E",0
        .byte "ETAPE # SUR 8.",0,0,"CHELEM $",0,"SAISON FINIE : #E !",0
P10:    .byte <10000, <1000, <100, <10, <1
P10H:   .byte >10000, >1000, >100, >10, >1

.segment "MENUBUF"
st:     .res 1                  ; étape qui vient de finir (0 à 7)
op:     .res 1
val:    .res 2
sy:     .res 1

.segment "BANK25"
; A/X = arg ; X:A rendus
fc:     sty _fc_bank
        jmp _far_call1
; étape en cours (sea_cal_f 6)
cal6:   lda #<_sea_cal_f
        sta _fc_fn
        lda #>_sea_cal_f
        sta _fc_fn+1
        lda #6
        ldx #0
        ldy #4
        jsr fc
        sta st
        rts
; Y = n : rend Y = index du n-ième texte de T
nth:    tya
        tax
        ldy #0
@n:     dex
        bmi @r
@s:     lda T,y
        iny
        cmp #0
        bne @s
        beq @n
@r:     rts

_sea_news_f:
        sta op
        jsr cal6                ; étape en cours
        ldy op                  ; (article hors de la saison : rien)
        beq @txt
        ldy _opt_val+25
        bne @txt
        tya
        tax
        rts

@txt:   clc
        adc #7
        and #7
        sta st
        ldx #0                  ; (sea_f +0x100 : le vainqueur, à deux)
        lda _c_nh
        cmp #2
        bcc :+
        ldx _c_me
:       lda op
        cmp #1
        bne @r2
        lda #<_sea_gain_f
        sta _fc_fn
        lda #>_sea_gain_f
        sta _fc_fn+1
        lda #1
        ldx #4
        ldy #4
        bne @call
@r2:    cmp #2
        beq @rk
        cmp #3
        bne @fmt
        lda #4                  ; fin de saison ? (sea_f 4 : le rang final, ou 0)
        bne @sf
@rk:    lda #2
@sf:    pha
        lda #<_sea_f
        sta _fc_fn
        lda #>_sea_f
        sta _fc_fn+1
        pla
        ldy #6
@call:  jsr fc
        sta val
        stx val+1
        lda op
        cmp #3
        bne @fmt
        lda val
        ora val+1
        beq @step
        lda #6                  ; « SAISON FINIE AU … »
        sta op
        bne @fmt
@step:  ldx st                  ; « ÉTAPE n SUR 8 »
        inx
        stx val

; gabarit 8 + op dans comp_l2 ; tmp1 = index de sortie, tmp2 = index du gabarit
@fmt:   lda op
        clc
        adc #8
        tay
        jsr nth
        sty tmp2
        lda #0
        sta tmp1
@lp:    ldy tmp2
        lda T,y
        beq @end
        inc tmp2
        cmp #'$'
        beq @mo
        cmp #'#'
        beq @nb
        jsr out
        jmp @lp
@mo:    ldy st
        jsr nth
@m1:    lda T,y
        beq @lp
        jsr out
        iny
        bne @m1
@nb:    ldx #0                  ; décimal sans zéros de tête (tmp3 : chiffre déjà écrit)
        stx tmp3
@d0:    lda #'0'
        sta tmp4
@d1:    lda val                 ; val -= 10^x tant que possible
        sec
        sbc P10,x
        tay
        lda val+1
        sbc P10H,x
        bcc @d2
        sta val+1
        sty val
        inc tmp4
        bne @d1
@d2:    lda tmp4
        cpx #4
        beq @d3
        cmp #'0'
        bne @d3
        ldy tmp3
        beq @d4
@d3:    sta tmp3
        jsr out
@d4:    inx
        cpx #5
        bne @d0
        jmp @lp

@end:   ldy tmp1
        sta _comp_l2,y          ; (A = 0)
        tya                     ; (texte vide : rien à écrire)
        beq @ret
        lda op                  ; article (1 à 4, 6 -> rangée 27) : à l'écran
        beq @ret
        cmp #5
        beq @ret
        cmp #6
        bne :+
        lda #3
:       clc
        adc #24
        tax
        lda #2
        jsr pusha
        txa
        jsr pusha
        lda #<_comp_l2
        ldx #>_comp_l2
        jsr pushax
        lda tmp1
        jsr _vbuf_text
@ret:   lda #<_comp_l2
        ldx #>_comp_l2
        rts

; A -> comp_l2[tmp1++] (garde X et Y)
out:    sty sy
        ldy tmp1
        sta _comp_l2,y
        inc tmp1
        ldy sy
        rts

.segment "BANK9"
_sea_wx_f:
        and #2                  ; (bit 1 : en compétition, ptmsg.c)
        beq @x
        lda _opt_val+25
        beq @x
        jsr cal9
        cmp #3                  ; avril : pluie dehors, une fois sur deux
        bne @aou
        ldx _cfg+CFG_ENV
        cpx #2                  ; (ENV_HALL)
        beq @aou
        cpx #7                  ; (ENV_RAT)
        beq @aou
        jsr _rand8
        lsr a
        bcc @aou
        lda #2                  ; (COND_RAIN)
        sta _cfg+CFG_COND
@aou:   lda st
        cmp #6                  ; août, de jour : la canicule
        bne @x
        lda _cfg+CFG_COND
        bne @x
        lda #5                  ; (seuil de fatigue : 5 frappes, game.c)
        sta _cfg+CFG_FAT
@x:     rts
cal9:   lda #<_sea_cal_f
        sta _fc_fn
        lda #>_sea_cal_f
        sta _fc_fn+1
        lda #6
        ldx #0
        ldy #4
        sty _fc_bank
        jsr _far_call1
        sta st
        rts

; u16 pod_fix(u16) (banque 9 ; comp_podium, comp.c) : un autre joueur humain
; que le joueur 1 a gagné (son inscrit HM) ; les cérémonies montrent
; l'inscrit 0 : son personnage y passe (une fois : c_hc), celui du joueur 1
; à sa place, et les places du podium (c_pod) suivent
_pod_fix:
        ldx _HM
        beq @r
        ldy _c_me
        lda _c_hc,y
        cmp _c_pl
        beq @map                ; (déjà échangés)
        lda _c_pl
        ldy _c_pl,x
        sta _c_pl,x
        sty _c_pl
        lda _c_pl2
        ldy _c_pl2,x
        sta _c_pl2,x
        sty _c_pl2
@map:   ldy #2
@l:     lda _c_pod,y
        cmp _HM
        bne @n0
        lda #0
        beq @st
@n0:    cmp #0
        bne @st
        lda _HM
@st:    sta _c_pod,y
        dey
        bpl @l
@r:     rts
