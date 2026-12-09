; Remise des prix, gros plan (podium.c, banque 8 pleine) : le décor du court
; autour du podium, dessiné après les tribunes de côté (pod_extra_build) :
;  - rangées 0 à 2 : tribunes pleines (tuiles du public $B1, $B2, animées par
;    pod_extra_tick : assis, puis debout, bras levés, qui applaudissent) ;
;  - rangées 3 et 7 : filets du bandeau des textes (rangées 4 et 6), comme
;    les bandeaux du match ;
;  - rangée 8 et 9 : ramasseurs de balles et deux juges de ligne alignés
;    sur la ligne de fond (couloirs, croisements) ;
;  - rangée 10 : ligne de service, poteaux ; rangée 11 : le filet tendu
;    entre ses poteaux (sur les lignes de double), derrière le podium ; à
;    droite, la chaise d'arbitre (colonne 30, rangées 8 à 11 ; la colonne 31
;    est souvent hors de l'écran du téléviseur) ;
;  - lignes de côté (couloirs, colonnes 2, 4, 27, 29) jusqu'en bas ;
;  - rangée 25 : tapis rouge au pied des marches.
; Palette 0 du décor : surface, gris, rouge foncé (marches, tapis, sièges),
; blanc (noir sur les surfaces claires). Tuiles $01 à $0B de la table du
; décor (inutilisées par cet écran ; chr_reload les rétablit ensuite).
; Rendu coupé, PPU écrit directement. En assembleur : tuiles, tribunes et
; lignes de côté en banque 26, morceaux de rangées en banque 13 (place).

.export _pod_decor
.import pusha, _bank_call
.importzp tmp1, tmp2

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007

T_NET  = $01
T_POST = $02
T_UMP  = $03
T_SEAT = $04
T_LAD  = $05
T_KID  = $06
T_LEGS = $07
T_CROS = $08
T_CARP = $09
T_TL   = $0A
T_TR   = $0B
T_HL   = $AD
T_VL   = $AE
T_CTL  = $AF
T_CTR  = $B0
T_FAN  = $B1

.segment "RODATA26"

; plan 0 puis plan 1 de chaque tuile
dc_chr:
        .byte $FF,$AA,$55,$AA,$55,$AA,$55,$FF ; filet : bande blanche, mailles
        .byte $FF,$00,$00,$00,$00,$00,$00,$00
        .byte $18,$00,$00,$00,$00,$00,$00,$00 ; poteau
        .byte $18,$18,$18,$18,$18,$18,$18,$18
        .byte $18,$18,$18,$18,$00,$00,$00,$00 ; arbitre, juge : tête, veste
        .byte $00,$00,$3C,$7E,$7E,$7E,$7E,$3C
        .byte $00,$FF,$42,$42,$5A,$42,$42,$FF ; arbitre assis sur la chaise
        .byte $3C,$00,$18,$18,$00,$00,$00,$00
        .byte $42,$7E,$42,$42,$7E,$42,$42,$7E ; échelle de la chaise
        .byte $00,$00,$00,$00,$00,$00,$00,$00
        .byte $00,$18,$18,$3C,$7E,$7E,$3C,$00 ; ramasseur : tête, maillot
        .byte $00,$00,$00,$3C,$7E,$7E,$3C,$3C
        .byte $00,$24,$24,$FF,$FF,$24,$24,$00 ; jambes devant la ligne de fond
        .byte $3C,$00,$00,$FF,$FF,$00,$00,$66
        .byte $18,$18,$18,$FF,$FF,$18,$18,$18 ; croisement de lignes
        .byte $18,$18,$18,$FF,$FF,$18,$18,$18
        .byte $FF,$00,$24,$00,$00,$48,$00,$FF ; tapis rouge, bords gris
        .byte $00,$FF,$DB,$FF,$FF,$B7,$FF,$00
        .byte $00,$00,$00,$FF,$FF,$01,$01,$01 ; ligne de service : T central (moitié gauche)
        .byte $00,$00,$00,$FF,$FF,$01,$01,$01
        .byte $00,$00,$00,$FF,$FF,$80,$80,$80 ; (moitié droite)
        .byte $00,$00,$00,$FF,$FF,$80,$80,$80
