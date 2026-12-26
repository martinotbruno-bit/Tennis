; Royal Martinot — affichage (3.44 : fonctions de gfx.c réécrites en
; assembleur, banque fixe ; même logique). Les tables et les variables
; restent dans gfx.c.
;
; Conventions cc65 (fastcall) : dernier paramètre dans A/X, les autres sur la
; pile du C, le premier le plus profond ; la fonction appelée les retire.

.export cu_find_c, _cu_find = cu_find_c, _cu_slot, _chr_nm, _pal_set_court, _pal_set_menu, _pal_set_player
.export _pal_players_match, _spr_begin, _txt_at, _vbuf_reset, _vbuf_text
.export _num2, _clear_screen, _chr_copy, _bank_unrle, _bank_unlz, _bank_read
.export _chr_borrow_restore, _chr_reload, _people_dirty, _people_tiles, _team_label
.import _cu_sav, _cu_x, _char_name, _char_pal_rom, _pal_buf, _vram_buf, _txt_off
.import _pc_env, _tl_out, _chr_nude, _chr_data
.import _pal_court_f, _pal_menu_f, _chr_borrow_f, _people_tiles_f, _team_label_f
.import _far_call1, _bank_call1, _tz_copy, _set_bank, _vram_unlz, _rle_far
.importzp _cu_map, _oam_i, _spr_rot, _pal_dirty, _vram_len, _tz_bank, _tz_n, _cur_bank
.importzp _fc_bank, _fc_fn, _bc_bank, sp, tmp1, tmp2, tmp3, tmp4, ptr1, ptr2, ptr3

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007
BANK_PICK = 29
BANK_CHR  = 2
VBUF_MAX  = 96

.segment "CODE"

; retire n octets de la pile du C
popn:
    clc
    adc sp
    sta sp
    bcc :+
    inc sp+1
:   rts

; u8 * __fastcall__ cu_slot(u8 k) : profil de travail du joueur humain k
; (0, 1 : cu_sav + 1 + 12 k ; 2, 3 : cu_x + 12 (k - 2))
_cu_slot:
    cmp #2
    bcs @x
    tay
    lda #<(_cu_sav + 1)
    ldx #>(_cu_sav + 1)
    bne @add                ; (toujours)
@x: sbc #2                  ; (C = 1)
    tay
    lda #<_cu_x
    ldx #>_cu_x
@add:
    dey
    bmi @rt
    clc
    adc #12
    bcc @add
    inx
    bcs @add                ; (toujours)
@rt:
    rts

; profil du personnage c s'il est habillé (cu_map[k] = c + 1) : A/X, ou 0
; (A = c ; Y détruit)
cu_find_c:
    clc
    adc #1
    ldy #0
:   cmp _cu_map,y
    beq @hit
    iny
    cpy #4
    bne :-
    lda #0
    tax
    rts
@hit:
    tya
    jmp _cu_slot

; const char * __fastcall__ chr_nm(u8 c) : nom du personnage (personnalisé
; le cas échéant)
_chr_nm:
    sta tmp4
    jsr cu_find_c
    cpx #0
    bne @rt
    cmp #0
    bne @rt
    lda tmp4
    asl a
    tay
    lda _char_name,y
    ldx _char_name+1,y
@rt:
    rts

; void pal_set_court(u8 s, u8 cond, u8 env) : corps en banque 29
; (palbank.c, pal_court_f(s | cond << 8))
_pal_set_court:
    sta _pc_env
    ldy #BANK_PICK
    sty _fc_bank
    ldy #<_pal_court_f
    sty _fc_fn
    ldy #>_pal_court_f
    sty _fc_fn+1
    ldy #0
    lda (sp),y              ; cond
    tax
    iny
    lda (sp),y              ; s
    pha
    lda #2
    jsr popn
    pla
    jmp _far_call1

; void pal_set_menu(void) : corps en banque 29 (palbank.c)
_pal_set_menu:
    lda #BANK_PICK
    sta _bc_bank
    lda #<_pal_menu_f
    ldx #>_pal_menu_f
    jmp _bank_call1

; void pal_set_player(u8 slot, u8 c) : palette de sprite 4 + slot (peau,
; tenue, sombre), du profil personnalisé le cas échéant
_pal_set_player:
    sta tmp3                ; c
    ldy #0
    lda (sp),y              ; slot
    asl a
    asl a
    adc #16                 ; (C = 0)
    pha
    lda #1
    jsr popn
    lda tmp3
    asl a                   ; char_pal_rom + 3 c
    adc tmp3
    adc #<_char_pal_rom
    sta ptr3
    lda #>_char_pal_rom
    adc #0
    sta ptr3+1
    lda tmp3
    jsr cu_find_c
    cpx #0
    bne :+
    cmp #0
    beq @copy
