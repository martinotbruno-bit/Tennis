; Royal Martinot — (3.75) plongeon en 4 étapes (banque 30)
; envol (_dive_t 39-37), vol (36-34), réception et glissade au sol (33-18),
; appui sur la main (17-13). La pose 21 a deux jeux de 6 tuiles (A vu de
; dos, B vu de face ; fin de la zone partagée, libre pendant l'échange :
; jeu R chargé) : on montre l'un (par la vue, _view_x) pendant que l'étape
; suivante se charge dans l'autre, 3 tuiles par image au plus (tampon VRAM,
; swap_put). Un seul plongeur à la fois ; au club nudiste, le plongeon
; d'origine ; au ralenti (_dive_t à 0, pose 21 rejouée), la réception.
; Appelé par slot_tick (cer.c) après le calcul des poses, en match et au
; ralenti. Étapes : [étape * 2 + joueuse] (8-9 : au naturel), tuiles dans
; dive_chr, index dans dive_idx (banque 23, gen_assets.py).
.export _dive_tick
.import _dive_t, _pose_now, _swap_on, _swap_nude, _view_x, _swp_dst
.import _npl, _cfg, _char_female, _sc_swap, _far_call, _swap_put, _bank_read
.import _dive_idx, _dive_tl, _dive_chr
.import pusha, pushax

CFG_CHR = 6
BANK_DIVE = 23                  ; banque de dive_chr
BANK_SWAP = 13                  ; banque de swap_put

.segment "SAVEWK"                ; (après les blocs sauvegardés : rien ne bouge)
have:   .res 2                  ; étape chargée dans A, B ($80 | étape : en cours ; $FF : rien)
dpos:   .res 2                  ; tuiles déjà chargées de l'étape en cours
dvp:    .res 1                  ; plongeur suivi ($FF : aucun)
gg:     .res 1                  ; 1 : joueuse
bb:     .res 1
ff:     .res 1
cnt:    .res 1
sbv:    .res 1
sfv:    .res 1
srcl:   .res 1
srch:   .res 1
tbuf:   .res 16
idxv:   .res 1

.segment "RODATA30"
; phases depuis l'envol : seuil de _dive_t, jeu montré, étape montrée,
; jeu à charger ($FF : aucun), étape à charger
ph_t:   .byte 37, 34, 18, 13
ph_sb:  .byte 0, 1, 0, 1
ph_sf:  .byte 0, 2, 4, 6
ph_nb:  .byte 1, 0, 1, $FF
ph_nf:  .byte 2, 4, 6, 0

.segment "BANK30"
_dive_tick:
    lda _swap_on
    cmp #2
    beq @on
    lda #$FF                    ; jeu C par-dessus : plus rien de chargé
    sta have
    sta have+1
@rel:
    ldx dvp
    cpx #4
    bcs :+
    lda #0
    sta _view_x,x
:   lda #$FF
    sta dvp
    rts
@on:
    ldx dvp
    cpx #4
    bcs @find
    lda _dive_t,x
    cmp #13
    bcs @go
    lda #0
    sta _view_x,x
@find:
    ldx #0
@fl:
    cpx _npl
    bcs @rel
    lda _dive_t,x
    cmp #13
    bcs @fd
    lda _pose_now,x
    and #63
    cmp #21
    beq @fd
    inx
    bne @fl
@fd:
    stx dvp
@go:
    ldy _cfg+CFG_CHR,x
    lda _char_female,y
    beq :+
    lda #1
:   sta gg
    lda #0
    sta sbv
    lda _swap_nude
    beq :+
    lda #8                      ; au naturel : plongeon d'origine dans A
    bne @only
:   lda _dive_t,x
    cmp #13
    bcs :+
    lda #4                      ; ralenti : la réception dans A
@only:
    sta sfv
    lda #$FF
    sta bb
    bne @show
:   cmp #40
    bcc @fly
    lda #0                      ; élan en fente : l'envol se charge dans A
    sta bb
    lda gg
    sta ff
    jsr load
    ldx dvp
    lda #0
    sta _view_x,x
    rts
@fly:
    ldy #0
:   cmp ph_t,y
    bcs :+
    iny
    bne :-
:   lda ph_sb,y
    sta sbv
    lda ph_sf,y
    sta sfv
    lda ph_nb,y
    sta bb
    lda ph_nf,y
    clc
    adc gg
    sta ff
@show:
    lda sfv
    clc
    adc gg
    sta sfv
    lda bb                      ; étape montrée d'abord, puis la suivante
    pha
    lda ff
    pha
    lda sbv
    sta bb
    lda sfv
    sta ff
    jsr load
    pla
    sta ff
    pla
    sta bb
    cmp #2
    bcs :+
    ldx sbv
    lda have,x
    cmp sfv
    bne :+
    jsr load
:   ldx dvp
    txa
    and #1
    eor _sc_swap
    eor sbv
    sta _view_x,x
    rts

; charge l'étape ff dans le jeu bb (3 tuiles au plus par image)
load:
    ldx bb
    lda have,x
    cmp ff
    bne :+
    rts
:    lda ff
    ora #$80
    cmp have,x
    beq :+
    sta have,x
    lda #0
    sta dpos,x
:   lda #3
    sta cnt
@lp:
    ldx bb
    lda dpos,x
    cmp #6
    bcc :+
    jmp @done
:   ; destination : $1000 + 16 * (dive_tl + 6 * jeu + i)
    cpx #0
    beq :+
    clc
    adc #6
:   clc
    adc _dive_tl
    ldy #$01                    ; ($10 >> 4 : octet fort décalé avec la tuile)
    sty _swp_dst+1
    jsr mul16
    sta _swp_dst
    sty _swp_dst+1
    ; source : dive_chr + 16 * dive_idx[6 * étape + i]
    lda ff
    asl a
    adc ff
    asl a
    adc dpos,x
    pha                         ; index de la tuile (banque 23, bank_read)
    lda #BANK_DIVE
    jsr pusha
    lda #<idxv
    ldx #>idxv
    jsr pushax
    pla
    clc
    adc #<_dive_idx
    ldx #>_dive_idx
    bcc :+
    inx
:   jsr pushax
    lda #1
    ldx #0
    jsr _bank_read
    lda idxv
    ldy #0
    jsr mul16
    clc
    adc #<_dive_chr
    sta srcl
    tya
    adc #>_dive_chr
    sta srch
    lda #BANK_DIVE              ; tuile copiée en RAM (bank_read), puis
    jsr pusha                   ; mise dans le tampon VRAM (swap_put,
    lda #<tbuf                  ; banque 13)
    ldx #>tbuf
    jsr pushax
    lda srcl
    ldx srch
    jsr pushax
    lda #16
    ldx #0
    jsr _bank_read
    lda #BANK_SWAP
    jsr pusha
    lda #<_swap_put
    ldx #>_swap_put
    jsr pushax
    lda #<tbuf
    ldx #>tbuf
    jsr _far_call
    cmp #0
    beq @ret2                   ; tampon plein : la suite à l'image suivante
    ldx bb
    inc dpos,x
    dec cnt
    beq @done
    jmp @lp
@done:
    lda dpos,x
    cmp #6
    bne @ret
    lda ff
    sta have,x
@ret:
@ret2:
    rts

; A (+ Y : octet fort de départ) * 16 -> A (faible), Y (fort)
mul16:
    sty srch
    asl a
    rol srch
    asl a
    rol srch
    asl a
    rol srch
    asl a
    rol srch
    ldy srch
    rts
