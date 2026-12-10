; (3.18c) podium : les finalistes applaudissent pendant la fête de la coupe,
; le vainqueur lève les bras vers la coupe (banque 12, appelées par podium.c
; en far_call). Le buste et la jambe
; droite « mains jointes » (assets_clap.c : homme, homme au naturel, femme,
; femme au naturel ; 3 tuiles de 16 octets) sont agrandis (pixel doublé,
; comme dbl_tile de podium.c) dans les tuiles du décor $E3 à $FA, 12 par
; finaliste ; puis, toutes les 8 trames, les rangées 2 à 5 du joueur agrandi
; passent du repos aux mains jointes et retour, par le tampon du VBlank.
; Finalistes : en simple le 2e (colonne 8, rangée 14, tuiles $78) et le 3e
; (20, 16, $90) ; en double le capitaine 2e (6, 14, $90) (le 3e est fait de
; sprites). En assembleur : la version en C prenait 1,3 Ko.

.export _clap_build_f, _clap_tick_f, _troph_ram_f
.import _zb_nt
.import _gm_st, _pod_buf, _clap_chr, _troph_chr, _c_pl2, _c_pl, _c_pod, _c_dbl, _char_female, _chr_nude, _vram_buf
.importzp _vram_len
.importzp ptr1, ptr2, tmp1, tmp2, tmp3, tmp4, sreg

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007
T_CLAP    = $E3

.segment "RODATA12"
dblq:   .byte $00, $03, $0C, $0F, $30, $33, $3C, $3F, $C0, $C3, $CC, $CF, $F0, $F3, $FC, $FF
; par finaliste (0 : 2e en simple, 1 : 3e en simple, 2 : 2e en double ;
; 3 : (3.53) finaliste du Grand Martinot, au pied de la marche dorée)
fin_x:  .byte 8, 20, 6, 8
fin_y:  .byte 14, 16, 14, 18
fin_d:  .byte $78, $90, $90, $78
fin_t:  .byte T_CLAP, T_CLAP + 12, T_CLAP, T_CLAP
.segment "BANK12"

; u16 __fastcall__ clap_build_f(u16 unused) — rendu coupé
_clap_build_f:
        lda #T_CLAP
        sta sreg                ; tuile de destination (+4 par tuile agrandie)
        lda #0
        sta ptr2                ; finaliste i
@fin:   ldx ptr2
        lda _c_pod+1,x
        tax
        lda _c_pl,x
        tax
        lda _char_female,x
        beq :+
        lda #2
:       ldy _chr_nude
        cpy #1
        bne :+
        ora #1
:       sta tmp4                ; variante 0..3
        asl a
        adc tmp4                ; x 3
        asl a
        asl a
        asl a
        asl a                   ; x 48
        clc
        adc #<_clap_chr
        sta ptr1
        lda #>_clap_chr
        adc #0
        sta ptr1+1
        lda #3
        sta ptr2+1              ; 3 tuiles
@tile:  jsr dbl_at
        dec ptr2+1
        bne @tile
        inc ptr2
        lda ptr2
        ldx _c_dbl
        beq :+
        cmp #1
        bcs @done
:       cmp #2
        bcc @fin
@done:
        ; vainqueur(s) : bras levés vers la coupe, 6 tuiles agrandies à la
        ; place de la pose de joie ($CB en simple ; $B3 et $CB en double) ;
        ; Margaux (16, tête à part) garde la pose de joie
        lda #0
        sta ptr2                ; vainqueur w
@win:   ldx ptr2
        lda _c_pl,x             ; (w = 0 : c_pl[0])
        cpx #0
        beq :+
        lda _c_pl2              ; (w = 1 : c_pl2[0])
:       cmp #16
        beq @wnext
        tax
        lda _char_female,x
        beq :+
        lda #2
:       ldy _chr_nude
        cpy #1
        bne :+
        ora #1