:   clc                     ; profil personnalisé : couleurs à + 9
    adc #9
    sta ptr3
    txa
    adc #0
    sta ptr3+1
@copy:
    pla
    tax
    ldy #0
    lda (ptr3),y
    sta _pal_buf+1,x
    iny
    lda (ptr3),y
    sta _pal_buf+2,x
    iny
    lda (ptr3),y
    sta _pal_buf+3,x
    lda #1
    sta _pal_dirty
    rts

; void pal_players_match(u8 c0, u8 c1) : palettes des joueurs en match,
; sombre en noir (sauf Margaux, 16 : cheveux blonds)
_pal_players_match:
    pha                     ; c1
    ldy #0
    lda (sp),y              ; c0 (reste sur la pile du C)
    pha
    jsr pusha_y0            ; pal_set_player(0, c0)
    pla
    pha
    jsr _pal_set_player
    lda #1                  ; pal_set_player(1, c1)
    jsr pusha_a
    tsx
    lda $0102,x
    jsr _pal_set_player
    pla                     ; c0
    cmp #16
    beq :+
    lda #$0F
    sta _pal_buf+16+3
:   pla                     ; c1
    cmp #16
    beq :+
    lda #$0F
    sta _pal_buf+20+3
:   lda #1
    jmp popn

; empile A (ou 0) sur la pile du C
pusha_y0:
    lda #0
pusha_a:
    ldy sp
    bne :+
    dec sp+1
:   dec sp
    ldy #0
    sta (sp),y
    rts

; void spr_begin(void)
_spr_begin:
    lda _spr_rot
    sta _oam_i
    rts

; adresse de nametable NTADR(x, y) = $2000 + 32 y + x -> PPUADDR
; (A = y, Y = x)
ppu_xy:
    sty tmp1
    ldx #0
    stx tmp2
    asl a                   ; 32 y
    rol tmp2
    asl a
    rol tmp2
    asl a
    rol tmp2
    asl a
    rol tmp2
    asl a
    rol tmp2
    clc
    adc tmp1
    tay
    lda tmp2
    adc #$20
    rts                     ; A = haut, Y = bas

; void txt_at(u8 x, u8 y, const char *s) : texte (rendu coupé)
_txt_at:
    sta ptr1
    stx ptr1+1
    ldy #1
    lda (sp),y              ; x
    tax
    dey
    lda (sp),y              ; y
    pha
    lda #2
    jsr popn
    txa
    tay
    pla
    jsr ppu_xy
    bit PPUSTATUS
    sta PPUADDR
    sty PPUADDR
    ldy #0
@l: lda (ptr1),y
    beq @rt
    jsr font_off
    sta PPUDATA
    iny
    bne @l
    inc ptr1+1
    bne @l
@rt:
    rts

; void tip_show(u8 code, const char *s) : (3.94e) astuce de l'écran de
; présentation (screens.c), rangées 26 et 27, chaque ligne centrée ; s : les
; lignes à la suite (« ligne\0ligne\0... », 2 par astuce), rangées dans une
; banque (tipsa.c, tipsb.c, tipsc.c) ; code : banque (bits 0-4) et numéro de
; l'astuce (bits 5-7). Banque commutée le temps de l'écriture (rendu coupé)
.export _tip_show
.import popa
_tip_show:
    sta ptr1
    stx ptr1+1
    jsr popa
    pha
    and #$1F
    tay
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a                   ; 2 lignes par astuce
    sta tmp3
    lda _cur_bank
    pha
    tya
    jsr _set_bank
@sk:lda tmp3                ; lignes des astuces précédentes
    beq @go
    jsr @len
    jsr @adv
    dec tmp3
    bne @sk
@go:lda #$20                ; $2320 : rangée 25 (3.95 : une rangée plus haut)
    jsr @line
    lda #$40                ; $2340 : rangée 26
    jsr @line
    pla
    jmp _set_bank
@len:
    ldy #0
:   lda (ptr1),y
    beq :+
    iny
    bne :-
:   rts
@adv:                       ; ptr1 += Y + 1 (après le zéro)
    iny
    tya
    clc
    adc ptr1
    sta ptr1
    bcc :+
    inc ptr1+1
