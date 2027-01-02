; Royal Martinot — (3.97) chargement des jeux de tuiles par phase (extras.c :
; swap_sync, swap_tick, par far_call ; banque 13, celle des jeux). Le jeu 1
; habillé est fait des tuiles d'origine (tiles.chr, banque 2 : pas de 2e
; exemplaire) ; les jeux nus n'ont que leurs NUDE_CUT premières
; tuiles, la suite est celle du jeu habillé (gen_assets.py).
.export _swap_sync13, _swap_one13
.import _swap_nude, _pn_buf, _swap_put, _chr_copy, _bank_read, _chr_data
.import _swap_nudeC, _swap_nudeR, _swap_nudeF, _swap_chrR, _swap_chrF
.import pusha, pushax
.importzp ptr1, tmp1
.include "assets_swap.inc"

DST = $1000 + SWAP_BASE * 16

.segment "WBSS"
sw_bk:  .res 1                  ; banque de la source
sw_n:   .res 1

.segment "BANK13"

; source du jeu A à partir de la tuile X : A/X, banque dans sw_bk
s_src:
    ldy #13
    sty sw_bk
    cmp #1
    bne @rf
    cpx #NUDE_CUT_C
    bcs @oc
    lda _swap_nude
    bne @nc
@oc:lda #2
    sta sw_bk
    lda #<(_chr_data + DST)
    ldx #>(_chr_data + DST)
    rts
@nc:lda #<_swap_nudeC
    ldx #>_swap_nudeC
    rts
@rf:cmp #3
    beq @f
    cpx #NUDE_CUT_R
    bcs @dr
    lda _swap_nude
    beq @dr
    lda #<_swap_nudeR
    ldx #>_swap_nudeR
    rts
@dr:lda #<_swap_chrR
    ldx #>_swap_chrR
    rts
@f: cpx #NUDE_CUT_F
    bcs @df
    lda _swap_nude
    beq @df
    lda #<_swap_nudeF
    ldx #>_swap_nudeF
    rts
@df:lda #<_swap_chrF
    ldx #>_swap_chrF
    rts

; chr_copy(sw_bk, A/X, DST, sw_n x 16)
copy:
    pha
    lda sw_bk
    jsr pusha
    pla
    jsr pushax
    lda #<DST
    ldx #>DST
    jsr pushax
    lda sw_n
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda sw_n
    asl a
    asl a
    asl a
    asl a
    jmp _chr_copy

; u16 __fastcall__ swap_sync13(u16 jeu | nombre de tuiles << 8) : tout le
; jeu (rendu coupé) ; nu (jeux R, F) : le jeu habillé, puis les tuiles nues
_swap_sync13:
    pha
    stx sw_n
    ldy _swap_nude
    beq @one
    ldx #255
    jsr s_src
    jsr copy
    pla
    pha
    tay
    ldx cut-1,y
    stx sw_n
@one:
    pla
    ldx #0
    jsr s_src
    jsr copy
    lda #0
    tax
    rts
cut:.byte NUDE_CUT_C, NUDE_CUT_R, NUDE_CUT_F

; u16 __fastcall__ swap_one13(u16 jeu | tuile << 8) : une tuile (swap_put,
; tampon VRAM ; 0 : tampon plein). Tuile d'origine : lue en banque 2 dans
; pn_buf (train.c)
_swap_one13:
    stx sw_n
    jsr s_src
    sta ptr1
    stx ptr1+1
    lda sw_n                    ; + tuile x 16 (octet haut d'abord : lsr touche la retenue)
    lsr a
    lsr a
    lsr a
    lsr a
    sta tmp1
    lda sw_n
    asl a
    asl a
    asl a
    asl a
    clc
    adc ptr1
    sta ptr1
    lda ptr1+1
    adc tmp1
    sta ptr1+1
    lda sw_bk
    cmp #2
    bne @put
    jsr pusha
    lda #<_pn_buf
    ldx #>_pn_buf
    jsr pushax
    lda ptr1
    ldx ptr1+1
    jsr pushax
    lda #16
    ldx #0
    jsr _bank_read
    lda #<_pn_buf
    sta ptr1
    lda #>_pn_buf
    sta ptr1+1
@put:
    lda ptr1
    ldx ptr1+1
    jmp _swap_put
