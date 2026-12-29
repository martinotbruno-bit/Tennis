; Royal Martinot — (4.01) coups spéciaux gagnants, statistiques de fin de match.
; st_spc[équipe] : points gagnés directement par une cuillère (4 bits bas)
; et par un entre-jambes (4 bits hauts), plafonnés à 15 ; RAM interne (les
; 2 derniers octets libres ; rien de sauvegardé). Remis à zéro par
; rain_reset (rain.c, appelé par match_reset). En assembleur, banque 12 :
; les banques de highlight.c et de train.c étaient pleines.
;   spc_note : fin du point (hl_select, highlight.c, avant que hl_sk = 5 ne
;              devienne 3) : coup gagnant (hl_sok), service amorti (hl_sk 2,
;              bspin SPIN_DROP) ou entre-jambes (hl_sk 5), joueur hl_sp
;   spc_txt_f : écran des résultats, la ligne qui alterne en bas (res_alt_f,
;              palbank.c), 4e tour, s'il y en a eu
.export _spc_note, _spc_txt_f, _st_spc
.import _hl_sok, _hl_sk, _hl_sp, _bspin
.importzp ptr1, tmp1

.segment "BSS"
_st_spc: .res 2

.segment "BANK12"
_spc_note:
        lda _hl_sok
        beq @r
        lda _hl_sp
        and #1
        tax
        lda _hl_sk
        cmp #5
        beq @tw
        cmp #2
        bne @r
        lda _bspin
        cmp #3                  ; (SPIN_DROP)
        bne @r
        lda _st_spc,x
        and #15
        cmp #15
        beq @r
        inc _st_spc,x
@r:     rts
@tw:    lda _st_spc,x
        cmp #$F0
        bcs @r
        adc #16                 ; (C = 0)
        sta _st_spc,x
        rts

; u16 spc_txt_f(char *d) : « CUILLERES 1-0 ENTRE-JAMBES 0-2 » (équipe 1 -
; équipe 2 ; « + » au-delà de 9), 30 lettres ; rend la longueur
_spc_txt_f:
        sta ptr1
        stx ptr1+1
        ldy #0
:       lda lbl,y
        beq :+
        sta (ptr1),y
        iny
        bne :-
:       ldy #10                 ; « CUILLERES » : 10 lettres
        ldx #0                  ; 4 bits bas
        jsr pair
        ldy #27
        ldx #4                  ; 4 bits hauts
        jsr pair
        lda #30
        ldx #0
        rts
pair:   stx tmp1                ; chiffres de l'équipe 1, « - », équipe 2, en Y
        lda _st_spc
        jsr nib
        sta (ptr1),y
        iny
        iny
        lda _st_spc+1
        jsr nib
        sta (ptr1),y
        rts
nib:    ldx tmp1
        beq :++
:       lsr a
        dex
        bne :-
:       and #15
        cmp #10                 ; chiffre, « + » au-delà de 9
        bcs :+
        adc #'0'
        rts
:       lda #'+'
        rts

.segment "RODATA12"
lbl:    .byte "CUILLERES 0-0 ENTRE-JAMBES 0-0", 0
