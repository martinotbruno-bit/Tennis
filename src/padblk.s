; Royal Martinot — (3.77b) en match, seules les manettes des joueurs
; humains agissent (scènes, bandeau, ralenti, pause, écrans du set) : les
; autres sont bloquées à la lecture (pad_blk, pad_poll, crt0.s) jusqu'à la
; fin du match (after_match, screens.c) ; sans joueur humain, la manette 1.
; void pad_use(void), appelée par cer_entry (cer.c, début du match).

.export _pad_use
.import _pad_blk, _npl, _cfg

CFG_CTRL = 2                    ; (cfg.ctrl : CTRL_PAD1 0, CTRL_PAD2 1, CTRL_CPU 2)

.segment "BANK3"                 ; (3.98 : banque 3, place en banque 13 ; bank_call depuis cer_entry)

_pad_use:
        lda #$FF
        sta _pad_blk
        sta _pad_blk+1
        ldx _npl
@l:     dex
        bmi @e
        ldy _cfg+CFG_CTRL,x
        lda #0
        cpy #2
        bcs @l
        sta _pad_blk,y          ; manette d'un joueur humain : libre
        bcc @l
@e:     lda _pad_blk
        and _pad_blk+1
        beq @r
        lda #0                  ; aucun humain : la manette 1
        sta _pad_blk
@r:     rts
