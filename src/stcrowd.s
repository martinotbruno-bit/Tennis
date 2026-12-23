; Royal Martinot — (3.77) stade en perspective : le public des tribunes,
; décalé rangée par rangée avec la rambarde (banque 27, far_call depuis
; extras.c, banque 3).
;
; Les tuiles du public ne sont pas rangées dans la ROM : un seul dessin par
; taille et par pose (st_bas : regard vers le bas, vers le haut, bras levés),
; où chaque ligne de chaque plan est un mot de 16 bits (bit d : pixel à la
; distance d de la rambarde). Une tuile = chaque mot tourné du décalage du
; groupe, octet bas ou haut (paire de tuiles), retourné pour la tribune de
; droite. Un groupe (taille, décalage) a 1 à 4 tuiles (st_grp : nombre de
; groupes, puis pour chacun : taille, décalage, 4 places, 0 : aucune).
;
; Les dessins de base des tailles 0 à 3 (motif de 4 ou 8 px) n'ont qu'un
; octet par ligne (mot = octet répété), 16 octets par pose ; la taille 4
; (paire de tuiles) des mots, 32 octets par pose, après eux.
;
; u16 __fastcall__ st_load_f(u16)  rendu coupé : toutes les tuiles, regard
;                                  vers le bas (groupes et rangées déjà
;                                  copiés en st_map par extras.c)
; u16 __fastcall__ st_tick_f(u16 v) une trame (v : 0 balle cachée, 1 regard
;                                  vers le bas, 2 vers le haut) : jusqu'à 2
;                                  tuiles du premier groupe dont la pose
;                                  voulue (bras levés si une de ses rangées
;                                  est debout, sinon le regard) diffère
; u16 __fastcall__ st_row_f(u16 a) rangée a & 255 (0 à 25) debout si a > 255
;
; État dans st_map (extras.c, WRAM) : voir ST_* ci-dessous (les mêmes
; décalages dans extras.c).

.export _st_load_f, _st_tick_f, _st_row_f
.import _st_map, _st_bas, _vram_buf
.importzp _vram_len, ptr1, ptr2, tmp1, tmp2, tmp3, tmp4

VBUF_MAX = 96

ST_TMP   = _st_map            ; tuile fabriquée (chargement)
ST_ROW   = _st_map + 16       ; groupes de chaque rangée 4 à 29 (gauche, droite)
ST_CUR   = _st_map + 68       ; pose affichée de chaque groupe
ST_UPC   = _st_map + 94       ; rangées debout de chaque groupe (ola)
ST_UP    = _st_map + 120      ; rangées debout (bits)
ST_LOOK  = _st_map + 124      ; regard voulu (0 bas, 1 haut)
ST_DIRTY = _st_map + 125      ; une pose a peut-être changé
ST_PG    = _st_map + 126      ; groupe en cours ($FF : aucun)
ST_PR    = _st_map + 127      ; sa prochaine tuile
ST_PV    = _st_map + 128      ; sa pose
S_G      = _st_map + 129
S_R      = _st_map + 130
S_V      = _st_map + 131
S_SLOT   = _st_map + 132
S_PAR    = _st_map + 133
S_NOW    = _st_map + 134
S_CNT    = _st_map + 135
S_ONE    = _st_map + 136
_st_grp  = _st_map + 140      ; groupes (copiés par extras.c, 157 octets)

.segment "BANK27"

; tuile S_R du groupe S_G dans la pose S_V ; S_NOW : tout de suite au PPU
; (rendu coupé), sinon dans le tampon de la trame. A = 0 : tampon plein.
tile:
        lda S_G
        asl a
        adc S_G
        asl a                   ; g * 6
        tay
        clc
        adc S_R
        tax
        lda _st_grp+3,x         ; place
        bne @go
        lda #1
        rts
@go:    sta S_SLOT
        lda S_R
        asl a
        asl a
        asl a                   ; bit 3 : octet haut ; bit 4 : miroir
        ora _st_grp+2,y         ; décalage
        sta S_PAR
        lda _st_grp+1,y         ; taille
        cmp #4
        bcc @small
        lda S_V                 ; taille 4 : 192 + pose * 32 (mots)
        asl a
        asl a
        asl a
        asl a
        asl a
        adc #192
        sta tmp1
        lda #0
        adc #0
        sta tmp2
        lda #0
        beq @src
@small: sta tmp1                ; (taille * 3 + pose) * 16 (octets)
        asl a
        adc tmp1
        adc S_V
        asl a
        asl a
        asl a
        asl a
        sta tmp1
        lda #0
        sta tmp2
        lda #1
@src:   sta S_ONE
        lda tmp1
        clc
        adc #<_st_bas
        sta ptr1
        lda tmp2
        adc #>_st_bas
        sta ptr1+1
        lda S_NOW
        beq @buf
        lda #<ST_TMP
        sta ptr2
        lda #>ST_TMP
        sta ptr2+1
        jsr gen
        lda S_SLOT
        lsr a
        lsr a
        lsr a
        lsr a
        sta $2006
        lda S_SLOT
        asl a
        asl a
        asl a
        asl a
        sta $2006
        ldy #0
