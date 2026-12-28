; Royal Martinot — survol du stade (3.51) : dessin du décor (banque 20,
; appelé par fly_build, écran coupé). Le stade est calculé tuile par tuile
; (fly_tile) sur 64 colonnes (écrans $2000 et $2400) et les rangées 4 à 29 ;
; une tuile n'est recalculée qu'aux colonnes où elle peut changer par rapport
; à celle de deux colonnes plus tôt (st_new : bords des zones et leur
; voisine ; les tribunes alternent deux tuiles), sinon elle est reprise
; (vram_buf + 126 : colonne paire, impaire ; tampon vide écran coupé).
; En assembleur : quelques trames au lieu d'une demi-seconde (C).
.export _fly_draw
.import _vram_buf
.importzp tmp1, tmp2, tmp3, tmp4

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007
TP        = _vram_buf + 126

T_FANA = $C0                    ; (T_FANB = $C1)
T_ROOF = $C2
T_ADT  = $C3
T_RULE = $C4
T_GRND = $C5                    ; + 1 ligne en haut (H), + 2 à gauche (V)
T_M    = $C9                    ; + 1 à gauche (MV)
T_N    = $CB
T_NH   = $CC
T_NM   = $CD
T_MVD  = $CF
T_MVU  = $D0
T_CD   = $D1                    ; (3.71) coin droit : ligne de fond du milieu de la tuile vers le bas
T_CU   = $CE                    ; ... du haut jusqu'au milieu (place de l'ancien coin en point)

.segment "BANK2"                 ; (4.00 : banque 2, la 20 pleine ; appelé par bank_call depuis fly.c)

; void fly_draw(void) ; tmp1 : rangée, tmp2 : colonne
_fly_draw:
        lda #4
        sta tmp1
@row:   lda #0
        sta tmp2
@col:   lda tmp2
        and #31
        bne @put
        bit PPUSTATUS           ; début d'écran : adresse $2000 / $2400 + 32 y
        lda tmp1
        lsr a
        lsr a
        lsr a
        ora #$20
        ldx tmp2
        beq :+
        ora #$04
:       sta PPUADDR
        lda tmp1
        asl a
        asl a
        asl a
        asl a
        asl a
        sta PPUADDR
@put:   lda tmp2
        lsr a
        lsr a
        lsr a
        tax
        lda tmp2
        and #7
        tay
        lda st_new,x
        and bits,y
        beq @same
        jsr fly_tile
        pha
        lda tmp2
        and #1
        tax
        pla
        sta TP,x
@same:  lda tmp2
        and #1
        tax
        lda TP,x
        sta PPUDATA
        inc tmp2
        lda tmp2
        cmp #64
        bne @col
        inc tmp1
        lda tmp1
        cmp #30
        bne @row
        rts

fan_t:  stx tmp3                ; tribunes : deux tuiles en damier
        tya
        eor tmp3
        and #1
        clc
        adc #T_FANA
        rts
ad_t:   lda #T_ADT
        rts

; tuile de la colonne tmp2, rangée tmp1 (voir fly.c : disposition du stade)
fly_tile:
        ldy tmp1
        ldx tmp2
        cpy #4
        bne :+
        lda #T_RULE
        rts
:       cpy #5
        bne :+
        lda #T_ROOF
        rts
:       cpy #28                 ; tribunes : rangées 6-9 et 28-29, virages
        bcs fan_t
        cpy #10
        bcc fan_t
        cpx #6
        bcc fan_t
        cpx #58
        bcs fan_t
        cpy #10                 ; panneaux : rangées 10 et 27, colonnes 6 et 57
        beq ad_t
        cpy #27
        beq ad_t
        cpx #6
        beq ad_t
        cpx #57
        beq ad_t
        lda #0
        sta tmp3                ; h : ligne en haut de la tuile (simple, médiane)
        sta tmp4                ; m : ligne au milieu de la tuile (double)
        ; (3.71) court descendu de 4 px, centré dans la surface (rangées 11
        ; à 26) : doubles au milieu des rangées 12 et 25, simples en haut
        ; des rangées 14 et 24, médiane en haut de la rangée 19, lignes de
        ; fond du milieu de la rangée 12 au milieu de la rangée 25
        cpx #18
        bcc @med
        cpx #46
        bcs @med
        cpy #12
        beq @m
        cpy #25
        beq @m
        cpy #14
        beq @h
        cpy #24
        bne @med
@h:     inc tmp3
        bne @med
@m:     inc tmp4
@med:   cpy #19                 ; médiane : haut de la rangée 19, colonnes 24 à 39
        bne @net
        cpx #24
        bcc @net
        cpx #40
        bcs @net
        inc tmp3
@net:   cpx #32                 ; filet : colonne 32, rangées 12 à 25
        bne @nonet
        cpy #12
        bcc @nonet
        cpy #26
        bcs @nonet
        lda #T_N
        ldx tmp3
        beq :+
        lda #T_NH
        rts
:       ldx tmp4
        beq :+
        lda #T_NM
:       rts
@nonet: cpx #18                 ; coins : à gauche, double et ligne de fond
        bne @cr
        cpy #12
        bne :+
        lda #T_MVD
        rts
:       cpy #25
        bne @bl0
        lda #T_MVU
        rts
@cr:    cpx #46                 ; à droite : la ligne de fond seule (la double s'arrête à la colonne 45)
        bne @svc0
        cpy #12
        bne :+
        lda #T_CD
        rts
:       cpy #25
        bne @bl0
        lda #T_CU
        rts
@svc0:  cpx #24                 ; lignes de service, entre les lignes de simple (rangées 14 à 23)
        beq @svc
        cpx #40
        bne @v0
@svc:   cpy #14
        bcc @v0
        cpy #24
        bcs @v0
        bcc @v1
@bl0:   cpy #13                 ; lignes de fond, rangées 13 à 24
        bcc @v0
        cpy #25
        bcs @v0
@v1:    lda #1
        bne @v
@v0:    lda #0
@v:     ldx tmp4
        beq :+
        clc                     ; M, MV
        adc #T_M
        rts
:       asl a                   ; surface + h + 2 v
        clc
        adc tmp3
        adc #T_GRND
        rts

st_new: .byte $C3, $01, $1C, $07, $07, $C7, $01, $0E
bits:   .byte $01, $02, $04, $08, $10, $20, $40, $80
