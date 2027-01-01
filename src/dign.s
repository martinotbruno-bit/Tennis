; Royal Martinot — (4.03) service à la cuillère : une seule par jeu de
; service. Une nouvelle tentative (A + B au lancer) ne sert pas : le serveur
; garde la balle et une grande bulle dit qu'il a sa dignité ; s'il insiste,
; les phrases changent (dign_go, appelé par human_update, game.c).
;
; La bulle est un bandeau de toute la largeur, en grosses lettres (chaque
; lettre de la police agrandie deux fois : quatre tuiles), sur l'écran 1,
; montré par les deux interruptions de ligne du bandeau central (mode 5,
; crt0.s). Les deux tables de tuiles du match sont pleines : dans le
; bandeau, le fond passe en $1000 et les sprites en $0000 (split_c = $18 ;
; ainsi le compteur du MMC3 avance toujours d'un cran par ligne), sur des
; tuiles de sprites jamais montrées pendant le jeu et identiques à la ROM
; (dg_t) ; les sprites qui traversent le bandeau sont cachés ; les tuiles
; sont ensuite rendues depuis chr_data. Étapes (dign_tick, à la fin de
; match_draw, à chaque trame) : 0 mise en page, 1 tuiles (tampon VBlank),
; 2 rangées de l'écran 1, 3 attributs (palette 0 du court : 1 surface,
; 2 blanc, 3 noir), 4 bulle affichée 2 s, 5 tuiles rendues. Variables :
; segment DGBUF, sur les tampons du zoom (inutilisés au service). Code
; réparti selon la place libre : banques 24 (dign_go, rangées), 23 (mise
; en page), 3 (tuiles), 20 (écriture des rangées), 25 (dign_tick) ; phrases
; en banque 12.
.export _dign_go, _dign_tick
.import _spn, _split_c, _split_stop, _rand8, _sfx_menu_no, _bank_read, _vbuf_raw, _bank_call
.import _chr_data, _sc_swap, _dr_xs, _paused, _oam_buf, pusha, pushax
.import _split_on, _split_l
.importzp _split_l2, tmp1, tmp2, ptr1
BANK_CHR = 2
NT   = 44
NPAT = NT - 5

.segment "DGBUF"
ph:   .res 1            ; étape
tm:   .res 1            ; trames affichées
pp:   .res 1            ; serveur
r0:   .res 1            ; première rangée du bandeau
nr:   .res 1            ; rangées
tc:   .res 1            ; colonne de la pointe
nq:   .res 1            ; tuiles à écrire
nc:   .res 1            ; lettres distinctes
tx:   .res 1            ; phrase
kk:   .res 1            ; avancement
up:   .res 1            ; serveur du haut : pointe vers le haut
np:   .res 1
ll:   .res 1
si:   .res 1
cj:   .res 1
qq:   .res 1
vv:   .res 1
cnt:  .res 1
cc:   .res 1
nn:   .res 1
h2:   .res 1
ch:   .res 16           ; lettres distinctes
map:  .res 64           ; leurs quatre tuiles (numéros 0 à NT - 1)
mrow: .res 8
cand: .res 8
buf:  .res 32
txt:  .res 48           ; la phrase
pat:  .res NPAT * 8     ; motifs agrandis (plan 0)

; tuiles de sprites libres pendant le jeu (0 fond blanc, 1 bord du haut,
; 2 bord du bas, 3-4 pointe, puis les lettres)
.macro DGT
      .byte $93,$94,$95,$96,$99,$9D,$9E,$9F,$A0,$A1,$A2,$A3,$A4,$A5,$A6,$A7
      .byte $A8,$A9,$AA,$AB,$AC,$AD,$AE,$AF,$B0,$B1,$B2,$B3,$36,$37,$40,$44
      .byte $4A,$4B,$4C,$66,$6A,$8A,$27,$0A,$0F,$FD,$FE,$01
.endmacro

; phrases (lignes séparées par /) : 1re tentative (3, au hasard), 2e, 3e, puis les suivantes
.segment "RODATA12"
s0: .byte "J'AI UNE/DIGNITE !",0
s1: .byte "UNE SEULE,/J'AI MA FIERTE",0
s2: .byte "UN PEU DE/TENUE, VOYONS",0
s3: .byte "J'AI DIT NON !/JE SUIS DIGNE",0
s4: .byte "MA DIGNITE/N'EST PAS/A VENDRE",0
s5: .byte "JE T'AI DIT/QUE JE N'ETAIS/PAS UN LACHE !",0
s6: .byte "QUE DIRAIT/MA MERE ?",0
s7: .byte "TU INSISTES ?/JAMAIS !",0
s8: .byte "L'HONNEUR/AVANT TOUT !",0