@w:     lda ST_TMP,y
        sta $2007
        iny
        cpy #16
        bne @w
        lda #1
        rts
@buf:   lda _vram_len
        clc
        adc #20
        cmp #VBUF_MAX + 1
        bcc @room
        lda #0
        rts
@room:  ldx _vram_len
        lda S_SLOT
        lsr a
        lsr a
        lsr a
        lsr a
        sta _vram_buf,x
        lda S_SLOT
        asl a
        asl a
        asl a
        asl a
        sta _vram_buf+1,x
        lda #16
        sta _vram_buf+2,x
        txa
        clc
        adc #<(_vram_buf + 3)
        sta ptr2
        lda #>(_vram_buf + 3)
        adc #0
        sta ptr2+1
        jsr gen
        lda _vram_len
        clc
        adc #19
        sta _vram_len
        tax
        lda #$FF
        sta _vram_buf,x
        lda #1
        rts

; 16 octets en (ptr2) depuis les 16 mots en (ptr1), selon S_PAR
gen:    ldy #0
        sty tmp4
@loop:  lda (ptr1),y
        sta tmp1
        ldx S_ONE
        bne @one
        iny
        lda (ptr1),y
@one:   sta tmp2
        iny
        sty tmp3
        lda S_PAR
        and #7
        beq @norot
        tax
@rot:   lsr tmp2
        ror tmp1
        bcc @nc
        lda tmp2
        ora #$80
        sta tmp2
@nc:    dex
        bne @rot
@norot: lda S_PAR
        and #8
        beq @lo
        lda tmp2
        jmp @got
@lo:    lda tmp1
@got:   tax
        lda S_PAR
        and #$10
        beq @put
        stx tmp1
        ldx #8
@rev:   lsr tmp1
        rol a
        dex
        bne @rev
        tax
@put:   txa
        ldy tmp4
        sta (ptr2),y
        inc tmp4
        ldy tmp3
        lda tmp4
        cmp #16
        bne @loop
        rts

_st_load_f:
        lda #0
        ldx #57                 ; ST_CUR à ST_DIRTY
@z:     sta ST_CUR,x
        dex
        bpl @z
        lda #$FF
        sta ST_PG
        lda #1
        sta S_NOW
        lda #0
        sta S_V
        sta S_G
@g:     lda S_G
        cmp _st_grp
        bcs @end
        lda #0
        sta S_R
@t:     jsr tile
        inc S_R
        lda S_R
        cmp #4
        bne @t
        inc S_G
        bne @g
@end:   lda #0
        sta S_NOW
        tax
        rts

_st_tick_f:
        tax
        beq @hid
        dex
        cpx ST_LOOK
        beq @hid
        stx ST_LOOK
        lda #1
        sta ST_DIRTY
@hid:   lda #2
        sta S_CNT               ; tuiles restantes cette trame
@k:     lda ST_PG
        cmp #$FF
        bne @cont
        lda ST_DIRTY
        beq @out
        ldx #0
@s:     cpx _st_grp
        bcs @clean
        lda ST_UPC,x
        beq @look
        lda #2
        bne @w
@look:  lda ST_LOOK
@w:     cmp ST_CUR,x
        bne @found
        inx
        bne @s
@clean: lda #0
        sta ST_DIRTY
        beq @out
@found: sta ST_PV
        stx ST_PG
        lda #0
        sta ST_PR
@cont:  lda ST_PG
        sta S_G
        lda ST_PR
        sta S_R
        lda ST_PV
        sta S_V
        jsr tile
        cmp #0
        beq @out
        inc ST_PR
        lda ST_PR
        cmp #4
        bne @next
        ldx ST_PG
        lda ST_PV
        sta ST_CUR,x
        lda #$FF
        sta ST_PG
@next:  dec S_CNT
        bne @k
@out:   lda #0
        tax
        rts

_st_row_f:
        stx tmp2                ; debout ?
        tay
        and #7
        tax
        lda #0
        sec
@b:     rol a
        dex
        bpl @b
        sta tmp1                ; bit de la rangée
        tya
        lsr a
        lsr a
        lsr a
        tax
        lda ST_UP,x
        and tmp1
        beq @was0
        lda tmp2                ; était debout
        bne @same
        lda ST_UP,x
        eor tmp1
        sta ST_UP,x
        lda #$FF                ; -1
        bne @add
@was0:  lda tmp2
        beq @same
        lda ST_UP,x
        ora tmp1
        sta ST_UP,x
        lda #1
@add:   sta tmp1
        tya
        asl a
        tay
        ldx ST_ROW,y
        lda ST_UPC,x
        clc
        adc tmp1
        sta ST_UPC,x
        ldx ST_ROW+1,y
        lda ST_UPC,x
        clc
        adc tmp1
        sta ST_UPC,x
        lda #1
        sta ST_DIRTY
@same:  lda #1
        ldx #0
        rts