:       ; variante x 96 = (x 3) x 32, sur 16 bits (jusqu'à 288)
        sta tmp4
        asl a
        adc tmp4
        sta tmp4                ; v3 = 0..9
        lsr a
        lsr a
        lsr a
        sta tmp3                ; (v3 x 32) >> 8
        lda tmp4
        asl a
        asl a
        asl a
        asl a
        asl a
        clc
        adc #<_troph_chr
        sta ptr1
        lda #>_troph_chr
        adc tmp3
        sta ptr1+1
        lda _c_dbl
        beq @sg
        lda ptr2
        beq :+
@sg:    lda #$CB
        bne @wt
:       lda #$B3
@wt:    sta sreg
        lda #6
        sta ptr2+1
@wtile: jsr dbl_at
        dec ptr2+1
        bne @wtile
@wnext: inc ptr2
        lda ptr2
        ldx _c_dbl
        beq @end
        cmp #2
        bcc @win
@end:   lda #0
        tax
        rts

; (3.59) u16 __fastcall__ troph_ram_f(u16 w) : les 6 tuiles du vainqueur w
; bras levés vers la coupe copiées en RAM (zb_nt + 40, source de s2x.s en
; mode RAM) ; renvoie la tuile de destination du décor ($CB, ou $B3 pour le
; 2e en double), 0 pour Margaux (pose de joie gardée)
_troph_ram_f:
        tax
        lda _c_pl               ; (w = 0 : c_pl[0])
        cpx #0
        beq :+
        lda _c_pl2              ; (w = 1 : c_pl2[0])
:       stx ptr2
        cmp #16
        bne :+
        lda #0
        tax
        rts
:       tax
        lda _char_female,x
        beq :+
        lda #2
:       ldy _chr_nude
        cpy #1
        bne :+
        ora #1
:       sta tmp4
        asl a
        adc tmp4
        sta tmp4                ; v3 = 0..9
        lsr a
        lsr a
        lsr a
        sta tmp3
        lda tmp4
        asl a
        asl a
        asl a
        asl a
        asl a
        clc
        adc #<_troph_chr
        sta ptr1
        lda #>_troph_chr
        adc tmp3
        sta ptr1+1
        ldy #0
:       lda (ptr1),y
        sta _zb_nt+40,y
        iny
        cpy #96
        bne :-
        lda #$CB
        ldx _c_dbl
        beq :+
        ldx ptr2
        bne :+
        lda #$B3
:       ldx #0
        rts

; tuile ptr1 agrandie vers la tuile sreg du décor ; ptr1 += 16, sreg += 4
dbl_at: bit PPUSTATUS
        lda sreg
        lsr a
        lsr a
        lsr a
        lsr a
        sta PPUADDR
        lda sreg
        asl a
        asl a
        asl a
        asl a
        sta PPUADDR
        jsr dbl16
        lda ptr1
        clc
        adc #16
        sta ptr1
        bcc :+
        inc ptr1+1
:       lda sreg
        clc
        adc #4
        sta sreg
        rts

; tuile de 16 octets (ptr1) agrandie en 4 tuiles (64 octets) vers PPUDATA :
; quart q (haut-gauche, haut-droite, bas-gauche, bas-droite), plan p, ligne k
dbl16:  lda #0
        sta tmp1                ; q
@q:     lda tmp1
        and #2
        asl a
        sta tmp3                ; lignes 0-3 ou 4-7 de la source
        lda #0
        sta tmp2                ; plan (0 ou 8)
@p:     ldx #0
@k:     txa
        lsr a
        ora tmp2
        ora tmp3
        tay
        lda (ptr1),y
        sta tmp4
        lda tmp1
        lsr a                   ; retenue : quart de droite (demi-octet bas)
        lda tmp4
        bcs @lo
        lsr a
        lsr a
        lsr a
        lsr a
@lo:    and #$0F
        tay
        lda dblq,y
        sta PPUDATA
        inx
        cpx #8
        bne @k
        lda tmp2
        eor #8
        sta tmp2
        bne @p
        inc tmp1
        lda tmp1
        cmp #4
        bne @q
        rts

; u16 __fastcall__ clap_tick_f(u16 clap) — clap : 1 mains jointes, 0 repos ;
; octet haut : le finaliste (0 le 2e, 1 le 3e ; en double, 0 seulement)
_clap_tick_f:
        sta tmp4                ; clap
        lda _vram_len
        beq :+
        jmp @ret                ; (tampon pris : 8 trames plus tard)
:       stx ptr2                ; finaliste i (3.52 : un seul par appel, X)
        ldx ptr2
        lda _c_dbl
        beq :+
        ldx #2
:       lda _gm_st
        cmp #3
        bne :+
        ldx #3                  ; (3.53) Grand Martinot
:       stx ptr2+1              ; ligne des tables
        ; bases : rangées 2-3 (B) et 4-5 (C)
        lda tmp4
        beq @idle
        lda fin_t,x
        sta tmp1                ; B = t
        clc
        adc #8
        sta tmp2                ; C = t + 8
        jmp @rows
@idle:  lda fin_d,x
        clc
        adc #8
        sta tmp1                ; B = d + 8
        adc #12
        sta tmp2                ; C = d + 20
@rows:  lda #2
        sta tmp3                ; rangée r
@row:   ldx ptr2+1
        lda fin_y,x
        clc
        adc tmp3                ; rangée de l'écran
        sta sreg
        ldy _vram_len
        lsr a
        lsr a
        lsr a
        ora #$20
        sta _vram_buf,y         ; adresse (haut)
        lda sreg
        asl a
        asl a
        asl a
        asl a
        asl a
        clc
        adc fin_x,x
        ldx tmp3
        cpx #4
        bcc :+
        adc #1                  ; (jambe droite : colonnes 2-3 ; retenue mise par cpx : + 2)
:       sta _vram_buf+1,y       ; adresse (bas)
        lda tmp3
        and #1
        asl a
        sta sreg                ; décalage de la rangée impaire (+2)
        lda tmp3
        cmp #4
        bcs @leg
        lda #4
        sta _vram_buf+2,y
        lda tmp1
        clc
        adc sreg
        sta _vram_buf+3,y
        adc #1
        sta _vram_buf+4,y
        adc #3
        sta _vram_buf+5,y
        adc #1
        sta _vram_buf+6,y
        tya
        clc
        adc #7
        jmp @next
@leg:   lda #2
        sta _vram_buf+2,y
        lda tmp2
        clc
        adc sreg
        sta _vram_buf+3,y
        adc #1
        sta _vram_buf+4,y
        tya
        clc
        adc #5
@next:  sta _vram_len
        tay
        lda #$FF
        sta _vram_buf,y
        inc tmp3
        lda tmp3
        cmp #6
        beq :+
        jmp @row
:
@ret:   lda #0
        tax
        rts