:   rts
@line:
    sta tmp1
    jsr @len
    sty tmp2
    lda #32                 ; colonne (32 - longueur) / 2
    sec
    sbc tmp2
    lsr a
    clc
    adc tmp1
    tax
    bit PPUSTATUS
    lda #$23
    sta PPUADDR
    stx PPUADDR
    ldy #0
@c: lda (ptr1),y
    beq @adv
    jsr font_off
    sta PPUDATA
    iny
    bne @c

; caractère -> tuile : + txt_off entre ' ' (exclu) et $60 (exclu)
font_off:
    cmp #' ' + 1
    bcc :+
    cmp #$60
    bcs :+
    adc _txt_off            ; (C = 0)
:   rts

; void vbuf_reset(void)
.segment "BOOT"   ; (3.86) après les échantillons : les échantillons commencent 64 octets plus tôt
_vbuf_reset:
    lda #0
    sta _vram_len
    lda #$FF
    sta _vram_buf
    rts
.segment "CODE"

; void vbuf_text(u8 x, u8 y, const char *s, u8 len) : texte envoyé au PPU à
; la prochaine VBlank (ignoré au-delà du budget de VBlank)
_vbuf_text:
    sta tmp3                ; len
    ldy #0
    lda (sp),y
    sta ptr1                ; s
    iny
    lda (sp),y
    sta ptr1+1
    iny
    lda (sp),y              ; y
    pha
    iny
    lda (sp),y              ; x
    tay
    lda #4
    jsr popn
    pla
    jsr ppu_xy
    sta tmp4                ; adresse haute (Y : basse)
    lda _vram_len           ; i + len + 4 > VBUF_MAX : ignoré
    clc
    adc tmp3
    bcs @rt
    adc #4
    bcs @rt
    cmp #VBUF_MAX + 1
    bcs @rt
    ldx _vram_len
    lda tmp4
    sta _vram_buf,x
    tya
    sta _vram_buf+1,x
    lda tmp3
    sta _vram_buf+2,x
    inx
    inx
    inx
    ldy #0
