; Royal Martinot — (4.01) succès « coup entre les jambes » : premier point
; gagné par un joueur humain sur un coup entre les jambes (hl_select,
; highlight.c). Pas de place nouvelle dans la sauvegarde : bits libres de
; l'octet des drapeaux NOUVEAU du bloc SAVEBR (best.s), bp[PN] : $40 réussi,
; $80 fanfare due (sv_after_match, stats.c), avec $20, NOUVEAU en page 12.
; tw_row : ligne du succès sur la page DÉFIS 3/3 (fin de d3_page, palm3.s,
; à la place de l'appel direct de honor_row), puis le titre honorifique.
.export _tw_row
.import _bp, _txt_at, pusha, _bank_call, _honor_row
.importzp tmp1

PN = 2 + 21                     ; drapeaux (best.s)
ROW = 19

.segment "BANK12"
_tw_row:
        lda #3
        jsr pusha
        lda #ROW
        jsr pusha
        lda #<s_tw
        ldx #>s_tw
        jsr _txt_at
        lda #0                  ; tmp1 : 1 si réussi (bloc valide)
        sta tmp1
        lda _bp
        cmp #'B'
        bne @p
        lda _bp+PN
        and #$40
        beq @p
        inc tmp1
@p:     lda #29                 ; « - » en colonne 29, « OK » en 28 (comme les défis)
        sec
        sbc tmp1
        jsr pusha
        lda #ROW
        jsr pusha
        lda tmp1
        bne @ok
        lda #<s_dash
        ldx #>s_dash
        bne @w
@ok:    lda #<s_ok
        ldx #>s_ok
@w:     jsr _txt_at
        lda #20                 ; rangée 17 : le titre honorifique (honor.s, banque 20)
        jsr pusha
        lda #<_honor_row
        ldx #>_honor_row
        jmp _bank_call

s_tw:   .byte "BONUS : ENTRE LES JAMBES", 0
s_ok:   .byte "OK", 0
s_dash: .byte "-", 0