DC_CHR_N = * - dc_chr

; colonnes des lignes de côté (rangées 10 à 29)
dc_vcol: .byte 2, 4, 27, 29

; void pod_decor(void)
_pod_decor:
        bit PPUSTATUS
        lda #$00                ; tuiles $01 à $0B ($0010)
        sta PPUADDR
        lda #$10
        sta PPUADDR
        ldx #0
:       lda dc_chr,x
        sta PPUDATA
        inx
        cpx #DC_CHR_N
        bne :-
        ; tribunes du haut : rangées 0 à 2, $B1 et $B2 en quinconce
        lda #$20
        sta PPUADDR
        ldx #0
        stx PPUADDR
@st:    txa
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        stx tmp1
        eor tmp1
        and #1
        clc
        adc #T_FAN
        sta PPUDATA
        inx
        cpx #96
        bne @st
        ; lignes de côté, rangées 10 à 29
        lda #$40
        sta tmp1
        lda #$21
        sta tmp2
        ldy #20
@vr:    ldx #3
@vc:    lda tmp2
        sta PPUADDR
        lda tmp1
        ora dc_vcol,x
        sta PPUADDR
        lda #T_VL
        sta PPUDATA
        dex
        bpl @vc
        lda tmp1
        clc
        adc #32
        sta tmp1
        bcc :+
        inc tmp2
:       dey
        bne @vr
        ; morceaux de rangées (banque 13)
        lda #13
        jsr pusha
        lda #<dc_rows
        ldx #>dc_rows
        jmp _bank_call

.segment "RODATA13"

; morceaux de rangées : adresse (poids fort, faible), n, tuiles ; n < $80 :
; n tuiles données ; n >= $80 : une tuile répétée n - $80 fois ; 0 : fin
dc_run:
        .byte $20,$60, $80+32, T_HL                     ; filets du bandeau
        .byte $20,$E0, $80+32, T_HL
        .byte $21,$05, 22                               ; rangée 8, colonnes 5 à 26
        .byte T_KID,0,T_KID,0,T_KID,0,T_KID,0,0,T_UMP,0,0,T_UMP,0,0,T_KID,0,T_KID,0,T_KID,0,T_KID
        .byte $21,$1E, 1, T_UMP                         ; arbitre (colonne 30)
        .byte $21,$22, 28                               ; rangée 9 : ligne de fond, colonnes 2 à 29
        .byte T_CTL,T_HL,T_CROS,T_LEGS,T_HL,T_LEGS,T_HL,T_LEGS,T_HL,T_LEGS,T_HL,T_HL,T_LEGS,T_HL
        .byte T_HL,T_LEGS,T_HL,T_HL,T_LEGS,T_HL,T_LEGS,T_HL,T_LEGS,T_HL,T_LEGS,T_CROS,T_HL,T_CTR
        .byte $21,$3E, 1, T_SEAT
        .byte $21,$42, 1, T_POST                        ; rangée 10 : ligne de service
        .byte $21,$44, $80+24, T_HL
        .byte $21,$44, 1, T_CROS
        .byte $21,$4F, 2, T_TL, T_TR
        .byte $21,$5B, 1, T_CROS
        .byte $21,$5D, 2, T_POST, T_LAD
        .byte $21,$62, 1, T_POST                        ; rangée 11 : le filet
        .byte $21,$63, $80+26, T_NET
        .byte $21,$7D, 2, T_POST, T_LAD
        .byte $23,$25, $80+22, T_CARP                   ; rangée 25 : tapis rouge
        .byte 0

dc_rows:
        ldx #0
@run:   lda dc_run,x
        beq @end
        sta PPUADDR
        lda dc_run+1,x
        sta PPUADDR
        lda dc_run+2,x
        inx
        inx
        inx
        cmp #$80
        bcs @rep
        tay
:       lda dc_run,x
        sta PPUDATA
        inx
        dey
        bne :-
        beq @run
@rep:   and #$7F
        tay
        lda dc_run,x
:       sta PPUDATA
        dey
        bne :-
        inx
        bne @run
@end:   rts
