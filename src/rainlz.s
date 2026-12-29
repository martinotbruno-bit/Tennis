; Royal Martinot — (4.01) la pluie relit le court vu de dessus, en LZB
; (tools/lzv.py, comme vram_unlz) : décompression vers la RAM, rangées 6 à 28
; dans rd_nt, attributs dans rd_at. Rangées 0 à 5 provisoirement à la fin de
; rd_nt (écrasées bien après la fenêtre de 128 octets), rangée 29 dans
; rd_buf + 32. Banque 12, celle des données : lues directement (rapide : la
; pluie démarre en match, image allumée).
; u16 __fastcall__ rd_unlz(const u8 *src)
.export _rd_unlz
.import _rd_nt, _rd_buf, _rd_at
.importzp ptr1, ptr3, tmp1, tmp2, tmp3, tmp4, sreg, regsave

src  = ptr1
bits = tmp1
nb   = tmp2
len  = tmp3             ; (et tmp4)
pos  = sreg             ; (2 octets)
off  = regsave
pl   = regsave+2        ; (2 octets)

.segment "BANK12"
_rd_unlz:
        sta src
        stx src+1
        lda #0
        sta nb
        sta pos
        sta pos+1
        jsr getbit
        bcc @lit
@newoff:
        jsr getbyte
        cmp #$80
        bcs @done
        adc #1                          ; (C = 0)
        sta off
        jsr gamma
        inc len
        bne @copy
        inc len+1
@copy:
        lda len
        ora len+1
        beq @acopy
        lda pos
        sec
        sbc off
        pha
        lda pos+1
        sbc #0
        tax
        pla
        jsr map
        lda (ptr3),y
        pha
        jsr mappos
        pla
        sta (ptr3),y
        jsr next
        jmp @copy
@acopy:
        jsr getbit
        bcs @newoff
@lit:
        jsr gamma
@l1:    lda len
        ora len+1
        beq @alit
        jsr getbyte
        pha
        jsr mappos
        pla
        sta (ptr3),y
        jsr next
        jmp @l1
@alit:
        jsr getbit
        bcs @newoff
        jsr gamma
        jmp @copy
@done:
        lda #0
        tax
        rts

; position suivante, longueur - 1
next:
        inc pos
        bne :+
        inc pos+1
:       lda len
        bne :+
        dec len+1
:       dec len
        rts

getbyte:
        ldy #0
        lda (src),y
        inc src
        bne :+
        inc src+1
:       rts

; bit suivant dans C (poids fort d'abord)
getbit:
        lda nb
        bne :+
        jsr getbyte
        sta bits
        lda #8
        sta nb
:       dec nb
        asl bits
        rts

; gamma d'Elias entrelacé -> len
gamma:
        lda #1
        sta len
        lda #0
        sta len+1
@g:     jsr getbit
        bcc @e
        jsr getbit
        rol len
        rol len+1
        jmp @g
@e:     rts

; adresse de l'octet de rang (A, X) du plan -> ptr3, Y = 0
mappos:
        lda pos
        ldx pos+1
map:
        sta pl
        stx pl+1
        cpx #0
        bne @hi
        cmp #192
        bcs @r2
        lda #<(_rd_nt + 544)
        ldx #>(_rd_nt + 544)
        bne @add
@hi:    cpx #3
        bcc @r2
        cmp #$A0
        bcc @r2
        cmp #$C0
        bcc @r3
        lda #<(_rd_at - 960)
        ldx #>(_rd_at - 960)
        bne @add
@r3:    lda #<(_rd_buf + 32 - 928)
        ldx #>(_rd_buf + 32 - 928)
        bne @add
@r2:    lda #<(_rd_nt - 192)
        ldx #>(_rd_nt - 192)
@add:   clc
        adc pl
        sta ptr3
        txa
        adc pl+1
        sta ptr3+1
        ldy #0
        rts
