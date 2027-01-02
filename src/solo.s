; Royal Martinot — (4.02) page TON JOUEUR de l'entraînement sans adversaire
; (pick.c, draw_players) : le joueur seul, au centre. L'affiche VS le
; dessine à gauche (colonnes 0 à 11, rangées 3 à 22) : décalé de 10 colonnes
; (couleurs recopiées sur les colonnes d'attributs 2 à 5), le reste vidé ;
; le titre est recentré par pick.c.
; Rendu coupé (avant ppu_on). Banque 12.
.export _solo_shift
.importzp ptr1, tmp1, tmp2

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007

.segment "BANK12"

_solo_shift:
        lda #3
        sta tmp1
        lda #10                 ; le joueur et ses textes : 10 colonnes
        sta tmp2
@row:   jsr row
        inc tmp1
        lda tmp1
        cmp #23
        bne @row
        jmp attr

row:   lda tmp1                ; ptr1 = $2000 + rangée x 32
        lsr a
        lsr a
        lsr a
        ora #$20
        sta ptr1+1
        lda tmp1
        asl a
        asl a
        asl a
        asl a
        asl a
        sta ptr1
        bit PPUSTATUS
        ldx #11                 ; de droite à gauche : colonne x -> x + 8
@col:   lda ptr1+1
        sta PPUADDR
        txa
        ora ptr1
        sta PPUADDR
        lda PPUDATA             ; (lecture retardée d'un octet)
        lda PPUDATA
        tay
        lda ptr1+1
        sta PPUADDR
        txa
        clc
        adc tmp2
        ora ptr1
        sta PPUADDR
        sty PPUDATA
        dex
        bpl @col
        lda ptr1+1              ; colonnes 0 à décalage - 1 vidées
        sta PPUADDR
        lda ptr1
        sta PPUADDR
        ldx tmp2
        jsr zero
        lda ptr1+1              ; puis de 12 + décalage à 31
        sta PPUADDR
        lda tmp2
        clc
        adc #12
        tax
        ora ptr1
        sta PPUADDR
        txa
        eor #$FF
        sec
        adc #32
        tax
        jmp zero

attr:        ; attributs des rangées 4 à 23 (lignes 1 à 5 de la table) : les
        ; colonnes 0 à 2 du joueur ont la même couleur sur chaque ligne ;
        ; décalé de 10 colonnes, il couvre les colonnes 2 à 5 ; 0 et 1 : textes
        ldy #$C8
@att:   lda #$23
        sta PPUADDR
        sty PPUADDR
        lda PPUDATA
        lda PPUDATA
        tax
        lda #$23
        sta PPUADDR
        sty PPUADDR
        lda #$55
        sta PPUDATA
        sta PPUDATA
        stx PPUDATA
        stx PPUDATA
        stx PPUDATA
        stx PPUDATA
        tya
        clc
        adc #8
        tay
        cpy #$F0
        bne @att
        rts

zero:   lda #0
:       sta PPUDATA
        dex
        bne :-
        rts