@l: lda tmp3
    beq @end
    dec tmp3
    lda (ptr1),y
    beq @sp                 ; fin du texte : espaces (s n'avance plus)
    iny
    jsr font_off
    bcc @put                ; (font_off : jamais de retenue pour A < $60)
    bcs @put
@sp:
    lda #' '
@put:
    sta _vram_buf,x
    inx
    bne @l                  ; (toujours)
@end:
    lda #$FF
    sta _vram_buf,x
    stx _vram_len
@rt:
    rts

; void num2(char *out, u8 v) : 2 chiffres, dizaine en espace sous 10
_num2:
    ldx #0                  ; dizaines
:   cmp #10
    bcc :+
    sbc #10
    inx
    bne :-
:   ora #'0'
    pha
    txa
    beq @sp
:   cmp #10                 ; (v / 10) % 10
    bcc :+
    sbc #10
    bcs :-
:   ora #'0'
    bne @put
@sp:
    lda #' '
@put:
    pha
    ldy #0
    lda (sp),y
    sta ptr1
    iny
    lda (sp),y
    sta ptr1+1
    lda #2
    jsr popn
    ldy #0
    pla
    sta (ptr1),y
    iny
    pla
    sta (ptr1),y
    rts

; void clear_screen(void) : nametable 0 à zéro (rendu coupé)
_clear_screen:
    bit PPUSTATUS
    lda #$20
    sta PPUADDR
    lda #0
    sta PPUADDR
    ldx #4
    tay
:   sta PPUDATA
    iny
    bne :-
    dex
    bne :-
    rts

; void chr_copy(u8 bank, const u8 *src, u16 dst, u16 len) : copie rapide
; vers la CHR-RAM (tz_copy, crt0.s) par blocs de 256 octets (rendu coupé)
_chr_copy:
    sta tmp1                ; len
    stx tmp2
    ldy #0
    lda (sp),y              ; dst
    sta ptr2
    iny
    lda (sp),y
    bit PPUSTATUS
    sta PPUADDR
    lda ptr2
    sta PPUADDR
    iny
    lda (sp),y              ; src
    sta ptr2
    iny
    lda (sp),y
    sta ptr2+1
    iny
    lda (sp),y              ; banque
    sta _tz_bank
    lda #5
    jsr popn
@l: lda tmp2
    beq @tail
    lda #0
    sta _tz_n
    lda ptr2
    ldx ptr2+1
    jsr _tz_copy
    inc ptr2+1
    dec tmp2
    bne @l
@tail:
    lda tmp1
    beq @rt
    sta _tz_n
    lda ptr2
    ldx ptr2+1
    jmp _tz_copy
@rt:
    rts

; void bank_unrle(u8 bank, const u8 *rle) : décompression RLE vers le PPU
; depuis une banque (rendu coupé, adresse VRAM déjà fixée) ; (3.86) seuls
; les courts sont encore en RLE (relus par la pluie) : décodeur rle_far en
; banque 25, lecture par blocs de 64 octets (bank_read)
_bank_unrle:
    ldy #25
    sty _fc_bank
    ldy #<_rle_far
    sty _fc_fn
    ldy #>_rle_far
    sty _fc_fn+1
    pha
    ldy #0
    lda (sp),y              ; banque des données
    sta _tz_bank
    lda #1
    jsr popn
    pla
    jmp _far_call1

; void bank_unlz(u8 bank, const u8 *lz) : (3.86) décompression LZ (vram_unlz)
_bank_unlz:
    sta ptr2
    stx ptr2+1
    lda _cur_bank
    pha
    ldy #0
    lda (sp),y
    pha
    lda #1
    jsr popn
    pla
    jsr _set_bank
    lda ptr2
    ldx ptr2+1
    jsr _vram_unlz
    pla
    jmp _set_bank

; void bank_read(u8 bank, void *dst, const void *src, u16 n) : copie depuis
; une banque vers la RAM
_bank_read:
    sta tmp1                ; n
    stx tmp2
    ldy #0
    lda (sp),y              ; src
    sta ptr1
    iny
    lda (sp),y
    sta ptr1+1
    iny
    lda (sp),y              ; dst
    sta ptr2
    iny
    lda (sp),y
    sta ptr2+1
    iny
    lda (sp),y              ; banque
    tax
    lda _cur_bank
    pha
    txa
    jsr _set_bank
    lda #5
    jsr popn
    ldy #0
    ldx tmp2
    beq @tail
@pg:lda (ptr1),y            ; pages entières
    sta (ptr2),y
    iny
    bne @pg
    inc ptr1+1
    inc ptr2+1
    dex
    bne @pg
@tail:
    ldx tmp1
    beq @end
@b: lda (ptr1),y
    sta (ptr2),y
    iny
    dex
    bne @b
@end:
    pla
    jmp _set_bank

; void chr_borrow_restore(void) : tuiles prêtées au match (corps en banque
; 29, palbank.c)
_chr_borrow_restore:
    lda #BANK_PICK
    sta _bc_bank
    lda #<_chr_borrow_f
    ldx #>_chr_borrow_f
    jmp _bank_call1

; void chr_reload(void) : motifs d'origine (banque 2) dans toute la CHR-RAM
_chr_reload:
    lda #BANK_CHR
    jsr pusha_a
    lda #>_chr_data         ; src (octet haut empilé d'abord : il est au-dessus)
    jsr pusha_a
    lda #<_chr_data
    jsr pusha_a
    jsr pusha_y0            ; dst = 0
    jsr pusha_y0
    lda #<8192
    ldx #>8192
    jsr _chr_copy
    lda #0
    sta _chr_nude
    rts

; void people_dirty(void) : tuiles des personnages à recharger
_people_dirty:
    lda #$FE
    sta _chr_nude
    rts

; void people_tiles(u8 nude) : corps en banque 29 (palbank.c)
_people_tiles:
    ldx #BANK_PICK
    stx _fc_bank
    ldx #<_people_tiles_f
    stx _fc_fn
    ldx #>_people_tiles_f
    stx _fc_fn+1
    ldx #0
    jmp _far_call1

; void team_label(u8 a, u8 b, char *out) : « ALEX » ou « AL/MA » (corps en
; banque 29, palbank.c : team_label_f(a | b << 8), out par tl_out)
_team_label:
    sta _tl_out
    stx _tl_out+1
    lda #BANK_PICK
    sta _fc_bank
    lda #<_team_label_f
    sta _fc_fn
    lda #>_team_label_f
    sta _fc_fn+1
    ldy #0
    lda (sp),y              ; b
    tax
    iny
    lda (sp),y              ; a
    pha
    lda #2
    jsr popn
    pla
    jmp _far_call1