; ---------------------------------------------------------------- banque 24
.segment "BANK24"
dg_t24: DGT
slo: .lobytes s0,s1,s2,s3,s4,s5,s6,s7,s8
shi: .hibytes s0,s1,s2,s3,s4,s5,s6,s7,s8
; u16 __fastcall__ dign_go(u16 p) : tentative refusée, phrase suivante
_dign_go:
    sta pp
    lda _spn
    and #3
    sta kk
    beq @first
    jsr _rand8                  ; 1 + c x 2 + (0 ou 1)
    and #1
    sta tx
    lda kk
    asl a
    sec
    adc tx
    sta tx
    bne @set
@first:
    jsr _rand8                  ; 0 à 2
@m3:
    cmp #3
    bcc @ok
    sbc #3
    bcs @m3
@ok:
    sta tx
@set:
    lda kk
    cmp #3
    bcs :+
    adc #1
:   ora #$40
    sta tmp1
    lda _spn
    and #$80
    ora tmp1
    sta _spn
    lda #12                     ; la phrase : bank_read(12, txt, s, 44)
    jsr pusha
    lda #<txt
    ldx #>txt
    jsr pushax
    ldx tx
    lda slo,x
    pha
    lda shi,x
    tax
    pla
    jsr pushax
    lda #44
    ldx #0
    jsr _bank_read
    lda #0
    sta ph
    jsr _sfx_menu_no
    lda #0
    tax
    rts

; rangée kk du bandeau (0 : bord du haut) dans buf (32 octets)
dg_row:
    ldx #0
    lda kk
    bne :+
    ldx #1
    bne @t
:   ldy nr
    dey
    cpy kk
    bne @t
    ldx #2
@t: lda dg_t24,x
    ldy #31
@fi:
    sta buf,y
    dey
    bpl @fi
    cpx #0
    beq @text
    cpx #1
    bne @bot
    lda up
    beq @rt
    bne @tail
@bot:
    lda up
    bne @rt
@tail:
    ldx tc
    lda dg_t24+3
    sta buf,x
    lda dg_t24+4
    sta buf+1,x
@rt:
    rts
@text:
    lda kk
    sec
    sbc #1
    tax
    and #1
    asl a
    sta h2                      ; moitié : 0 haut, 2 bas
    txa
    lsr a
    sta nn                      ; lignes à passer
    ldy #0
@sk:
    lda nn
    beq @ln
@sl:
    lda txt,y
    iny
    cmp #'/'
    bne @sl
    dec nn
    jmp @sk
@ln:
    sty si
    ldx #0
@ll:
    lda txt,y
    beq @le
    cmp #'/'
    beq @le
    iny
    inx
    bne @ll
@le:
    stx nn
    lda #16
    sec
    sbc nn
    sta cc
@lc:
    lda nn
    beq @rt
    ldy si
    lda txt,y
    inc si
    cmp #' '
    beq @nxt
    ldx #0
@fc:
    cmp ch,x
    beq @got
    inx
    cpx nc
    bne @fc
    beq @nxt
@got:
    txa
    asl a
    asl a
    ora h2
    tax
    ldy cc
    lda map,x
    sty tmp1
    tay
    lda dg_t24,y
    ldy tmp1
    sta buf,y
    lda map+1,x
    tay
    lda dg_t24,y
    ldy tmp1
    sta buf+1,y
@nxt:
    inc cc
    inc cc
    dec nn
    jmp @lc

; ---------------------------------------------------------------- banque 23
.segment "BANK23"
dbl:  .byte $00,$03,$0C,$0F,$30,$33,$3C,$3F,$C0,$C3,$CC,$CF,$F0,$F3,$FC,$FF
; étape 0 : lettres distinctes, leurs quatre tuiles, rangées, pointe
dg_layout:
    lda #1
    sta ll
    lda #0
    sta nc
    sta np
    sta si
@ch:
    ldy si
    lda txt,y
    bne :+
    jmp @done
:   inc si
    cmp #'/'
    bne :+
    inc ll
    bne @ch
:   cmp #' '
    beq @ch
    ldx #0
@f: cpx nc
    beq @new
    cmp ch,x
    beq @ch
    inx
    bne @f
@new:
    cpx #16
    bcs @ch
    sta ch,x
    stx cj
    inc nc
    sta tmp1                    ; lettre : bank_read(2, buf, chr_data + c x 16, 16)
    lda #BANK_CHR
    jsr pusha
    lda #<buf
    ldx #>buf
    jsr pushax
    lda #0
    sta tmp2
    lda tmp1
    asl a
    rol tmp2
    asl a
    rol tmp2
    asl a
    rol tmp2
    asl a
    rol tmp2
    clc
    adc #<_chr_data
    pha
    lda tmp2
    adc #>_chr_data
    tax
    pla
    jsr pushax
    lda #16
    ldx #0
    jsr _bank_read
    ldx #7
