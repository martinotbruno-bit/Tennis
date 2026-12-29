; Royal Martinot — (4.00) banque 20 : titre de la disqualification (déplacé
; de dq.s, banque 15 pleine), « AGRESSION VIOLENTE » (sc_over 2) ou « ABUS
; DE RAQUETTE » (sc_over 3, 5e abus : pen.c)
.import _sc_over
.segment "BANK12"                ; (4.01 : banque 12 ; 20 en 4.00)

; (3.98) titre de la disqualification (cut_build, rendu coupé) : deux lignes
; dans le fond, rangées 2 et 3, centrées ; lettres : l'alphabet chargé en
; tuiles $B6 à $CF (cut_build) ; espace : la trame du décor ($FB)
.export _dq_title
.repeat 26, I
        .charmap $41 + I, $B6 + I
.endrep
.charmap $20, $FB
dq_txt: .byte $48, "DISQUALIFIE POUR", 0     ; (adresse basse en $20xx ; 0 : fin)
        .byte $67, "AGRESSION VIOLENTE", 0, 0
dq_t3:  .byte $48, "DISQUALIFIE POUR", 0     ; (4.00) sc_over 3 : abus de raquette répétés
        .byte $68, "ABUS DE RAQUETTE", 0, 0
.repeat 26, I                   ; (table rétablie pour la suite)
        .charmap $41 + I, $41 + I
.endrep
.charmap $20, $20
_dq_title:
        ldy #0
        lda _sc_over
        cmp #3
        bne @a
        ldy #dq_t3 - dq_txt
@a:     ldx dq_txt,y
        beq @r
        lda #$20
        sta $2006
        stx $2006
        iny
@c:     lda dq_txt,y
        iny
        tax
        beq @a
        sta $2007
        bne @c
@r:     rts

