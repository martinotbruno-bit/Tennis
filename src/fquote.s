; Royal Martinot — (3.96) commentaire de fin de match, sous « JEU SET ET
; MATCH » (fincard.c) : une phrase selon le score, rangée 9, écrite avant
; l'écran doré (results_screen, screens.c) ; fin_card_f efface les rangées
; 0 à 9 en partant. Banque 20, en assembleur (la version C : 440 octets).
;   aucun jeu perdu                    QUELLE DEMONSTRATION !
;   le perdant a pris des sets, et     SUSPENSE FOU !
;   il manquait un set (set décisif)
;   un set joué au jeu décisif         AU BOUT DU JEU DECISIF !
;   aucun set perdu, au plus 2 jeux    UNE VICTOIRE NETTE !
;   cédés par set
;   sinon                              BELLE VICTOIRE !
.export _fin_quote_f
.import _cer_skip, _sc_sets, _sc_hist, _sc_games_per_set, _txt_at, _comp_l1, pusha, _sc_over, _dq_quote_f, _far_call1
.importzp _fc_bank, _fc_fn

q_w  = _comp_l1 + 4             ; (comp_l1 : tampon libre à la fin du match ; fincard.c en prend les octets 0 à 3)
q_l  = _comp_l1 + 5
q_lg = _comp_l1 + 6
q_tb = _comp_l1 + 7
q_t2 = _comp_l1 + 8

.segment "BANK20"

_fin_quote_f:
    ldx _cer_skip
    beq :+
    rts
:   ldx _sc_over                ; (4.00) disqualification : un commentaire au hasard (dqquote.s, banque 8)
    cpx #2
    bcc @norm
    lda #8
    sta _fc_bank
    lda #<_dq_quote_f
    sta _fc_fn
    lda #>_dq_quote_f
    sta _fc_fn+1
    txa
    ldx #0
    jmp _far_call1
@norm:
    sta q_w
    eor #1
    sta q_l
    lda #0
    sta q_lg
    sta q_tb
    lda _sc_games_per_set
    asl a
    sec
    adc #0                      ; 2 x jeux par set + 1 : set au jeu décisif (7-6)
    sta q_t2
    lda _sc_sets
    clc
    adc _sc_sets+1
    asl a                       ; 2 x sets joués : fin de sc_hist
    tax
@l: dex
    dex
    bmi @pick
    txa
    ora q_l
    tay
    lda _sc_hist,y
    clc
    adc q_lg
    sta q_lg
    lda _sc_hist,x
    clc
    adc _sc_hist+1,x
    cmp q_t2
    bne @l
    inc q_tb
    bne @l
@pick:
    ldy #0
    lda q_lg
    beq @say
    iny
    ldx q_l
    lda _sc_sets,x
    beq @nos
    clc
    adc #1
    ldx q_w
    cmp _sc_sets,x
    beq @say
@nos:
    iny
    lda q_tb
    bne @say
    iny
    ldx q_l
    lda _sc_sets,x
    bne @bel
    lda _sc_sets
    clc
    adc _sc_sets+1              ; (sets joués = sets du vainqueur)
    asl a
    cmp q_lg
    bcs @say                    ; jeux cédés <= 2 x sets
@bel:
    iny
@say:
    sty q_t2                    ; (pusha change Y)
    lda q_x,y
    jsr pusha
    lda #9
    jsr pusha
    ldy q_t2
    lda q_lo,y
    ldx q_hi,y
    jmp _txt_at

q_x:  .byte 5, 9, 4, 6, 8             ; (3.98 : phrases de longueur paire, centrées au pixel près)
q_lo: .lobytes s0, s1, s2, s3, s4
q_hi: .hibytes s0, s1, s2, s3, s4
s0: .byte "QUELLE DEMONSTRATION !", 0
s1: .byte "SUSPENSE FOU !", 0
s2: .byte "AU BOUT DU JEU DECISIF !", 0
s3: .byte "UNE VICTOIRE NETTE !", 0
s4: .byte "BELLE VICTOIRE !", 0
