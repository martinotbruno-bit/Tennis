; Royal Martinot — (3.48) balles limites : caméra x 2 qui suit la balle
; jusqu'au rebond, avant la vue à l'échelle (zoom4_build, highlight.c).
;
; trk_build_f (banque 22) : une bande de 16 tuiles de large du court à plat,
; sur toute sa hauteur, agrandie deux fois (32 x 60 tuiles) sur deux écrans
; empilés (miroir horizontal du MMC3 : $2000 puis $2800). Tuiles agrandies
; dans la table $1000 (le fond y est lu pendant le zoom, ctrl_swap), comme
; zoom_build ; balle, ombre et traînée en sprites (table $0000). Sans les
; joueurs : agrandir leurs poses à chaque trame dépasserait la mémoire
; vidéo modifiable pendant un VBlank. Rend 0 sans rien toucher si la balle
; n'a pas au moins 6 trames visibles dans la bande avant le rebond (le
; zoom ordinaire prend alors le relais).
;
; trk_tick_f (banque 19), à chaque trame : rejoue les trames du ralenti
; (rp_buf) jusqu'au rebond, deux fois plus lent que le jeu (quatre fois
; dans les 6 dernières trames) ; la caméra suit l'ombre par le défilement
; vertical ; au rebond, son (public ou « Out ») et image tenue 50 trames,
; puis rend 1.
;
; Tampons : ceux du zoom (ZOOMBUF, highlight.c) ; état et variables au
; début de zb_nt, inutile dans ce cas. (En assembleur : en C, ces deux
; fonctions dépassaient de loin la place libre des banques.)

.export _trk_build_f, _trk_tick_f
.import _zb_nt, _zb_at, _zb_map, _zb_q, _zb_src, _zb_out
.import _rp_buf, _rp_head, _rp_count, _hl_sbi, _hl_sbx, _hl_sbin, _hl_sfr, _hl_sbd
.import _rp_person_f, _far_call, _rp_slow, _run_x, _npl, pushax
.importzp _oam_i
.import _pal_buf, _oam_buf, _ctrl_swap, _cfg, _load_court, _bank_call
.import _ppu_off, _ppu_on, _vram_adr, _mirror_h, _sfx_out, _sfx_crowd, pusha
.importzp _pal_dirty, _fade_skip, _fade_lvl, _scroll_x, _scroll_y, _scroll_nt, _persp
.importzp ptr1, ptr2, tmp1, tmp2, tmp3

PPUDATA  = $2007
CFG_VIEW = 28

T_K   = _zb_nt+0        ; trame montrée (indice dans rp_buf)
T_S   = _zb_nt+1        ; compteur du ralenti
T_H   = _zb_nt+2        ; trames tenues après le rebond
T_X0  = _zb_nt+3        ; bord gauche de la bande (px du court)
T_CAM = _zb_nt+4        ; caméra : haut de l'écran dans l'image (0 à 240)
T_BK  = _zb_nt+5        ; couleur de fond
T_N   = _zb_nt+6        ; trames montrées depuis le départ
T_DX  = _zb_nt+28       ; (3.49b) recalage de la balle tenue (trk_hold), appliqué
T_DY  = _zb_nt+29       ; à toute la trajectoire (x, y ; signés)
bR    = _zb_nt+8
bC    = _zb_nt+9
bK    = _zb_nt+10
bQ    = _zb_nt+11
bN    = _zb_nt+12
bNx   = _zb_nt+13
bNq   = _zb_nt+14
bX0   = _zb_nt+15
bAv   = _zb_nt+16
bSo   = _zb_nt+17
bV    = _zb_nt+18
bSx   = _zb_nt+19
bSy   = _zb_nt+20
bJ    = _zb_nt+21
tY    = _zb_nt+22       ; (2 octets)
ROW   = _zb_nt+32       ; une rangée de la bande (16 tuiles)

; ---------------------------------------------------------------------------
.segment "RODATA22"
; sprites (palette de la balle) : balle (couleur 1), ombre (2), point (1)
;  (3.49b) balle en vol : la même balle ronde de 5 x 5 px, crème et sans
;  contour, que la balle tenue au rebond (tuile 3) : même aspect du vol au
;  rebond (le disque de 8 px à contour noir d'avant changeait à l'arrêt)
t_spr:  .byte $00, $00, $1C, $3E, $3E, $3E, $1C, $00,  $00, $00, $00, $00, $00, $00, $00, $00
        .byte $00, $00, $00, $00, $00, $00, $00, $00,  $00, $00, $00, $38, $7C, $38, $00, $00
        .byte $00, $00, $00, $18, $18, $00, $00, $00,  $00, $00, $00, $00, $00, $00, $00, $00
        ; (3.49b) tuile 3 : balle ronde de 5 x 5 px (colonnes et rangées 2 à 6,
        ; centre 4) tenue au rebond (trk_hold) ; couleur 1 (jaune crème, plan 0 seul)
        .byte $00, $00, $1C, $3E, $3E, $3E, $1C, $00,  $00, $00, $00, $00, $00, $00, $00, $00

.segment "BANK22"
; A : indice de trame -> ptr1 = rp_buf + A * 16
rpad22:
        ldx #0
        stx ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        adc #<_rp_buf           ; (C = 0 : le dernier rol a sorti un 0)
        sta ptr1
        lda ptr1+1
        adc #>_rp_buf
        sta ptr1+1
        rts

