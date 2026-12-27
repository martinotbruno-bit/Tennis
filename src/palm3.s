; Royal Martinot — (3.97) palmarès et fin de compétition, banque 13 (place
; libérée par le jeu de tuiles 1, lu dans les tuiles d'origine).
;
; h2h_rows (page ADVERSAIRES 2/2, lastm.c) : l'adversaire préféré (le plus
; battu ; à égalité, le moins de défaites) et la bête noire (celui qui vous
; bat le plus, avec plus de défaites que de victoires ; à égalité, le moins
; de victoires), d'après les face-à-face (sw_h2h, stats.c : victoires << 4
; | défaites), rangées 18 et 19 : « PREFERE :    LOLA (5-1) ».
.export _h2h_rows
.import _sw_h2h, _txt_at, _team_label, _comp_l1, pusha
.importzp tmp1, tmp2, tmp3, tmp4, ptr1, ptr2

NCH = 21
LB  = _comp_l1                  ; (tampon des libellés : nom et bilan ; LB+26, LB+27 : rangée, personnage)
R_Y = LB + 26
R_K = LB + 27

.segment "BANK13"

_h2h_rows:
    lda #0
    sta tmp1                    ; victoires du préféré
    sta tmp3                    ; victoires de la bête noire
    sta tmp4                    ; défaites de la bête noire
    lda #$FF
    sta ptr1                    ; préféré
    sta ptr1+1                  ; bête noire
    lda _sw_h2h
    cmp #'H'
    bne @done
    ldx #0
@l: lda _sw_h2h+1,x
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta ptr2                    ; w
    pla
    and #15
    sta ptr2+1                  ; l
    lda ptr2                    ; préféré : w > 0, plus de victoires, ou autant et moins de défaites
    beq @nb
    cmp tmp1
    bcc @nb
    bne @sf
    lda ptr2+1
    cmp tmp2
    bcs @nb
@sf:stx ptr1
    lda ptr2
    sta tmp1
    lda ptr2+1
    sta tmp2
@nb:lda ptr2                    ; bête noire : l > w, plus de défaites, ou autant et moins de victoires
    cmp ptr2+1
    bcs @nx
    lda ptr2+1
    cmp tmp4
    bcc @nx
    bne @sb
    lda ptr2
    cmp tmp3
    bcs @nx
@sb:stx ptr1+1
    lda ptr2+1
    sta tmp4
    lda ptr2
    sta tmp3
@nx:inx
    cpx #NCH
    bne @l
@done:
    lda ptr1+1
    pha
    lda ptr1
    sta R_K
    ldy #18
    lda #<s_pref
    ldx #>s_pref
    jsr row
    pla
    sta R_K
    ldy #19
    lda #<s_bete
    ldx #>s_bete
    ; (suite)

; libellé A/X en colonne 2, rangée Y, puis le personnage R_K et son bilan
; en colonne 15 (« - » : aucun)
row:
    sty R_Y
    pha
    txa
    pha
    lda #2
    jsr pusha
    lda R_Y
    jsr pusha
    pla
    tax
    pla
    jsr _txt_at
    lda R_K
    cmp #NCH
    bcs @dash
    jsr pusha
    lda #255
    jsr pusha
    lda #<LB
    ldx #>LB
    jsr _team_label
    ldy #0
@e: lda LB,y
    beq @f
    iny
    bne @e
@f: lda #' '
    sta LB,y
    iny
    lda #'('
    sta LB,y
    iny
    ldx R_K
    lda _sw_h2h+1,x
    lsr a
    lsr a
    lsr a
    lsr a
    jsr dec2
    lda #'-'
    sta LB,y
    iny
    ldx R_K
    lda _sw_h2h+1,x
    and #15
    jsr dec2
    lda #')'
    sta LB,y
    iny
    lda #0
    sta LB,y
    lda #<LB
    ldx #>LB
    bne @put
@dash:
    lda #<s_dash
    ldx #>s_dash
@put:
    pha
    txa
    pha
    lda #15
    jsr pusha
    lda R_Y
    jsr pusha
    pla
    tax
    pla
    jmp _txt_at

; A (0 à 15) en décimal dans LB,Y
dec2:
    cmp #10
    bcc @o
    pha
    lda #'1'
    sta LB,y
    iny
    pla
    sbc #10
@o: ora #'0'
    sta LB,y
    iny
    rts

s_pref: .byte "PREFERE :", 0
s_bete: .byte "BETE NOIRE :", 0
s_dash: .byte "-", 0
