; Royal Martinot — (4.03b) armé du service à la cuillère.
; Le serveur (humain : A + B juste après le lancer ; ordinateur : décidé au
; départ du lancer) rattrape la balle et baisse la raquette : c'est le signe
; que le receveur peut voir. La cuillère part SPOON_W / 4 trames plus tard.
; Compteur dans les bits 2 à 5 de spn (divet.s). Banque 2 (la place).
;
; u16 __fastcall__ spoon_f(u16 a), a = joueur | drapeau :
;   0x200 : armer (humain) ; rend 1
;   0x100 : l'ordinateur tente-t-il la cuillère ? (en simple, NORMAL et plus,
;           1re balle hors balle de break à sauver, pas encore jouée dans ce
;           jeu, relanceur à plus de 12 px derrière sa ligne : 1 fois sur 8) ;
;           si oui, arme et rend 1, sinon 0
;   0     : une trame d'armé ; rend 1, puis à la dernière 0x200 | croix de
;           la frappe (manette du serveur, au hasard pour l'ordinateur)

.export _spoon_f
.import _spn, _bz, _bvz, _bgrav, _cfg, _npl, _ply, _faults, _tac_safe, _rand8
.importzp _pad1, _pad2, tmp1

CF_CTRL  = 2
CF_LEVEL = 10
SPOON_W  = 10 << 2

.segment "BANK2"
_spoon_f:
        sta tmp1                ; joueur
        txa
        lsr a
        bcs @cpu
        lsr a
        bcs @arm
        lda _spn                ; une trame d'armé
        sec
        sbc #4
        sta _spn
        and #$3C
        bne @one
        ldy tmp1
        ldx _cfg+CF_CTRL,y
        lda _pad1
        dex
        bmi @hit                ; manette 1
        lda _pad2
        dex
        bmi @hit                ; manette 2
        jsr _rand8              ; ordinateur : croix au hasard
@hit:   ldx #2
        rts
@cpu:   lda _faults
        ora _npl                ; (npl - 2 : en simple)
        cmp #2
        bne @no
        lda tmp1
        and #1
        tay
        lda _tac_safe,y
        bne @no
        lda _spn
        bmi @no
        ldy tmp1
        lda _cfg+CF_LEVEL,y
        beq @no
        tya
        eor #1
        asl a
        tay
        lda _ply+1,y            ; relanceur loin : PX < 36 ($09xx) ou PX >= 228 ($39xx)
        cmp #$09
        bcc :+
        cmp #$39
        bcc @no
:       jsr _rand8
        and #7
        bne @no
@arm:   lda _spn
        ora #SPOON_W
        sta _spn
        lda #<(10 * 64)
        sta _bz
        lda #>(10 * 64)
        sta _bz+1
        lda #0
        sta _bvz
        sta _bvz+1
        sta _bgrav
@one:   lda #1
        ldx #0
        rts
@no:    lda #0
        tax
        rts