; A : trame -> A : trame précédente (tampon circulaire de 160)
prev:   sec
        sbc #1
        bcs :+
        lda #159
:       rts

; couleur de fond A dans les 5 palettes
setbg:  sta _pal_buf
        sta _pal_buf+4
        sta _pal_buf+8
        sta _pal_buf+12
        sta _pal_buf+16
        lda #1
        sta _pal_dirty
        rts

; u16 __fastcall__ trk_build_f(u16)
_trk_build_f:
        sta T_BK                ; (couleur de fond du court, avant l'éclair)
        ; trames disponibles avant le rebond : rp_count - (rp_head - hl_sbi)
        lda _rp_head
        sec
        sbc _hl_sbi
        bcs :+
        adc #160
:       sta tmp1
        lda _rp_count
        sec
        sbc tmp1
        sta bAv
        ; départ : jusqu'à 40 trames avant le rebond, balle visible
        lda _hl_sbi
        sta bK
        lda #0
        sta bN
@l1:    lda bN
        cmp #40
        bcs @e1
        adc #2
        cmp bAv
        bcs @e1
        lda bK
        jsr prev
        sta bR
        jsr rpad22
        ldy #3
        lda (ptr1),y
        beq @e1
        lda bR
        sta bK
        inc bN
        bne @l1
@e1:    ; bande centrée au quart du chemin du rebond vers ce départ
        lda bK
        jsr rpad22
        ldy #0
        lda (ptr1),y
        sec
        sbc _hl_sbx
        sta tmp1
        lda #0
        bcs :+
        lda #$FF
:       cmp #$80
        ror a
        ror tmp1
        cmp #$80
        ror a
        ror tmp1
        lda tmp1
        clc
        adc _hl_sbx             ; (entre le rebond et le départ : 0 à 255)
        sec
        sbc #64
        bcs :+
        lda #0
:       cmp #129
        bcc :+
        lda #128
:       lsr a
        lsr a
        lsr a
        sta bX0
        asl a
        asl a
        asl a
        sta T_X0
        ; puis seulement les trames où la balle est dans la bande
        lda _hl_sbi
        sta bK
        lda #0
        sta bJ
@l2:    lda bJ
        cmp bN
        bcs @e2
        lda bK
        jsr prev
        sta bR
        jsr rpad22
        ldy #0
        lda (ptr1),y
        sec
        sbc T_X0
        cmp #124
        bcs @e2
        lda bR
        sta bK
        inc bJ
        bne @l2
@e2:    lda bJ
        cmp #6
        bcc @no
        lda _hl_sbx
        sec
        sbc T_X0
        cmp #124
        bcc @yes
@no:    lda #0
        tax
        rts
@yes:   lda bK
        sta T_K
        lda #0
        sta T_S
        sta T_H
        sta T_N
        lda bK
        jsr rpad22
        ldy #1
        lda (ptr1),y            ; caméra : y * 2 - 120, de 0 à 240
        sec
        sbc #60
        bcs :+
        lda #0
:       cmp #120
        bcc :+
        lda #120
:       asl a
        sta T_CAM

        lda #$30
        jsr setbg
        lda #1
        sta _fade_skip
        lda #0
        sta _fade_lvl
        jsr _ppu_off
        lda #1                  ; écrans empilés ($2800 distinct de $2000) avant d'écrire
        jsr _mirror_h
        lda _persp              ; (image du court à plat : voir zoom_build)
        beq @flat
        lda _cfg+CFG_VIEW
        pha
        lda #0
        sta _cfg+CFG_VIEW
        ldx #$20
        jsr _vram_adr
        lda #3                  ; BANK_EXTRAS
        jsr pusha
        lda #<_load_court
        ldx #>_load_court
        jsr _bank_call
        pla
        sta _cfg+CFG_VIEW
@flat:  lda #16                 ; attributs, tuiles unies : banque 16 (trk_attr) ; bande : banque 2
        jsr pusha
        lda #<trk_attr
        ldx #>trk_attr
        jsr _bank_call
        lda #27                 ; (3.49b) joueurs agrandis (banque 27), puis la bande (banque 2)
        jsr pusha
        lda #<trkp_build
        ldx #>trkp_build
        jsr _bank_call
        ; sprites : tuiles 0 à 3 en $0000
        lda #0
        tax
        jsr _vram_adr
        ldx #0
:       lda t_spr,x
        sta PPUDATA
        inx
        cpx #64
        bne :-
        lda #$FF
        ldx #0
:       sta _oam_buf,x
        inx
        inx
        inx
        inx
        bne :-
        lda #$18
        sta _ctrl_swap
        lda #0
        sta _scroll_x
        jsr setscr
        lda T_BK
        jsr setbg
        jsr _ppu_on
        lda #1
        ldx #0
        rts

; défilement selon T_CAM (deux écrans empilés)
setscr: lda T_CAM
        ldx #0
        cmp #240
        bcc :+
        lda #0
        ldx #2
:       sta _scroll_y
        stx _scroll_nt
        rts

; ---------------------------------------------------------------------------
; ---------------------------------------------------------------------------
.segment "RODATA2"
dbl:    .byte $00, $03, $0C, $0F, $30, $33, $3C, $3F, $C0, $C3, $CC, $CF, $F0, $F3, $FC, $FF
.segment "BANK2"
; octet A : moitié (bQ & 1 : droite) agrandie deux fois ; X préservé (tmp3)
nib:    pha
        lda bQ
        lsr a
        pla
        bcs :+
        lsr a
        lsr a
        lsr a
        lsr a
:       and #15
        tax
        lda dbl,x
        ldx tmp3
        rts

; A : entrée de zb_q -> ptr2 = zb_q + A * 4
qptr:   ldx #0
        stx ptr2+1
        asl a
        rol ptr2+1
        asl a
        rol ptr2+1
        adc #<_zb_q
        sta ptr2
        lda ptr2+1
        adc #>_zb_q
        sta ptr2+1
        rts

; bande agrandie : tuiles en $1000, écrans $2000 et $2800 (rendu coupé)
trk_rows:
@row:   lda bR
        lsr a
        lsr a
        lsr a
        ora #$20
        tax
        lda bR
        asl a
        asl a
        asl a
        asl a
        asl a
        ora bX0
        jsr _vram_adr
        lda PPUDATA
        ldx #0
:       lda PPUDATA
        sta ROW,x
        inx
        cpx #16
        bne :-
        lda #0
        sta bC
@tile:  ldx bC
        lda ROW,x
        sta bK
        tax
        lda _zb_map,x
        cmp #$FF
        beq :+
        jmp @tnext
:       lda bNq
        cmp #80
        bcc @new
        lda #$FE
        sta _zb_map,x
        jmp @tnext
@new:   jsr qptr
        lda bK                  ; tuile source : 16 octets
        asl a
        asl a
        asl a
        asl a
        tay
        lda bK
        lsr a
        lsr a
        lsr a
        lsr a
        tax
        tya
        jsr _vram_adr
        lda PPUDATA
        ldx #0
:       lda PPUDATA
        sta _zb_src,x
        inx
        cpx #16
        bne :-
        lda #0
        sta bQ
@quad:  lda #1
        sta bSo
        ldy #0
@qr:    lda bQ                  ; octet source : (q >> 1) * 4 + (r >> 1)
        and #2
        asl a
        sta tmp1
        tya
        lsr a
        clc
        adc tmp1
        sta tmp3
        tax
        lda _zb_src,x
        jsr nib
        sta _zb_out,y
        lda _zb_src+8,x
        jsr nib
        sta _zb_out+8,y
        lda _zb_out,y           ; quart uni : 0 ou $FF, partout pareil
        cmp _zb_out
        bne @ns
        clc
        adc #1
        cmp #2
        bcs @ns
        lda _zb_out+8,y
        cmp _zb_out+8
        bne @ns
        clc
        adc #1
        cmp #2
        bcc @sk
@ns:    lda #0
        sta bSo
@sk:    iny
        cpy #8
        bne @qr
        lda bSo
        beq @nsol
        lda _zb_out
        and #1
        sta tmp1
        lda _zb_out+8
        and #2
        ora tmp1
        jmp @setq
@nsol:  lda bNx                 ; (plus de place : uni)
        beq @setq
        asl a
        asl a
        asl a
        asl a
        tay
        lda bNx
        lsr a
        lsr a
        lsr a
        lsr a
        ora #$10
        tax
        tya
        jsr _vram_adr
        ldx #0
:       lda _zb_out,x
        sta PPUDATA
        inx
        cpx #16
        bne :-
        lda bNx
        inc bNx
@setq:  ldy bQ
        sta (ptr2),y
        inc bQ
        lda bQ
        cmp #4
        beq :+
        jmp @quad
:       ldx bK
        lda bNq
        sta _zb_map,x
        inc bNq
@tnext: inc bC
        lda bC
        cmp #16
        beq :+
        jmp @tile
:       lda #16                 ; rangées agrandies : banque 16 (trk_out)
        jsr pusha
        lda #<trk_out
        ldx #>trk_out
        jsr _bank_call
        ; ordre : rangées 15 à 29 (écran du bas), puis 14 à 0 en remontant
        ; (l'image du haut s'écrit dans l'écran même du court : la rangée r
        ; agrandie couvre les rangées 2r et 2r + 1, déjà lues)
        lda bR
        cmp #15
        bcc @dn
        inc bR
        lda bR
        cmp #30
        bne @go
        lda #14
        sta bR
        bne @go
@dn:    dec bR
        bmi @rows_end
@go:    jmp @row
@rows_end:
        rts

.segment "BANK16"                       ; (3.71 : banque 21 -> 16)
trk_attr:
        ; attributs du court
        lda #$C0
        ldx #$23
        jsr _vram_adr
        lda PPUDATA
        ldx #0
:       lda PPUDATA
        sta _zb_at,x
        inx
        cpx #64
        bne :-
        lda #$FF
        ldx #0
:       sta _zb_map,x
        inx
        bne :-
        ; tuiles unies 0 à 3
        lda #0
        ldx #$10
        jsr _vram_adr
        ldx #0
@sc:    ldy #0
@sb:    txa
        cpy #8
        bcc :+
        lsr a
:       and #1
        beq :+
        lda #$FF
:       sta PPUDATA
        iny
        cpy #16
        bne @sb
        inx
        cpx #4
        bne @sc
        ; attributs : chaque tuile source devient un bloc de 16 x 16
        lda #0
        sta bN
@an:    ldx #$23
        lda bN
        beq :+
        ldx #$2B
:       lda #$C0
        jsr _vram_adr
        lda #0
        sta bR
@ar:    lda #0
        sta bC
@ac:    lda #3
        sta bJ
        lda #0
        sta bV
@aj:    lda bC                  ; sx = x0 + 2c + (j & 1)
        asl a
        adc bX0
        sta bSx
        lda bJ
        and #1
        clc
        adc bSx
        sta bSx
        lda bN                  ; sy = 15n + 2r + (j >> 1), 29 au plus
        beq :+
        lda #15
:       sta bSy
        lda bR
        asl a
        clc
        adc bSy
        sta bSy
        lda bJ
        lsr a
        clc
        adc bSy
        cmp #30
        bcc :+
        lda #29
:       sta bSy
        and #$FC
        asl a
        sta tmp1
        lda bSx
        lsr a
        lsr a
        clc
        adc tmp1
        tax
        lda _zb_at,x
        sta tmp1
        lda bSy
        and #2
        asl a
        sta tmp2
        lda bSx
        and #2
        ora tmp2
        tay
        lda tmp1
        cpy #0
        beq @sh0
@shl:   lsr a
        dey
        bne @shl
@sh0:   and #3
        sta tmp1
        lda bV
        asl a
        asl a
        ora tmp1
        sta bV
        dec bJ
        bpl @aj
        lda bV
        sta PPUDATA
        inc bC
        lda bC
        cmp #8
        beq :+
        jmp @ac
:       inc bR
        lda bR
        cmp #8
        beq :+
        jmp @ar
:
        inc bN
        lda bN
        cmp #2
        beq :+
        jmp @an
:       lda #4                  ; (pour trk_rows, appelée ensuite)
        sta bNx
        lda #15
        sta bR                  ; (ordre des rangées : voir trk_rows)
        lda #0
        sta bNq
        rts

; une rangée source (ROW, rangée bR) agrandie : deux rangées de tuiles
trk_out:
        ; deux rangées agrandies : écran du haut (rangées 0 à 14) ou du bas
        ldx #$20
        lda bR
        cmp #15
        bcc :+
        sbc #15
        ldx #$28
:       sta tmp1
        stx tmp2
        lda #0
        sta bQ
@orow:  lda tmp1
        lsr a
        lsr a
        clc
        adc tmp2
        tax
        lda tmp1
        asl a
        asl a
        asl a
        asl a
        asl a
        asl a
        ldy bQ
        beq :+
        ora #$20
:       jsr _vram_adr
        ldx #0
@oc:    stx bC
        lda ROW,x
        tax
        lda _zb_map,x
        ldy bR                  ; (rangées 0 et 1 : textes du ralenti, effacés)
        cpy #2
        bcc @blank
        cmp #80
        bcs @blank
        jsr qptr21
        ldy bQ
        lda (ptr2),y
        sta PPUDATA
        iny
        lda (ptr2),y
        sta PPUDATA
        bcc @oc2                ; (toujours : C = 0 après qptr21)
@blank: lda #0
        sta PPUDATA
        sta PPUDATA
@oc2:   ldx bC
        inx
        cpx #16
        bne @oc
        lda bQ
        bne :+
        lda #2
        sta bQ
        bne @orow
:       rts

; A : entrée de zb_q -> ptr2 = zb_q + A * 4
qptr21: ldx #0
        stx ptr2+1
        asl a
        rol ptr2+1
        asl a
        rol ptr2+1
        adc #<_zb_q
        sta ptr2
        lda ptr2+1
        adc #>_zb_q
        sta ptr2+1
        rts


.segment "BANK19"
rpad19:
        ldx #0
        stx ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        adc #<_rp_buf
        sta ptr1
        lda ptr1+1
        adc #>_rp_buf
        sta ptr1+1
        rts

; sprite X (indice OAM, déjà x 4), tuile A, à partir de ptr1 (trame) :
; x = (bx - T_X0) * 2 - 4 ; y = tY - T_CAM - 5 (y de l'OAM : une ligne plus haut)
put:    sta _oam_buf+1,x
        lda #3
        sta _oam_buf+2,x
        ldy #0
        lda (ptr1),y
        sec
        sbc T_X0
        asl a
        sec
        sbc #3                  ; (3.49 : centre de la balle sur le pixel doublé)
        clc
        adc T_DX                ; (3.49b) recalage du rebond, sur tout le vol
        sta _oam_buf+3,x
        lda tY
        sec
        sbc T_CAM
        sta tY
        lda tY+1
        sbc #0
        sta tY+1
        lda tY
        sec
        sbc #4
        sta tY
        lda tY+1
        sbc #0
        bne @off                ; (hors de l'écran : au-dessus ou loin dessous)
        lda tY
        cmp #232
        bcs @off
        adc T_DY                ; (C = 0)
        .byte $2C               ; (saute lda #$FF)
@off:   lda #$FF
        sta _oam_buf,x
        rts

; tY = A * 2 (16 bits)
dbly:   asl a
        sta tY
        lda #0
        rol a
        sta tY+1
        rts

; tY = (y - z) * 2 de la trame ptr1 (ou -1 : au-dessus de l'image)
ballv:  ldy #1
        lda (ptr1),y
        ldy #2
        sec
        sbc (ptr1),y
        bcs dbly
        lda #$FF
        sta tY
        sta tY+1
        rts

; u16 __fastcall__ trk_tick_f(u16)
_trk_tick_f:
        ; (3.49b) au départ : recalage de la balle tenue au rebond (trk_hold,
        ; relatif : balle fictive en 100, 100), ajouté par put à la balle, à
        ; son ombre et à sa traînée pendant tout le vol : la balle arrive sur
        ; sa place tenue sans sauter
        lda T_N
        bne @d0
        lda #100
        sta _oam_buf
        sta _oam_buf+3
        lda #23
        jsr pusha
        lda #<trk_hold
        ldx #>trk_hold
        jsr _bank_call
        lda _oam_buf+3
        sec
        sbc #100
        sta T_DX
        lda _oam_buf
        sec
        sbc #100
        sta T_DY
@d0:    lda T_K
        jsr rpad19
        ; caméra : l'ombre au milieu de l'écran, 4 px par trame au plus
        ldy #1
        lda (ptr1),y
        sec
        sbc #60
        bcs :+
        lda #0
:       cmp #120
        bcc :+
        lda #120
:       asl a                   ; cible (0 à 240)
        sec
        sbc T_CAM
        beq @cam
        bcc @up
        cmp #5
        bcc :+
        lda #4
:       clc
        adc T_CAM
        sta T_CAM
        jmp @cam
@up:    cmp #$FC                ; (écart de -1 à -4 : jusqu'à la cible)
        bcs :+
        lda #$FC
:       clc
        adc T_CAM
        sta T_CAM
@cam:   lda T_CAM
        ldx #0
        cmp #240
        bcc :+
        lda #0
        ldx #2
:       sta _scroll_y
        stx _scroll_nt
        lda #1                  ; (3.49b) joueurs agrandis (sprites 7 à 57, banque 1)
        jsr pusha
        lda #<trkp_tick
        ldx #>trkp_tick
        jsr _bank_call
        lda T_K
        jsr rpad19
        ; balle (sprite 0), ombre (1)
        jsr ballv
        ldx #0
        lda #0
        jsr put
        ldy #1
        lda (ptr1),y
        jsr dbly
        ldx #4
        lda #1
        jsr put
        ; traînée : la balle 3, 6, ... 15 trames plus tôt (sprites 2 à 6)
        lda #1
        sta bJ
@tr:    lda bJ
        asl a
        adc bJ                  ; 3 j
        sta bK
        lda bJ
        asl a
        asl a
        adc #4
        tax                     ; (1 + j) * 4
        lda bK
        cmp T_N
        beq :+
        bcc :+
        lda #$FF
        sta _oam_buf,x
        bne @trn
:       lda T_K
        sec
        sbc bK
        bcs :+
        adc #160
:       jsr rpad19
        jsr ballv
        lda bJ
        asl a
        asl a
        adc #4
        tax
        lda #2
        jsr put
@trn:   inc bJ
        lda bJ
        cmp #6
        bne @tr
        ; rebond : son, puis image tenue
        lda T_K
        cmp _hl_sbi
        bne @run
        lda T_H
        bne @hold
        lda _hl_sbin
        beq :+
        lda #7
        jsr _sfx_crowd
        jmp @hold
:       jsr _sfx_out
@hold:  lda #3                   ; (3.49b) balle tenue : déjà recalée (T_DX, T_DY) ; tuile 3,
        sta _oam_buf+1          ; ombre retirée (la balle est au sol)
        lda #$FF
        sta _oam_buf+4
        inc T_H
        lda T_H
        cmp #50
        lda #0
        rol a                   ; (1 à partir de 50 trames)
        ldx #0
        rts
@run:   lda _hl_sbi             ; trames restantes avant le rebond
        sec
        sbc T_K
        bcs :+
        adc #160
:       ldx #2
        cmp #7
        bcs :+
        ldx #4
:       stx tmp1
        inc T_S
        lda T_S
        cmp tmp1
        bcc @ret
        lda #0
        sta T_S
        inc T_N
        inc T_K
        lda T_K
        cmp #160
        bne @ret
        lda #0
        sta T_K
@ret:   lda #0
        tax
        rts

; ---------------------------------------------------------------------------
.segment "BANK23"
trk_hold: ; (3.49b) balle sur son point de rebond exact (fractions de pixel :
        ; demi-pixel du court), arrondi du côté qui garde le verdict de la
        ; vue x 4 : dehors et bonne sans toucher, loin de la ligne ; touchée,
        ; vers elle (put : centre au milieu du pixel doublé, + q - 1) ;
        ; balle au sol : son ombre (sprite 1) est dessous, retirée
        lda #$FF
        sta _oam_buf+4
        lda _hl_sfr
        and #63
        ldx #0
        jsr qcalc
        clc
        adc _oam_buf+3
        sec
        sbc #1
        sta _oam_buf+3
        lda _oam_buf
        cmp #$FF
        beq @hd
        lda _hl_sfr+1
        and #15
        sta tmp2
        lda _hl_sfr
        asl a
        rol tmp2
        asl a
        rol tmp2
        lda tmp2
        ldx #8
        jsr qcalc
        clc
        adc _oam_buf
        sec
        sbc #1
        sta _oam_buf
@hd:    ; (3.49b) balle de 5 px (tuile 3, colonnes et rangées 2 à 6) : son bord
        ; tourné vers la ligne reste où était celui du disque de 8 px (même
        ; écart, même verdict que la vue x 4) ; centrée sur l'autre axe
        lda #3
        sta _oam_buf+1
        ldx #3                  ; axe x (ligne verticale)
        lda _hl_sbd+1
        and #$08
        beq :+
        ldx #0                  ; axe y (ligne horizontale)
        lda _oam_buf
        cmp #$FF
        beq @h3
:       lda _hl_sbd+1
        and #$C0
        cmp #$80
        bne @nt
        ; touchée : centre (colonne 4) sur le bord de la ligne tourné vers la
        ; balle, à q = m / 32 px doublés du bord du disque (m : de combien la
        ; balle mord sur la ligne, 1/64 px du court, bits 0 à 9)
        lda _hl_sbd+1
        and #3
        asl a
        asl a
        asl a
        sta tmp1
        lda _hl_sbd
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        ora tmp1
        sta tmp1
        lda _hl_sbd+1
        and #$10
        beq @tl
        lda _oam_buf,x          ; bord gauche / haut + q - 4
        clc
        adc tmp1
        sec
        sbc #4
        sta _oam_buf,x
        rts
@tl:    lda _oam_buf,x          ; bord droit / bas (+ 7) - q - 4
        clc
        adc #3
        sec
        sbc tmp1
        sta _oam_buf,x
        rts
@nt:    lda _hl_sbd+1
        and #$10                ; balle à droite / en bas de la ligne : bord gauche / haut (0 -> 2)
        beq :+
        lda _oam_buf,x
        sec
        sbc #2
        sta _oam_buf,x
        rts
:       lda _oam_buf,x          ; à gauche / en haut : bord droit / bas (7 -> 6)
        clc
        adc #1
        sta _oam_buf,x
@h3:    rts

; (3.49b) A : fraction (0 à 63, 1/64 px du court), X : 0 axe x, 8 axe y
; (bit 3 du poids fort de hl_sbd : ligne horizontale) -> A : q (0 à 2),
; pixels doublés à ajouter. Axe de la ligne jugée : plafond si la balle est
; à droite / en bas de la ligne (sd, bit 12), plancher sinon, inversé pour
; une balle touchée (k = 2 : vers la ligne) ; autre axe : arrondi
qcalc:  sta tmp1
        txa
        eor _hl_sbd+1
        and #$08
        bne @rnd
        lda _hl_sbd+1
        and #$10
        sta tmp2                ; sd
        lda _hl_sbd+1
        and #$C0
        cmp #$80
        bne :+
        lda tmp2                ; touchée (k = 2) : vers la ligne
        eor #$10
        sta tmp2
:       ldx #0
        lda tmp2
        beq @add
        ldx #31
        bne @add
@rnd:   ldx #16
@add:   txa
        clc
        adc tmp1
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        rts


; ---------------------------------------------------------------------------
; (3.49b) joueurs dans la caméra x 2, animés. Leurs tuiles (table $1000)
; seraient écrasées par la bande agrandie, et la copie pendant le VBlank
; (96 octets par trame) ne suffirait pas à suivre leurs poses : avant la
; bande, l'écran coupé, trkp_build (banque 27) dessine les joueurs de chaque
; trame rejouée (rp_person_f, banque 3 : comme le ralenti), relève leurs
; tuiles et écrit leurs 4 quarts agrandis en $0000 (la table des sprites
; pendant le zoom), dans les cases que la bande ne lit pas (trkp_scale,
; banque 10). À chaque trame, trkp_tick (banque 1) redessine les joueurs de
; la trame montrée (sprites 58 à 63) et remplace chaque tuile par ses quarts
; (sprites 7 à 57). Même suite d'appels dans les deux passes (état de course
; remis comme au départ ; rp_slow à 0 à la première présentation de chaque
; trame seulement) : mêmes tuiles.
PL_N  = _zb_nt+7        ; tuiles retenues
pK    = _zb_nt+24       ; trame
pP    = _zb_nt+25       ; joueur
pE    = _zb_nt+26       ; entrée OAM lue (x 4)
pO    = _zb_nt+27       ; prochaine entrée écrite (x 4)
pA    = _zb_nt+30       ; prochaine case libre ($0000)
pI    = _zb_nt+31       ; indice dans la liste
LT    = _zb_nt+48       ; tuiles sources (60)
LQ    = _zb_out+16      ; leurs 4 quarts (60 x 4, $FF : vide) : zb_sx à zb_spr
                        ; (highlight.c, 240 octets à la suite de zb_out ; zoom_build seulement)
NL    = 60
USED  = _zb_q           ; cases de $0000 lues par la bande (32 octets, préparation)
RSAV  = _zb_q+32        ; état de course des 17 personnages (102 octets)
pQ    = _zb_q+140
qX    = _zb_q+144       ; (tick : x et y de l'OAM des 4 quarts ; y = $FF : caché)
qY    = _zb_q+148
pAt   = _zb_q+152

; --- recherche et dessin, en double (banques 1 et 27) ---
.macro PLAYER_FNS rp, dr, fd
; ptr1 = rp_buf + A * 16
rp:     ldx #0
        stx ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        asl a
        rol ptr1+1
        adc #<_rp_buf
        sta ptr1
        lda ptr1+1
        adc #>_rp_buf
        sta ptr1+1
        rts
; joueur pP de la trame pK dessiné en sprites 58 à 63 (à plat) s'il est
; dans la bande (x - T_X0 de -8 à 135) ; C = 1 sinon
dr:     lda pK
        jsr rp
        lda pP
        asl a
        adc pP
        adc #4
        tay
        lda (ptr1),y
        sec
        sbc T_X0
        clc
        adc #8
        cmp #144
        bcs :+
        lda #232
        sta _oam_i
        lda #3
        jsr pusha
        lda #<_rp_person_f
        ldx #>_rp_person_f
        jsr pushax
        lda pK
        ldx pP
        jsr _far_call
        clc
:       rts
; tuile A -> pI (indice dans la liste), C = 0 ; C = 1 : absente (A gardé)
fd:     ldx #0
:       cpx PL_N
        bcs :++
        cmp LT,x
        beq :+
        inx
        bne :-
:       stx pI
        clc
        rts
:       sec
        rts
.endmacro

.segment "RODATA27"
        PLAYER_FNS rpadP1, drawp1, find1

; état de course des personnages : X = 0 garder, 1 remettre
rsave:  ldy #101
@r:     cpx #0
        bne :+
        lda _run_x,y
        sta RSAV,y
        jmp @n
:       lda RSAV,y
        sta _run_x,y
@n:     dey
        bpl @r
        rts

trkp_build:
        lda #$38                ; balle jaune, contour et ombre sombres (3.49b : venu de trk_build_f, banque 22 pleine)
        sta _pal_buf+16+13
        lda #$0F
        sta _pal_buf+16+14
        lda #10                 ; cases de $0000 lues par la bande
        jsr pusha
        lda #<trkp_used
        ldx #>trkp_used
        jsr _bank_call
        ldx #0
        stx PL_N
        jsr rsave
        lda _persp
        pha
        lda _rp_slow
        pha
        lda #0
        sta _persp
        sta _rp_slow
        lda T_K
        sta pK
@fr:    lda #0
        sta pP
@pl:    jsr drawp1
        bcs @pn
        lda #232
@en:    sta pE
        tax
        lda _oam_buf,x
        cmp #$EF
        bcs @enx
        lda _oam_buf+1,x
        jsr find1
        bcc @enx
        ldx PL_N
        cpx #NL
        bcs @enx
        sta LT,x
        lda #10                 ; ses quarts agrandis (LQ + PL_N * 4)
        jsr pusha
        lda #<trkp_scale
        ldx #>trkp_scale
        jsr _bank_call
        inc PL_N
@enx:   lda pE
        clc
        adc #4
        bne @en
@pn:    inc pP
        lda pP
        cmp _npl
        bcc @pl
        lda pK
        cmp _hl_sbi
        beq @fe
        clc
        adc #1
        cmp #160
        bcc :+
        lda #0
:       sta pK
        jmp @fr
@fe:    ldx #1
        jsr rsave
        pla
        sta _rp_slow
        pla
        sta _persp
        lda #$FF
        ldx #0
:       sta _oam_buf,x
        inx
        bne :-
        lda #2                  ; la bande (banque 2)
        jsr pusha
        lda #<trk_rows
        ldx #>trk_rows
        jmp _bank_call

.segment "RODATA10"
bitm1:  .byte $01, $02, $04, $08, $10, $20, $40, $80
dbl1:   .byte $00, $03, $0C, $0F, $30, $33, $3C, $3F, $C0, $C3, $CC, $CF, $F0, $F3, $FC, $FF

.segment "RODATA10"
; cases de $0000 lues par la bande (rangées 0 à 29, colonnes bX0 à + 15)
; et 0 à 2 (balle, ombre, point) : marquées dans USED
trkp_used:
        ldx #31
        lda #0
:       sta USED,x
        dex
        bpl :-
        lda #$0F                ; (tuiles 0 à 3 : balle, ombre, point, balle tenue)
        sta USED
        lda #4
        sta pA
        lda #0
        sta pI
@ur:    lda pI
        lsr a
        lsr a
        lsr a
        ora #$20
        tax
        lda pI
        asl a
        asl a
        asl a
        asl a
        asl a
        ora bX0
        jsr _vram_adr
        lda PPUDATA
        ldy #16
@uc:    lda PPUDATA
        sta tmp1
        lsr a
        lsr a
        lsr a
        tax
        sty tmp2
        lda tmp1
        and #7
        tay
        lda bitm1,y
        ldy tmp2
        ora USED,x
        sta USED,x
        dey
        bne @uc
        inc pI
        lda pI
        cmp #30
        bne @ur
        rts

; case libre de $0000 -> A, C = 0 ; C = 1 : plus de place
alloc:  lda pA
        beq @full
        lsr a
        lsr a
        lsr a
        tax
        lda pA
        inc pA
        and #7
        tay
        lda bitm1,y
        and USED,x
        bne alloc
        lda bitm1,y
        ora USED,x
        sta USED,x
        lda pA
        sec
        sbc #1
        clc
        rts
@full:  sec
        rts

; tuile LT[PL_N] de $1000 : 4 quarts agrandis écrits en $0000 (cases
; libres), leurs cases dans LQ + PL_N * 4 ($FF : quart vide, ou plus de place)
trkp_scale:
        ldx PL_N
        lda LT,x
        pha
        lsr a
        lsr a
        lsr a
        lsr a
        ora #$10
        tax
        pla
        asl a
        asl a
        asl a
        asl a
        jsr _vram_adr
        lda PPUDATA
        ldx #0
:       lda PPUDATA
        sta _zb_src,x
        inx
        cpx #16
        bne :-
        lda PL_N
        asl a
        asl a
        sta pI
        lda #0
        sta pQ
@q:     ldy #0                  ; rangée de sortie
        sty tmp3                ; (non vide)
@qr:    tya
        lsr a
        sta tmp1
        lda pQ
        and #2
        asl a                   ; (q >> 1) * 4
        adc tmp1
        tax                     ; rangée source
        lda _zb_src,x
        jsr nib1
        sta _zb_out,y
        lda _zb_src+8,x
        jsr nib1
        sta _zb_out+8,y
        iny
        cpy #8
        bne @qr
        lda #$FF
        ldx tmp3
        beq @qs                 ; quart vide
        jsr alloc
        bcs @qf
        pha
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
        ldx tmp1
        jsr _vram_adr
        ldx #0
:       lda _zb_out,x
        sta PPUDATA
        inx
        cpx #16
        bne :-
        pla
        .byte $2C               ; (bit : saute le lda suivant)
@qf:    lda #$FF
@qs:    ldx pI
        sta LQ,x
        inc pI
        inc pQ
        lda pQ
        cmp #4
        bne @q
        rts

; octet A : moitié gauche (q pair) ou droite agrandie deux fois, cumulée
; dans tmp3 ; X, Y gardés
nib1:   sta tmp1
        lda pQ
        lsr a
        lda tmp1
        bcs :+
        lsr a
        lsr a
        lsr a
        lsr a
:       and #15
        stx tmp2
        tax
        lda dbl1,x
        ldx tmp2
        pha
        ora tmp3
        sta tmp3
        pla
        rts

.segment "RODATA1"
        PLAYER_FNS rpadP27, drawp27, find27

; chaque trame de la caméra : joueurs de la trame T_K, agrandis
trkp_tick:
        lda _persp
        pha
        lda _rp_slow
        pha
        lda #0
        sta _persp
        lda T_S
        ora T_H
        sta _rp_slow            ; (0 : première présentation de la trame)
        lda T_K
        sta pK
        lda #28
        sta pO
        lda #0
        sta pP
@pl:    jsr drawp27
        bcs @pn
        lda #232
@en:    sta pE
        jsr conv
        lda pE
        clc
        adc #4
        bne @en
@pn:    inc pP
        lda pP
        cmp _npl
        bcc @pl
        ; sprites non utilisés et ceux du passage (58 à 63) : cachés
        lda #$FF
        ldx pO
:       sta _oam_buf,x
        inx
        inx
        inx
        inx
        bne :-
        pla
        sta _rp_slow
        pla
        sta _persp
        rts

; entrée pE (une tuile d'un joueur, à plat) -> ses quarts agrandis
cvr:    rts
conv:   ldx pE
        lda _oam_buf,x
        cmp #$EF
        bcs cvr
        adc #1                  ; y de l'OAM des quarts du haut :
        asl a                   ; (y + 1) * 2 - T_CAM - 1 (16 bits)
        sta tmp1
        lda #0
        rol a
        sta tmp2
        lda tmp1
        clc
        sbc T_CAM
        sta tmp1
        lda tmp2
        sbc #0
        sta tmp2
        ldy #0
        jsr row
        lda tmp1
        clc
        adc #8
        sta tmp1
        bcc :+
        inc tmp2
:       ldy #2
        jsr row
        lda _oam_buf+3,x        ; x agrandi : (x - T_X0) * 2
        sec
        sbc T_X0
        bcc cvr
        cmp #128
        bcs cvr
        asl a
        sta qX
        sta qX+2
        adc #8
        sta qX+1
        sta qX+3
        bcc :+
        lda #$FF                ; (colonne de droite hors de l'écran : cachée)
        sta qY+1
        sta qY+3
:       lda _oam_buf+2,x
        sta pAt
        ldy #0                  ; quart source = quart affiché ^ miroirs
        asl a                   ; (bit 7 : vertical)
        bcc :+
        ldy #2
:       asl a                   ; (bit 6 : horizontal)
        tya
        bcc :+
        ora #1
:       sta tmp3
        lda _oam_buf+1,x
        jsr find27
        bcs cvr
        lda pI
        asl a
        asl a
        sta tmp2                ; LQ + i * 4
        lda #0
        sta pQ
@q:     lda pQ
        eor tmp3
        clc
        adc tmp2
        tay
        lda LQ,y
        cmp #$FF
        beq @qn
        sta tmp1
        ldy pQ
        lda qY,y
        cmp #232
        bcs @qn
        ldx pO
        cpx #232
        bcs @qn
        sta _oam_buf,x
        lda tmp1
        sta _oam_buf+1,x
        lda pAt
        sta _oam_buf+2,x
        lda qX,y
        sta _oam_buf+3,x
        inx
        inx
        inx
        inx
        stx pO
@qn:    inc pQ
        lda pQ
        cmp #4
        bne @q
@r:     rts

; rangée Y (0 ou 2) des quarts : y de l'OAM tmp1 / tmp2 (16 bits), $FF hors
; de l'écran ; X gardé
row:    lda tmp2
        bne :+
        lda tmp1
        cmp #232
        bcc :++
:       lda #$FF
:       sta qY,y
        sta qY+1,y
        rts