@m: lda buf,x                   ; lettre : couleur 3
    and buf+8,x
    sta mrow,x
    dex
    bpl @m
    lda #0
    sta qq
@q: lda qq                      ; quart : 0 haut gauche, 1 haut droite, 2 bas gauche, 3 bas droite
    and #2
    asl a
    sta tmp1                    ; (0 ou 4 : rangée de départ)
    lda #0
    sta vv
    tay
@py:
    tya
    lsr a
    clc
    adc tmp1
    tax
    lda mrow,x
    pha
    lda qq
    lsr a
    pla
    bcs :+
    lsr a
    lsr a
    lsr a
    lsr a
:   and #15
    tax
    lda dbl,x
    sta cand,y
    ora vv
    sta vv
    iny
    cpy #8
    bne @py
    ldx #0                      ; quart vide : fond blanc
    lda vv
    beq @st
    lda #<pat                   ; ptr1 : motif k dans pat
    sta ptr1
    lda #>pat
    sta ptr1+1
@s: cpx np
    beq @add
    ldy #7
@c: lda cand,y
    cmp (ptr1),y
    bne @nx
    dey
    bpl @c
    bmi @fd
@nx:
    lda ptr1
    clc
    adc #8
    sta ptr1
    bcc :+
    inc ptr1+1
:   inx
    bne @s
@add:
    cpx #NPAT
    bcs @fd1
    ldy #7
@cp:
    lda cand,y
    sta (ptr1),y
    dey
    bpl @cp
    inc np
    bne @fd
@fd1:
    dex
@fd:
    txa
    clc
    adc #5
    tax
@st:
    txa
    pha
    lda cj
    asl a
    asl a
    ora qq
    tax
    pla
    sta map,x
    inc qq
    lda qq
    cmp #4
    beq :+
    jmp @q
:   jmp @ch
@done:
    lda np
    clc
    adc #5
    sta nq
    lda ll
    asl a
    adc #2
    sta nr
    lda pp
    and #1
    eor _sc_swap
    sta up
    beq :+
    lda #6
    bne @r
:   lda #24
    sec
    sbc nr
@r: sta r0
    ldx pp
    lda _dr_xs,x
    lsr a
    lsr a
    lsr a
    cmp #2
    bcs :+
    lda #2
:   cmp #30
    bcc :+
    lda #30
:   sec
    sbc #1
    sta tc
    rts

; ---------------------------------------------------------------- banque 3
.segment "BANK3"
; bord du bas, pointe vers le bas (gauche, droite) ; en haut : rangées à l'envers
dg_e: .byte $00,$00,$FF,$FF,$FF,$FF,$FF,$FF, $FF,$FF,$FF,$00,$00,$00,$00,$00
      .byte $00,$00,$F8,$F8,$FC,$FE,$FF,$FF, $FF,$FF,$FF,$0F,$07,$03,$01,$00
      .byte $00,$00,$1F,$1F,$3F,$7F,$FF,$FF, $FF,$FF,$FF,$F0,$E0,$C0,$80,$00
; tuile kk (0 .. nq - 1) dans buf (16 octets)
dg_tile:
    lda kk
    bne @nw
    ldx #7
@w: lda #0
    sta buf,x
    lda #$FF
    sta buf+8,x
    dex
    bpl @w
    rts
@nw:
    cmp #5
    bcs @pat
    ldx #0
    cmp #3
    bcc :+
    sbc #2
    asl a
    asl a
    asl a
    asl a
    tax
:   stx tmp1                    ; début dans dg_e
    lda kk
    cmp #1
    beq @rev
    cmp #3
    bcc @fwd
    lda up
    bne @rev
@fwd:
    ldy #0
@fl:
    lda dg_e,x
    sta buf,y
    inx
    iny
    cpy #16
    bne @fl
    rts
@rev:
    lda tmp1
    clc
    adc #7
    tax
    ldy #0
@rl:
    lda dg_e,x
    sta buf,y
    lda dg_e+8,x
    sta buf+8,y
    dex
    iny
    cpy #8
    bne @rl
    rts
@pat:
    sbc #5                      ; (retenue mise) ; ptr1 = pat + (kk - 5) x 8
    ldx #0
    stx ptr1+1
    asl a
    rol ptr1+1
    asl a
    rol ptr1+1
    asl a
    rol ptr1+1
    adc #<pat
    sta ptr1
    lda ptr1+1
    adc #>pat
    sta ptr1+1
    ldy #7
@pl:
    lda (ptr1),y
    sta buf,y
    lda #$FF
    sta buf+8,y
    dey
    bpl @pl
    rts

