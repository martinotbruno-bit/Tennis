; Royal Martinot — (3.97) fin du match : la fête dans les tribunes
; (banque 10, far_call depuis highlight.c band_draw, après les drapeaux).
;
; void fete_draw(void) (bank_call depuis band_draw, highlight.c, pendant
; la cérémonie de fin, cer 7 à 10, après les drapeaux de flags_draw) : la
; fête sur leurs sprites (3 chacun : étoffe gauche, droite, hampe ; les
; derniers de la trame, jusqu'à oam_i). Chaque drapeau devient
; une pancarte (« GO ! », un cœur ou un visage souriant, tuiles $F0-$F3 et
; $FF, tools/gen_assets.py)
; tenue au milieu, qui monte et descend d'un pixel ; les mêmes sprites aux
; mêmes hauteurs : pas plus de sprites par ligne qu'avec les drapeaux.
; Puis deux chapeaux ($F4 casquette, $F5 haut de forme), un par tribune, lancés
; tour à tour (cycle de 64 trames : 40 en l'air), qui tournent en montant
; et retombent.
.export _fete_draw, _pal_nav
.importzp _oam_i, _frame_cnt, tmp1, tmp2, tmp3
.import _oam_buf, _sw_alb

.segment "BANK10"
zt:   .byte 0, 6, 12, 18, 24, 29, 34, 38, 42, 46, 50, 53, 56, 58, 60, 62, 64, 65, 66, 66, 66, 66, 66, 65, 64, 62, 60, 58, 56, 53, 50, 46, 42, 38, 34, 29, 24, 18, 12, 6
hx:   .byte 20, 228
hy:   .byte 98, 206          ; (3.98) départs hors de la bande du filet (joueurs à la poignée de main) :
                            ; le haut du public (de 98 à 32), le bas (de 206 à 140)
hd:   .byte 1, $FF          ; dérive (vers le court)
sgl:  .byte $F0, $F2, $FF    ; (3.98) pancartes : moitié gauche, droite (visage : $FF retournée)
sgr:  .byte $F1, $F3, $FF
nxt:  .byte 1, 2, 0

_fete_draw:
        ldx #0                  ; premier drapeau : la hampe ($FB) est son 3e sprite
@f:     lda _oam_buf+1,x
        cmp #$FB
        bne @fn
        lda _oam_buf,x          ; (un sprite caché garde son ancienne tuile)
        cmp #240
        bcc @fd
@fn:    inx
        inx
        inx
        inx
        bne @f
        rts                     ; (pas de drapeaux ici : rien)
@fd:    dex
        dex
        dex
        dex
        dex
        dex
        dex
        dex
        lda #0
        sta tmp1                ; numéro de la pancarte
@sg:    cpx _oam_i
        bne :+
        jmp @hats
:
        lda _frame_cnt          ; balancement d'un pixel, décalé d'une pancarte à l'autre
        lsr a
        lsr a
        lsr a
        clc
        adc tmp1
        and #1
        sta tmp2
        lda _oam_buf+3,x        ; (3.98) club, parc, château : les pancartes de gauche
        bmi @sr                 ; brandies plus haut (hauteurs des drapeaux en 8n + 4,
        lda _oam_buf,x          ; y = hauteur - 1 ; 8 pixels, 16 au milieu du club et
        cmp #99                 ; du parc) : plus sur les lignes de celles de droite
        beq @s83                ; (4 moitiés sur une ligne)
        clc
        adc #1
        and #7
        cmp #4
        bne @sy
        lda _oam_buf,x
        sbc #8                  ; (retenue à 1 : - 8)
        bcs @ss
@s83:   lda #83
        bne @ss
@sr:    lda _oam_buf,x          ; à droite, hors de la bande du filet (lignes 112 à 139 :
        cmp #99                 ; les joueurs à la poignée de main) : château 100 et club
        beq :+                  ; ou parc 108 -> 96 (sur leur balcon, leur banc), stade
        cmp #107                ; et salle 124 -> 140
        bne :++
:       lda #95
        bne @ss
:       cmp #123
        bne @sy
        lda #139
@ss:    sta _oam_buf,x
@sy:    lda _oam_buf,x
        sec
        sbc tmp2
        sta _oam_buf,x
        sta _oam_buf+4,x
        clc
        adc #8
        sta _oam_buf+8,x        ; hampe sous la pancarte
        ldy tmp1
        lda sgl,y
        sta _oam_buf+1,x        ; moitié gauche, puis droite
        lda sgr,y
        sta _oam_buf+5,x
        lda _oam_buf+2,x        ; palette de la tribune, sans retournement
        and #3
        sta _oam_buf+2,x
        sta _oam_buf+10,x
        cpy #2                  ; (3.98) visage : la moitié droite retournée
        bne :+
        ora #$40
:       sta _oam_buf+6,x
        lda _oam_buf+3,x        ; gauche à x, droite à x + 8 (les deux tribunes)
        sta tmp2
        lda _oam_buf+7,x
        cmp tmp2
        bcs :+
        sta tmp2                ; (tribune de droite : sprite 2 à gauche)
        lda _oam_buf+1,x
        ldy _oam_buf+5,x
        sta _oam_buf+5,x
        tya
        sta _oam_buf+1,x
        lda _oam_buf+2,x        ; (et le retournement du visage)
        ldy _oam_buf+6,x
        sta _oam_buf+6,x
        tya
        sta _oam_buf+2,x
:       lda tmp2
        clc
        adc #7
        sta _oam_buf+11,x       ; hampe au milieu (bâton en colonne 1 de la tuile)
        txa
        clc
        adc #12
        tax
        ldy tmp1                ; pancartes tour à tour : GO !, cœur, visage
        lda nxt,y
        sta tmp1
        jmp @sg
@hats:  ldy #0
@h:     ldx _oam_i
        cpx #252
        bcs @done
        tya                     ; t = (trame + 32 x chapeau) & 63
        asl a
        asl a
        asl a
        asl a
        asl a
        adc _frame_cnt
        and #63
        cmp #40
        bcs @n                  ; (au repos)
        sta tmp3
        tax
        lda hy,y
        sec
        sbc zt,x
        ldx _oam_i
        sta _oam_buf,x
        lda tmp3                ; dérive : 1 px toutes les 4 trames
        lsr a
        lsr a
        sta tmp2
        lda hd,y
        bmi :+
        lda hx,y
        clc
        adc tmp2
        jmp :++
:       lda hx,y
        sec
        sbc tmp2
:       sta _oam_buf+3,x
        tya
        ora #$F4
        sta _oam_buf+1,x
        lda tmp3                ; tourne : retourné toutes les 4 trames, palette du chapeau
        and #4
        asl a
        asl a
        asl a
        asl a
        sta tmp2
        tya
        ora tmp2
        sta _oam_buf+2,x
        txa
        clc
        adc #4
        sta _oam_i
@n:     iny
        cpy #2
        bcc @h
@done:  rts

; ---------------------------------------------------------------------------
; (3.98) Palmarès : page suivante (X = 1, DROITE) ou précédente (GAUCHE) de la
; page A. Les trois pages DÉFIS à la suite : 0 1 2 3 (DÉFIS 1/3) 10 (2/3) 12
; (3/3) 4 [5] 6 7 8 9 14 11 ; la vitrine sur deux pages (4, 5) au-delà de 8 titres ;
; (4.00) 14 : le CALENDRIER de la saison mondiale, après le classement (13 : inutilisée,
; pal_remap la change en 11).
pg_r:   .byte 1, 2, 3, 10, 5, 6, 7, 8, 9, 14, 12, 0, 4, 0, 11
pg_l:   .byte 11, 0, 1, 2, 12, 4, 5, 6, 7, 8, 3, 14, 10, 0, 9
_pal_nav:
        tay
        txa
        beq @l
        lda pg_r,y
        cmp #5
        bne @x
        jsr one                 ; (vitrine sur une page : 4 -> 6)
        bne @x
        lda #6
        rts
@l:     lda pg_l,y
        cmp #5
        bne @x
        jsr one                 ; (6 -> 4)
        bne @x
        lda #4
@x:     ldx #0
        rts
one:    pha                     ; Z = 1 si la vitrine tient sur une page (4)
        lda _sw_alb
        cmp #'A'
        bne :+
        lda _sw_alb+1
        cmp #9
        bcs @two
:       pla
        lda #0                  ; (Z = 1)
        rts
@two:   pla                     ; (A = 5, Z = 0)
        rts
