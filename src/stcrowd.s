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
; u16 __fastcall__ st_tick_f(u16 v) une trame (v & 3 : 0 balle cachée, 1 regard
;                                  vers le bas, 2 vers le haut ; v & 4 : ola) : 1 ou 3
;                                  tuiles du premier groupe dont la pose
;                                  voulue (bras levés si une de ses rangées
;                                  est debout, sinon le regard) diffère
; (st_row_f : strow.s, banque 21)
;
; État dans st_map (extras.c, WRAM) : voir ST_* ci-dessous (les mêmes
; décalages dans extras.c).

.export _st_load_f, _st_tick_f
.import _st_map, _st_bas, _vram_buf
.importzp _vram_len, ptr1, ptr2, tmp1, tmp2, tmp3, tmp4

VBUF_MAX = 96

ST_TMP   = _st_map            ; tuile fabriquée (chargement)
ST_ROW   = _st_map + 26       ; groupes de chaque rangée 4 à 29 (gauche, droite)
ST_CUR   = _st_map + 78       ; pose affichée de chaque groupe
ST_UPC   = _st_map + 104       ; rangées debout de chaque groupe (ola)
ST_LOOK  = _st_map + 130      ; regard voulu (0 bas, 1 haut)
ST_DIRTY = _st_map + 131      ; une pose a peut-être changé
ST_PG    = _st_map + 132      ; groupe en cours ($FF : aucun)
ST_PR    = _st_map + 133      ; sa prochaine tuile
ST_PV    = _st_map + 134      ; sa pose
S_G      = _st_map + 135
S_R      = _st_map + 136
S_V      = _st_map + 137
S_SLOT   = _st_map + 138
S_PAR    = _st_map + 139
S_NOW    = _st_map + 297
S_CNT    = _st_map + 298
S_ONE    = _st_map + 299
S_ROWP   = _st_map + 300      ; regard seul : lignes des yeux 1 et 2 (0 : tuile entière)
S_HI     = _st_map + 301      ; adresse de la tuile au PPU
S_LO     = _st_map + 302
ST_UPR   = _st_map      ; rangées debout (une par octet ; à la place de ST_TMP après le chargement)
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
        lsr a
        lsr a
        lsr a
        lsr a
        sta S_HI
        lda S_SLOT
        asl a
        asl a
        asl a
        asl a
        sta S_LO
        lda S_R
        asl a
        asl a
        asl a                   ; bit 3 : octet haut ; bit 4 : miroir
        ora _st_grp+2,y         ; décalage
        sta S_PAR
        ldx #0                  ; (X : S_ONE ; tmp2 : retenue de l'adresse)
        stx tmp2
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
        bcc @src
        inc tmp2
        bcs @src
@small: inx                     ; (taille * 3 + pose) * 16 (octets)
        sta tmp1
        asl a
        adc tmp1
        adc S_V
        asl a
        asl a
        asl a
        asl a
@src:   stx S_ONE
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
        lda S_HI
        sta $2006
        lda S_LO
        sta $2006
        ldy #0
@w:     lda ST_TMP,y
        sta $2007
        iny
        cpy #16
        bne @w
        lda #1
        rts
@buf:   lda S_ROWP
        bne @part
        lda _vram_len
        clc
        adc #20
        cmp #VBUF_MAX + 1
        bcc @room
@full:  lda #0
        rts
@part:  lda _vram_len           ; regard seul : lignes 1 et 2, plans 0 et 1
        clc
        adc #11
        cmp #VBUF_MAX + 1
        bcs @full
        lda S_ROWP
        sta tmp3
@pl:    ldx _vram_len
        lda S_HI
        sta _vram_buf,x
        lda S_LO
        ora tmp3
        sta _vram_buf+1,x
        lda #2
        sta _vram_buf+2,x
        lda tmp3
        jsr srcy
        jsr gen1
        ldx _vram_len
        sta _vram_buf+3,x
        ldy tmp3
        iny
        tya
        jsr srcy
        jsr gen1
        ldx _vram_len
        sta _vram_buf+4,x
        txa
        clc
        adc #5
        sta _vram_len
        lda tmp3
        clc
        adc #8
        sta tmp3
        cmp #16
        bcc @pl
        ldx _vram_len
        lda #$FF
        sta _vram_buf,x
        lda #1
        rts
@room:  ldx _vram_len
        lda S_HI
        sta _vram_buf,x
        lda S_LO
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

; un octet de la tuile : Y = place du mot (ou de l'octet si S_ONE) en (ptr1)
gen1:   lda (ptr1),y
        sta tmp1
        ldx S_ONE
        bne @one
        iny
        lda (ptr1),y
@one:   sta tmp2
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
@norot: ldx tmp1                ; octet bas, ou haut si S_PAR & 8
        lda S_PAR
        and #8
        beq @got
        ldx tmp2
@got:
        lda S_PAR
        and #$10
        beq @put
        stx tmp1                ; miroir
        ldx #8
@rev:   lsr tmp1
        rol a
        dex
        bne @rev
        tax
@put:   txa
        rts

; place du mot A (0-15) dans le dessin de base -> Y
srcy:   ldx S_ONE
        bne @o
        asl a
@o:     tay
        rts

; 16 octets en (ptr2)
gen:    lda #0
        sta tmp4
@l:     lda tmp4
        jsr srcy
        jsr gen1
        ldy tmp4
        sta (ptr2),y
        inc tmp4
        lda tmp4
        cmp #16
        bne @l
        rts

_st_load_f:
        lda #0
        ldx #53                 ; ST_CUR à ST_DIRTY
@z:     sta ST_CUR,x
        dex
        bpl @z
        lda #$FF
        sta ST_PG
        lda #1
        sta S_NOW
        lda #0
        sta S_ROWP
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
        ldx #25
@u:     sta ST_UPR,x
        dex
        bpl @u
        tax
        rts

_st_tick_f:
        ldx #1                  ; tuiles cette trame : une pendant l'échange (temps de calcul),
        cmp #4                  ; trois pendant l'ola (v + 4 : entre les points)
        bcc @n1
        ldx #3
@n1:    stx S_CNT
        and #3
        tax
        beq @hid
        dex
        cpx ST_LOOK
        beq @hid
        stx ST_LOOK
        lda #1
        sta ST_DIRTY
@hid:
@k:     lda ST_PG
        cmp #$FF
        bne @cont
        lda ST_DIRTY
        bne @scan
        jmp @out
@scan:  ldx #0
        ldy #0                  ; (g * 6)
@s:     cpx _st_grp
        bcs @clean
        lda ST_UPC,x
        beq @look
        lda #2
        bne @w
@look:  lda _st_grp+1,y         ; tailles 0 à 2 : regard toujours vers le bas (trop petits pour le voir ; temps de calcul)
        cmp #3
        lda #0
        bcc @w
        lda ST_LOOK
@w:     cmp ST_CUR,x
        bne @found
        tya
        clc
        adc #6
        tay
        inx
        bne @s
@clean: lda #0
        sta ST_DIRTY
        beq @out
@found: sta ST_PV
        stx ST_PG
        ora ST_CUR,x            ; regard seul (poses 0 et 1) : lignes des yeux 1 et 2
        and #2                  ; (1 : lignes 1 et 2 ; 0 : tuile entière)
        lsr a
        eor #1
        sta S_ROWP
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
        beq @out
        jmp @k
@out:   lda #0
        tax
        rts

