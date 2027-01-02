; Royal Martinot — (3.96) titre honorifique selon les défis réussis (32 :
; 16 du bloc carrière, sw_car[9..10], 8 du bloc SAVEACH, sa[2], et (3.97)
; 8 de d3, palm3.s) : 0 à 7 DÉBUTANT, 8 à 15 CONFIRMÉ, 16 à 25 PRO, 26 à
; 32 LÉGENDE.
; honor_f rend le texte (A/X) ; honor_fb le copie au début de comp_l1
; (fb de side_text, career.c : écran de présentation, sous un joueur
; humain ; la banque 20 n'est plus là quand le texte s'écrit) ; honor_row l'écrit en rangée 17 de la
; page 10 du palmarès, avec le nombre (suc_page, succes2.s). Banque 20.
.export _honor_fb, _honor_row
.import _sa, _d3, _sw_car, _deco_str, _txt_at, pusha, _comp_l1
.importzp ptr1

NCH  = 21
SA_N = 3 + 2 * NCH
NB = _deco_str + 16             ; (chiffres : fin du tampon du titre, libre au palmarès)

.segment "WBSS"
h_c:    .res 1
h_d:    .res 1
h_n:    .res 1

.segment "BANK20"

_honor_f:
    lda #0
    sta h_n
    lda _sa                     ; bloc SAVEACH valide (signature, somme : comme sa_sum, succes.s) ?
    cmp #'S'
    bne @car
    lda _sa+1
    cmp #'U'
    bne @car
    lda #$5A
    ldx #0
@l: cmp #$80
    rol a
    eor _sa,x
    inx
    cpx #SA_N
    bne @l
    cmp _sa+SA_N
    bne @car
    lda _sa+2
    sta h_c
    lda _d3                     ; (3.97) et 25 à 32 (palm3.s : validés après ce bloc, toujours valide alors)
    sta h_d
    jsr pop16                   ; défis 17 à 24
@car:
    lda _sw_car
    cmp #'C'
    bne @t
    lda _sw_car+9
    sta h_c
    lda _sw_car+10
    sta h_d
    jsr pop16                   ; défis 1 à 16
@t: lda h_n
    ldx #3
@s: cmp h_min-1,x
    bcs @h
    dex
    bne @s
@h: lda h_lo,x
    pha
    lda h_hi,x
    tax
    pla
    rts

_honor_fb:
    jsr _honor_f
    sta ptr1
    stx ptr1+1
    ldy #0
@l: lda (ptr1),y
    beq @e
    sta _comp_l1,y
    iny
    bne @l
@e: rts

; h_n += bits à 1 de h_c, h_d
pop16:
    ldx #16
@c: lsr h_d
    ror h_c
    bcc :+
    inc h_n
:   dex
    bne @c
    rts

; texte A/X en colonne Y, rangée 17
txt17:
    pha
    txa
    pha
    tya
    jsr pusha
    lda #17
    jsr pusha
    pla
    tax
    pla
    jmp _txt_at

_honor_row:
    ldy #3
    lda #<s_tit
    ldx #>s_tit
    jsr txt17
    jsr _honor_f
    ldy #11
    jsr txt17
    lda h_n                     ; « n/24 »
    ldx #'0'-1
:   inx
    sec
    sbc #10
    bcs :-
    adc #10+'0'
    cpx #'0'
    bne :+
    ldx #' '
:   stx NB
    sta NB+1
    ldx #4
:   lda s_24-1,x
    sta NB+1,x
    dex
    bne :-
    ldy #24
    lda #<NB
    ldx #>NB
    jmp txt17

s_tit:  .byte "TITRE :", 0
s_24:   .byte "/32", 0
h_min:  .byte 8, 16, 26
h_lo:   .lobytes h_0, h_1, h_2, h_3
h_hi:   .hibytes h_0, h_1, h_2, h_3
h_0:    .byte "DEBUTANT", 0     ; (police sans accents : accents.py ne traite que le C)
h_1:    .byte "CONFIRME", 0
h_2:    .byte "PRO", 0
h_3:    .byte "LEGENDE", 0
