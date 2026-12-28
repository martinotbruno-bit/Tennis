; Royal Martinot — (4.00) commentaire de fin de match après une
; disqualification (banque 8), appelé par fin_quote_f (fquote.s) à la place
; du commentaire du score : tiré au hasard, rangée 9, centré au pixel près
; (phrases de longueur paire). A : sc_over (2 agression, 3 abus de raquette).
.export _dq_quote_f
.import _rand8, _txt_at, pusha
.importzp tmp1

.segment "BANK8"

_dq_quote_f:
        sta tmp1
        jsr _rand8
        and #3
        ldx tmp1
        cpx #3
        beq @say                ; abus de raquette : phrases 0 à 3
        cmp #3                  ; agression : 4 à 6 (3 tiré : 4 ; C = 1 : $FF + 4 + 1)
        bcc :+
        lda #$FF
:       adc #4
@say:   tax
        stx tmp1
        lda dq_x,x
        jsr pusha
        lda #9
        jsr pusha
        ldx tmp1
        lda dq_lo,x
        pha
        lda dq_hi,x
        tax
        pla
        jmp _txt_at

dq_x:   .byte 4, 5, 2, 4, 2, 5, 6
dq_lo:  .lobytes q0, q1, q2, q3, q4, q5, q6
dq_hi:  .hibytes q0, q1, q2, q3, q4, q5, q6
q0:     .byte "CARTON ROUGE AU FAUTIF !", 0
q1:     .byte "LES NERFS ONT CRAQUE !", 0
q2:     .byte "VICTOIRE SUR LE TAPIS VERT !", 0
q3:     .byte "TROP D'ECARTS DE TENUE !", 0
q4:     .byte "UN SCANDALE SANS PRECEDENT !", 0
q5:     .byte "LE FAIR-PLAY A PERDU !", 0
q6:     .byte "HONTE SUR LE COURT !", 0
