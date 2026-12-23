; Royal Martinot — (3.77) stade en perspective : l'ola (extras.c, ola_row,
; far_call ; banque 21, place libre : stcrowd.s, banque 27, est pleine).
; u16 __fastcall__ st_row_f(u16 a) : rangée a & 255 (0 à 25) debout si
; a > 255 ; compte les rangées debout de ses deux groupes (gauche, droite).

.export _st_row_f
.import _st_map
.importzp tmp1

ST_UPR   = _st_map            ; rangées debout (une par octet)
ST_ROW   = _st_map + 26
ST_UPC   = _st_map + 104
ST_DIRTY = _st_map + 131

.segment "BANK21"

_st_row_f:
        tay
        txa                     ; 1 debout, 0 assis
        cmp ST_UPR,y
        beq @same
        sta ST_UPR,y
        asl a
        sec
        sbc #1                  ; +1 ou -1
        sta tmp1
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