; ---------------------------------------------------------------- banque 20
.segment "BANK20"
; étapes 2 (rangées de l'écran 1, 2 par trame) et 3 (attributs : palette 0)
dg_rows:
    lda ph
    cmp #3
    beq @p3
    lda #2
    sta cnt
@r1:
    lda kk
    cmp nr
    beq @r1d
    lda #24
    jsr pusha
    lda #<dg_row
    ldx #>dg_row
    jsr _bank_call
    lda r0
    clc
    adc kk
    ldx #0
    stx tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    pha
    lda tmp1
    ora #$24
    tax
    pla
    jsr pushax
    lda #32
    jsr putb20
    beq @rt
    inc kk
    dec cnt
    bne @r1
@rt:
    rts
@r1d:
    lda r0
    lsr a
    lsr a
    sta kk
    inc ph
    rts
@p3:
    ldx #7
    lda #0
@z: sta buf,x
    dex
    bpl @z
@a1:
    lda r0
    clc
    adc nr
    sec
    sbc #1
    lsr a
    lsr a
    cmp kk
    bcc @a1d
    lda kk
    asl a
    asl a
    asl a
    adc #$C0
    ldx #$27
    jsr pushax
    lda #8
    jsr putb20
    beq @rt
    inc kk
    bne @a1
@a1d:
    lda #0
    sta tm
    inc ph
    rts
putb20:                         ; vbuf_raw(pile, buf, A) : Z si plein
    pha
    lda #<buf
    ldx #>buf
    jsr pushax
    pla
    jsr _vbuf_raw
    cmp #0
    rts

; ---------------------------------------------------------------- banque 25
.segment "BANK25"
dg_t25: DGT
; A : tuile de sprite -> pile : $1000 + A x 16
chradr:
    ldx #0
    stx tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    pha
    lda tmp1
    ora #$10
    tax
    pla
    jmp pushax
putbuf:                         ; vbuf_raw(pile, buf, 16) : Z si plein
    lda #<buf
    ldx #>buf
    jsr pushax
    lda #16
    jsr _vbuf_raw
    cmp #0
    rts

; void dign_tick(void)
_dign_tick:
    lda ph
    bne @p1
    lda #23
    jsr pusha
    lda #<dg_layout
    ldx #>dg_layout
    jsr _bank_call
    lda #0
    sta kk
    inc ph
    rts
@p1:
    cmp #1
    bne @p2
    lda #4
    sta cnt
@t1:
    lda kk
    cmp nq
    beq @nxp
    lda #3
    jsr pusha
    lda #<dg_tile
    ldx #>dg_tile
    jsr _bank_call
    ldx kk
    lda dg_t25,x
    jsr chradr
    jsr putbuf
    beq @rts
    inc kk
    dec cnt
    bne @t1
@rts:
    rts
@nxp:
    lda #0
    sta kk
    inc ph
    rts
@p2:
    cmp #4
    bcs @p4
    lda #20
    jsr pusha
    lda #<dg_rows
    ldx #>dg_rows
    jmp _bank_call
@p4:
    bne @p5
    lda #$18
    sta _split_c
    lda r0
    asl a
    asl a
    asl a
    sta tmp2
    sbc #0                      ; (retenue nulle : - 1)
    sta _split_l
    lda nr
    asl a
    asl a
    asl a
    sec
    sbc #1
    sta _split_l2
    lda #5
    sta _split_on
    cli
    lda tmp2                    ; sprites qui traversent le bandeau : cachés
    sec
    sbc #8
    sta tmp1
    lda nr
    asl a
    asl a
    asl a
    adc tmp2
    sta tmp2
    ldx #0
@h: lda _oam_buf,x
    cmp tmp1
    bcc @hn
    cmp tmp2
    bcs @hn
    lda #$EF
    sta _oam_buf,x
@hn:
    inx
    inx
    inx
    inx
    bne @h
    inc tm
    lda tm
    cmp #120
    bcs @end
    lda _paused
    bne @end
    rts
@end:
    jsr _split_stop
    lda #0
    sta _split_c
    sta kk
    inc ph
    rts
@p5:
    lda #4
    sta cnt
@q1:
    lda kk
    cmp nq
    beq @q1d
    lda #BANK_CHR               ; bank_read(2, buf, chr_data + $1000 + t x 16, 16)
    jsr pusha
    lda #<buf
    ldx #>buf
    jsr pushax
    ldx kk
    lda dg_t25,x
    ldx #0
    stx tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    asl a
    rol tmp1
    clc
    adc #<_chr_data
    pha
    lda tmp1
    adc #>(_chr_data + $1000)
    tax
    pla
    jsr pushax
    lda #16
    ldx #0
    jsr _bank_read
    ldx kk
    lda dg_t25,x
    jsr chradr
    jsr putbuf
    beq @rt5
    inc kk
    dec cnt
    bne @q1
@rt5:
    rts
@q1d:
    lda _spn
    and #$BF
    sta _spn
    rts
