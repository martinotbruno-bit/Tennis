; =========================================================================
; Londres 1903 — ROM autonome (MMC3, même agencement que dans le jeu) :
; banque fixe réduite à l'amorce du jeu (page 15 en $A000, appel), en boucle. La NMI va droit au moteur en $6000.
; =========================================================================
PPUCTRL   = $2000
PPUMASK   = $2001
PPUSTATUS = $2002

.segment "STUB"
reset:
    sei
    cld
    ldx #$40
    stx $4017
    ldx #$FF
    txs
    inx
@loop:
    ldx #6                      ; banque 7 en $8000-$BFFF (comme set_bank(7) du jeu)
    stx $8000
    lda #14
    sta $8001
    inx
    stx $8000
    lda #15
    sta $8001
    jsr $A000
    jmp @loop
irq:
    rti
chr_regs:
    .byte 0, 2, 4, 5, 6, 7

.segment "VECTORS"
    .word $6000, reset, irq
