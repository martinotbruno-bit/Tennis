; Royal Martinot — (3.95) page 10 du palmarès : DEFIS 2/2, les défis 17 à
; 24 (bloc SAVEACH, succes.s ; banque 29, la banque 10 est pleine).
; Appelé par defis_build (defis.c), rendu coupé.
.export _suc_page
.import _sa, _deco_str, _txt_at, pusha, _bank_call, _honor_row, pg_d3, _d3_page

NCH  = 21
SA_N = 3 + 2 * NCH
NB = _deco_str + 16             ; (chiffre : fin du tampon du titre, libre au palmarès)

.segment "WBSS"
p_i:    .res 1
p_c:    .res 1
p_n:    .res 1
p_y:    .res 1

.segment "BANK29"

; texte A/X en colonne Y (rangée p_y)
txt_at_y:
    pha
    txa
    pha
    tya
    jsr pusha
    lda p_y
    jsr pusha
    pla
    tax
    pla
    jmp _txt_at

_suc_page:
    lda pg_d3                   ; (3.97) page 12, DÉFIS 3/3 (pal_remap, palm3.s, banque 13)
    beq @d2
    lda #13
    jsr pusha
    lda #<_d3_page
    ldx #>_d3_page
    jmp _bank_call
@d2:lda #0
    sta p_c
    lda _sa                     ; bloc valide (signature, somme : comme sa_sum, succes.s) ?
    cmp #'S'
    bne @inv
    lda _sa+1
    cmp #'U'
    bne @inv
    lda #$5A
    ldx #0
@l: cmp #$80
    rol a
    eor _sa,x
    inx
    cpx #SA_N
    bne @l
    cmp _sa+SA_N
    bne @inv
    lda _sa+2
    sta p_c                     ; défis réussis
@inv:
    lda #5
    sta p_y
    ldy #3
    lda #<s_def2
    ldx #>s_def2
    jsr txt_at_y
    lda #0
    sta p_n
    sta p_i
@dl:
    lda p_i
    clc
    adc #7
    sta p_y
    asl a
    tax
    ldy #3
    lda sd_tab-14,x             ; (p_y x 2 : table décalée de 7 entrées)
    pha
    lda sd_tab-13,x
    tax
    pla
    jsr txt_at_y
    ldy #29
    lsr p_c
    bcc @no
    inc p_n
    dey
    lda #<s_ok
    ldx #>s_ok
    bne @put
@no:
    lda #<s_dash
    ldx #>s_dash
@put:
    jsr txt_at_y
    inc p_i
    lda p_i
    cmp #8
    bne @dl
    lda #5                      ; « RÉUSSIS : n/8 »
    sta p_y
    ldy #17
    lda #<s_reu
    ldx #>s_reu
    jsr txt_at_y
    lda p_n
    ora #'0'
    sta NB
    lda #'/'
    sta NB+1
    lda #'8'
    sta NB+2
    lda #0
    sta NB+3
    ldy #27
    lda #<NB
    ldx #>NB
    jsr txt_at_y
    lda #20                     ; (3.96) rangée 17 : le titre honorifique (honor.s, banque 20)
    jsr pusha
    lda #<_honor_row
    ldx #>_honor_row
    jmp _bank_call

sd_tab: .addr s_d0, s_d1, s_d2, s_d3, s_d4, s_d5, s_d6, s_d7
s_d0:   .byte "10 VICTOIRES", 0
s_d1:   .byte "50 VICTOIRES", 0
s_d2:   .byte "100 MATCHS JOUES", 0
s_d3:   .byte "20 COUPS GAGNANTS/MATCH", 0
s_d4:   .byte "GAGNER AVEC 6 JOUEURS", 0
s_d5:   .byte "GAGNER AVEC 21 JOUEURS", 0
s_d6:   .byte "SET SANS CEDER UN JEU", 0
s_d7:   .byte "MATCH SANS CEDER UN JEU", 0
s_def2: .byte "DEFIS 2/3", 0
s_reu:  .byte "REUSSIS :", 0
s_ok:   .byte "OK", 0
s_dash: .byte "-", 0
