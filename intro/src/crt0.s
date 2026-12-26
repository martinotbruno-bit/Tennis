; =========================================================================
; Londres 1903 (séquence d'ouverture de Royal Martinot) : amorce, NMI et
; primitives matérielles. MMC3 (dans la ROM du jeu, voir tools/layout.py).
; Le jeu, à l'allumage, place la banque 7 et appelle $A000 (BOOT) : on copie
; le moteur en RAM de cartouche ($6000, NMI en tête ; $7B00), on joue
; l'histoire puis on rend la main (rts) au démarrage du jeu, qui efface tout.
; Pendant l'intro, $0100 bit 7 détourne la NMI du jeu vers $6000.
; Fonctions « _nom » appelables en C (fastcall cc65 : dernier argument A/X).
; =========================================================================

.export __STARTUP__ : absolute = 1
.export _sh6, _sh7, _map_pages, map6, map7, _snd_mode
.export _title_f, _vig_run_f, _vignette_f, _knight_f, _finale_f
.import _title, _vig_run, _vignette, _knight, _finale
.include "layout.inc"
.export _frame_cnt, _pal_buf, _pal_dirty, _fade, _scroll_x, _scroll_y, _scroll_nt
.export _vbuf, _vbuf_n, _oam, _pad, _pad_new
.export _wait_frame, _ppu_off, _ppu_on, _vram_adr, _vram_put, _vram_fill
.export _set_bank, _vram_unrle, _vram_tiles, _rand8, _bail, _split_y
.import _main, zerobss, copydata, _music_tick, _music_stop
.import __CSTACK_START__, __CSTACK_SIZE__
.importzp sp, ptr1, ptr2, tmp1, tmp2

MMC3_SEL  = $8000
MMC3_DATA = $8001
INTRO_ON  = $0100               ; (fond de la pile : jamais atteint) bit 7 : la NMI du jeu saute en $6000
PPUCTRL   = $2000
PPUMASK   = $2001
PPUSTATUS = $2002
OAMADDR   = $2003
PPUSCROLL = $2005
PPUADDR   = $2006
PPUDATA   = $2007
OAMDMA    = $4014
JOY1      = $4016

CTRL_VAL  = %10001000          ; NMI, sprites en $1000, fond en $0000

.segment "OAM"
_oam:       .res 256
.segment "VRAMBUF"
_vbuf:      .res 192            ; [hi, lo, n, données]... (hi = $FF : fin)

.segment "ZEROPAGE"
_frame_cnt: .res 1
nmi_ready:  .res 1
_pal_dirty: .res 1
_fade:      .res 1              ; 0 (normal) à 4 (noir)
_scroll_x:  .res 1
_scroll_y:  .res 1
_scroll_nt: .res 1
_vbuf_n:    .res 1              ; octets écrits dans vbuf
_pad:       .res 1
_pad_new:   .res 1
ppu_mask:   .res 1
seed:       .res 2
_split_y:   .res 1              ; (0 : aucune) rangée où le fond passe à la table $1000 (sprite 0)
ntmp:       .res 1              ; (NMI : jamais tmp1 du C)
saved_s:    .res 1              ; pile matérielle à l'appel de main (bail)
_sh6:       .res 1              ; pages de 8 Ko en $8000 (R6) et $A000 (R7)
_sh7:       .res 1
sel_sh:     .res 1              ; dernier registre choisi (la NMI le rétablit)

.segment "BSS"
_pal_buf:   .res 32
_snd_mode:  .res 1              ; réglage SON du jeu : 0 tout, 1 bruitages seuls, 2 aucun

.segment "BOOT"
; (page haute de la banque 7, appelée à l'allumage par le jeu ou par le talon
; autonome, la page 15 en $A000 : rien d'autre n'est prêt)
boot:
    ldx #$40
    stx $4017                   ; pas d'IRQ de trame
    ldx #0
    stx PPUCTRL
    stx PPUMASK
    stx $4010
    stx $4015
    bit PPUSTATUS
:   bit PPUSTATUS               ; (1re image : la 2e est attendue par wstart)
    bpl :-
    stx $A000                   ; MMC3 : miroir vertical, PRG-RAM, IRQ coupée, CHR à l'identité
    lda #$80
    sta $A001
    sta $E000
@chr:
    stx MMC3_SEL
    lda chr_regs,x
    sta MMC3_DATA
    inx
    cpx #6
    bne @chr
    ldy #0
@chunk:
    lda wcopy,y                 ; page de 8 Ko en $8000, source, destination, longueur
    beq @go
    ldx #6
    stx MMC3_SEL
    sta MMC3_DATA
    lda wcopy+1,y
    sta ptr1
    lda wcopy+2,y
    sta ptr1+1
    lda wcopy+3,y
    sta ptr2
    lda wcopy+4,y
    sta ptr2+1
    lda wcopy+5,y
    sta tmp1
    lda wcopy+6,y
    sta tmp2
    tya
    pha
    ldy #0
@cp:
    lda (ptr1),y
    sta (ptr2),y
    iny
    bne :+
    inc ptr1+1
    inc ptr2+1
:   lda tmp1
    bne :+
    dec tmp2
:   dec tmp1
    lda tmp1
    ora tmp2
    bne @cp
    pla
    clc
    adc #7
    tay
    bne @chunk
@go:
    jmp wstart
chr_regs:
    .byte 0, 2, 4, 5, 6, 7
wcopy:
    WCOPY_TABLE
    .byte 0

.segment "CODE"
wstart:
    ldx #0
    txa
@clr:
    sta $00,x                   ; (pas la page $01 : la pile du jeu, l'adresse de retour)
    sta $0300,x
    sta $0400,x
    sta $0500,x
    sta $0600,x
    sta $0700,x
    inx
    bne @clr
    lda #$F8
@oam:
    sta $0200,x
    inx
    bne @oam
:   bit PPUSTATUS
    bpl :-
    lda #$3F                    ; palette noire dès la mise sous tension
    sta PPUADDR
    stx PPUADDR                 ; (x = 0)
    lda #$0F
@pz:
    sta PPUDATA
    inx
    cpx #32
    bne @pz
    lda #<(__CSTACK_START__ + __CSTACK_SIZE__)
    sta sp
    lda #>(__CSTACK_START__ + __CSTACK_SIZE__)
    sta sp+1
    jsr zerobss
    jsr copydata
    ; réglage SON des réglages sauvegardés du jeu, s'ils sont valides (même
    ; contrôle que so_load, stats.c : « PO », somme tournante depuis $5A)
    lda GAME_SO
    cmp #'P'
    bne @snd
    lda GAME_SO+1
    cmp #'O'
    bne @snd
    lda #$5A
    ldx #0
@sum:
    asl a                       ; (s << 1) | (s >> 7)
    adc #0
    eor GAME_SO+2,x
    inx
    cpx #GAME_NOPT
    bne @sum
    cmp GAME_SO+2+GAME_NOPT
    bne @snd
    lda GAME_SO+2+GAME_OPT_SOUND
    cmp #3
    bcs @snd
    sta _snd_mode
@snd:
    lda #$FF
    sta _vbuf
    lda #$5A
    sta seed
    lda #4
    sta _fade
    lda #S1_PAGE
    jsr map6
    lda #S1_PAGE+1
    jsr map7
    lda #$80
    sta INTRO_ON
    lda #CTRL_VAL
    sta PPUCTRL
    tsx
    stx saved_s
    jsr _main
wend:
    jsr _music_stop
    lda #4
    sta _fade
    sta _pal_dirty
    jsr _wait_frame
    jsr _ppu_off
    lda #0                      ; fin : NMI coupée, son coupé, rien ne reste
    sta PPUCTRL
    sta PPUMASK
    sta INTRO_ON
    sta $4015
    tax
:   sta $7B00,x                 ; (tampons du jeu, non sauvegardés : laissés à zéro)
    sta $7C00,x
    sta $7D00,x
    sta $7E00,x
    inx
    bne :-
:   sta $7F00,x
    inx
    bpl :-
    rts

; void bail(void) : START, on quitte tout de suite (pile de l'appel de main)
_bail:
    ldx saved_s
    txs
    jmp wend

; map6 / map7 : page de 8 Ko A en $8000 / $A000 (X et Y conservés)
map6:
    sta _sh6
    lda #6
    sta sel_sh
    sta MMC3_SEL
    lda _sh6
    sta MMC3_DATA
    rts
map7:
    sta _sh7
    lda #7
    sta sel_sh
    sta MMC3_SEL
    lda _sh7
    sta MMC3_DATA
    rts

; void __fastcall__ map_pages(u16 p) : p & $FF en $8000, p >> 8 en $A000
_map_pages:
    jsr map6
    txa
    jmp map7

; void __fastcall__ set_bank(u8 b) : banque de 16 Ko b en $8000-$BFFF
_set_bank:
    asl a
    jsr map6
    lda _sh6
    clc
    adc #1
    jmp map7

; relais : le récit (banque 17) appelle les gros plans (page haute de la banque 7)
.macro relay name, fn
name:
    pha
    lda #S2_PAGE
    jsr map7
    pla
    jsr fn
    lda #S1_PAGE+1
    jmp map7
.endmacro
    relay _title_f, _title
    relay _vig_run_f, _vig_run
    relay _vignette_f, _vignette
    relay _knight_f, _knight
    relay _finale_f, _finale

.segment "NMI"
nmi:
    pha
    txa
    pha
    tya
    pha
    lda nmi_ready
    bne :+
    jmp @audio
:   lda ppu_mask
    bne :+
    jmp @nodraw
:
    lda #0
    sta OAMADDR
    lda #>_oam
    sta OAMDMA
    ; palette prioritaire : le tampon VRAM attend alors la trame suivante
    ; (retour vertical trop court pour les deux)
    lda _pal_dirty
    beq :+
    jmp @pal
:   ; tampon VRAM (72 octets au plus, voir vb_open)
    ldx #0
@vb:
    lda _vbuf,x
    cmp #$FF
    beq @vbend
    sta PPUADDR
    lda _vbuf+1,x
    sta PPUADDR
    ldy _vbuf+2,x
    inx
    inx
    inx
@vbl:
    lda _vbuf,x
    sta PPUDATA
    inx
    dey
    bne @vbl
    jmp @vb
@vbend:
    lda #$FF
    sta _vbuf
    lda #0
    sta _vbuf_n
    ; palette (avec le fondu : -16 par cran, noir au-dessous de $00)
    lda _pal_dirty
    beq @nopal
@pal:
    lda #$3F
    sta PPUADDR
    lda #$00
    sta PPUADDR
    lda _fade
    asl a
    asl a
    asl a
    asl a
    sta ntmp
    ldx #0
@pl:
    lda _pal_buf,x
    ldy _fade
    cpy #4
    bcs @blk                    ; fondu 4 : tout noir
    sec
    sbc ntmp
    bcs :+
    clc                         ; un pas sous zéro : teinte la plus sombre ($0x)
    adc #$10
    bcs :+
@blk:
    lda #$0F
:   cmp #$0D                    ; ($0D : noir interdit)
    bne :+
    lda #$0F
:   sta PPUDATA
    inx
    cpx #32
    bne @pl
    lda #0
    sta _pal_dirty
@nopal:
    lda #0
    sta PPUADDR
    sta PPUADDR
    lda _scroll_nt
    and #3
    ora #CTRL_VAL
    sta PPUCTRL
    lda _scroll_x
    sta PPUSCROLL
    lda _scroll_y
    sta PPUSCROLL
    lda ppu_mask
    sta PPUMASK
@nodraw:
    lda #0
    sta nmi_ready
@audio:
    ; coupure : le haut de l'écran lit ses tuiles en $0000 (police comprise),
    ; le bas en $1000 (après les sprites). Le sprite 0 touche le cadre noir
    ; du gros plan (x 247-254) sur la dernière ligne du haut ; l'écriture de
    ; PPUCTRL tombe alors dans le retour horizontal (points 278 à 310)
    lda _split_y
    beq @nos
    lda ppu_mask
    beq @nos
    lda _scroll_nt
    and #3
    ora #CTRL_VAL
    sta PPUCTRL                 ; (trame en retard : retour à la table $0000)
    ora #$10
    ldx #0
    ldy #8                      ; (garde-fou, moins d'une trame : jamais de NMI imbriqué)
:   bit PPUSTATUS               ; fin du sprite 0 de la trame précédente
    bvs :-
@s0:
    bit PPUSTATUS
    bvs @hit
    dex
    bne @s0
    dey
    bne @s0
    beq @nos
@hit:
    sta PPUCTRL
@nos:
    ; manette lue ici, à chaque trame (aucun appui perdu, même si une image
    ; du récit prend plus d'une trame) : pad_new cumule les nouveaux appuis
    lda #1
    sta JOY1
    lda #0
    sta JOY1
    ldx #8
:   lda JOY1
    lsr a
    rol ntmp
    dex
    bne :-
    lda ntmp
    tax
    eor _pad
    and ntmp
    ora _pad_new
    sta _pad_new
    stx _pad
    inc _frame_cnt
    lda #6                      ; musique : page basse de la banque 28 en $8000
    sta MMC3_SEL
    lda #MUS_PAGE
    sta MMC3_DATA
    jsr _music_tick
    lda #6
    sta MMC3_SEL
    lda _sh6
    sta MMC3_DATA
    lda sel_sh
    sta MMC3_SEL
    pla
    tay
    pla
    tax
    pla
irq:
    rti

; void wait_frame(void) : attend la NMI (sprites, tampon, palette envoyés)
_wait_frame:
    lda #1
    sta nmi_ready
:   lda nmi_ready
    bne :-
    rts

; void ppu_off(void)
_ppu_off:
    lda #0
    sta ppu_mask
    lda #1
    sta nmi_ready
:   lda nmi_ready
    bne :-
    lda #0
    sta PPUMASK
    rts

; void ppu_on(void)
_ppu_on:
    lda #%00011110
    sta ppu_mask
    lda #1
    sta _pal_dirty
    sta nmi_ready
:   lda nmi_ready
    bne :-
    rts

; void __fastcall__ vram_adr(u16 a)
_vram_adr:
    bit PPUSTATUS
    stx PPUADDR
    sta PPUADDR
    rts

; void __fastcall__ vram_put(u8 v)
_vram_put:
    sta PPUDATA
    rts

; void __fastcall__ vram_fill(u8 v, u16 n) : n octets v (pile : v)
_vram_fill:
    sta ptr1
    stx ptr1+1
    ldy #0
    lda (sp),y
    tax
    inc sp
    bne :+
    inc sp+1
:   txa
    ldy ptr1
    beq @hi
@lo:
    sta PPUDATA
    dey
    bne @lo
@hi:
    ldy ptr1+1
    beq @end
    dec ptr1+1
    ldy #0
@pg:
    sta PPUDATA
    dey
    bne @pg
    jmp @hi
@end:
    rts

; void __fastcall__ vram_unrle(const u8 *p) : RLE (octet de contrôle :
; 0-127 n+1 octets littéraux ; 128-254 : octet suivant répété n-125 fois ; 255 fin)
_vram_unrle:
    sta ptr1
    stx ptr1+1
    ldy #0
@loop:
    lda (ptr1),y
    iny
    bne :+
    inc ptr1+1
:   cmp #$FF
    beq @end
    cmp #$80
    bcs @run
    tax
    inx
@lit:
    lda (ptr1),y
    sta PPUDATA
    iny
    bne :+
    inc ptr1+1
:   dex
    bne @lit
    jmp @loop
@run:
    sec
    sbc #125
    tax
    lda (ptr1),y
    iny
    bne @rl
    inc ptr1+1
@rl:
    sta PPUDATA
    dex
    bne @rl
    jmp @loop
@end:
    rts

; void __fastcall__ vram_tiles(const u8 *p) : tuiles compressées. Par tuile :
; masque de 16 bits (bit à 1 : octet répété du précédent), puis les octets
; nouveaux. En tête : nombre de tuiles (16 bits).
_vram_tiles:
    sta ptr1
    stx ptr1+1
    ldy #0
    lda (ptr1),y
    sta ptr2
    iny
    lda (ptr1),y
    sta ptr2+1
    lda #2
    jsr @adv
    lda #0
    sta tmp2                    ; dernier octet
@tile:
    lda ptr2
    ora ptr2+1
    beq @end
    ldy #0
    lda (ptr1),y
    sta tmp1                    ; masque (8 premiers octets)
    iny
    lda (ptr1),y
    pha                         ; masque (8 suivants)
    lda #2
    jsr @adv
    ldx #8
    jsr @half
    pla
    sta tmp1
    ldx #8
    jsr @half
    lda ptr2
    bne :+
    dec ptr2+1
:   dec ptr2
    jmp @tile
@end:
    rts
@half:
    asl tmp1
    bcs @rep
    ldy #0
    lda (ptr1),y
    sta tmp2
    lda #1
    jsr @adv
@rep:
    lda tmp2
    sta PPUDATA
    dex
    bne @half
    rts
@adv:
    clc
    adc ptr1
    sta ptr1
    bcc :+
    inc ptr1+1
:   rts

; u8 rand8(void)
_rand8:
    lda seed
    asl a
    rol seed+1
    bcc :+
    eor #$2D
:   sta seed
    eor seed+1
    ldx #0
    rts


