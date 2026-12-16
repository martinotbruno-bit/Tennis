; =========================================================================
; Londres 1903 (séquence d'ouverture de Royal Martinot, ROM autonome) :
; démarrage, NMI et primitives matérielles. UxROM (mapper 2), CHR-RAM.
; Fonctions « _nom » appelables en C (fastcall cc65 : dernier argument A/X).
; =========================================================================

.export __STARTUP__ : absolute = 1
.export _frame_cnt, _pal_buf, _pal_dirty, _fade, _scroll_x, _scroll_y, _scroll_nt
.export _vbuf, _vbuf_n, _oam, _pad, _pad_new
.export _wait_frame, _ppu_off, _ppu_on, _vram_adr, _vram_put, _vram_fill
.export _set_bank, _vram_unrle, _vram_tiles, _rand8, _pad_read, _split_y
.import _main, zerobss, copydata, _music_tick
.import __CSTACK_START__, __CSTACK_SIZE__
.importzp sp, ptr1, ptr2, tmp1, tmp2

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

.segment "HEADER"
    .byte "NES", $1A
    .byte 4                     ; 4 x 16 Ko PRG
    .byte 0                     ; CHR-RAM
    .byte $21                   ; mapper 2 (UxROM), miroir vertical (défilement horizontal)
    .byte $00
    .res 8, 0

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

.segment "BSS"
_pal_buf:   .res 32

.segment "BANKTAB"
banktab:    .byte 0, 1, 2, 3   ; (UxROM : conflit de bus, on écrit une valeur identique)

.segment "STARTUP"
reset:
    sei
    cld
    ldx #$40
    stx $4017
    ldx #$FF
    txs
    inx
    stx PPUCTRL
    stx PPUMASK
    stx $4010
:   bit PPUSTATUS
    bpl :-
    txa
@clr:
    sta $00,x
    sta $0100,x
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
    lda #$FF
    sta _vbuf
    lda #$5A
    sta seed
    lda #4
    sta _fade
    lda #CTRL_VAL
    sta PPUCTRL
    jmp _main

; -------------------------------------------------------------------------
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
    inc _frame_cnt
    jsr _music_tick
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

; void __fastcall__ set_bank(u8 b)
_set_bank:
    tax
    sta banktab,x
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

; void pad_read(void) : pad et pad_new (nouveaux appuis)
_pad_read:
    lda #1
    sta JOY1
    lda #0
    sta JOY1
    ldx #8
:   lda JOY1
    lsr a
    rol tmp1
    dex
    bne :-
    lda tmp1
    tax
    eor _pad
    and tmp1
    sta _pad_new
    stx _pad
    rts

.segment "VECTORS"
    .word nmi, reset, irq
