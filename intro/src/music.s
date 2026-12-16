; =========================================================================
; Londres 1903 — lecteur de musique (appelé par la NMI à chaque trame).
; Morceau : 4 adresses (carré 1, carré 2, triangle, bruit ; 0 : muette).
; Flux d'une voie :
;   $00-$4F  note (table note_lo/note_hi), puis durée (trames)
;   $50      silence, puis durée
;   $F0 d v k  instrument : d rapport cyclique (0-3), v volume (0-15),
;              k trames par cran de décroissance (0 : tenu)
;   $FD      point de boucle      $FE  retour au point de boucle
;   $FF      fin de la voie
; Bruit : la note donne la période (bits 0-3) et le mode court (bit 4).
; Bruitages : sfx_lock[v] trames pendant lesquelles la musique n'écrit plus
; dans la voie v (le C écrit les registres) ; la note suivante est rejouée.
; =========================================================================

.export _music_tick, _music_play, _music_stop, _sfx_lock, _music_cur
.import note_lo, note_hi, song_tab, map6, _snd_mode
.importzp _sh6
.include "layout.inc"

.segment "ZEROPAGE"
mp:         .res 2              ; pointeur de flux en cours
mty:        .res 1              ; (NMI : jamais les registres du C)

.segment "BSS"
ch_lo:      .res 4
ch_hi:      .res 4
lp_lo:      .res 4
lp_hi:      .res 4
ch_t:       .res 4              ; trames avant l'octet suivant (0 : voie arrêtée)
ch_vol:     .res 4
ch_v0:      .res 4              ; volume de départ (instrument)
ch_duty:    .res 4
ch_dk:      .res 4              ; trames par cran
ch_dc:      .res 4              ; compteur
ch_on:      .res 4              ; note en cours (pas silence)
ch_new:     .res 4              ; note nouvelle : réécrire la période haute
ch_plo:     .res 4
ch_phi:     .res 4
_sfx_lock:  .res 4
_music_cur: .res 1
mtmp:       .res 1

.segment "CODE"

; void __fastcall__ music_play(u8 n) : morceau n (song_tab), depuis le début
; (la musique est en page basse de la banque 28 : placée le temps de lire)
_music_play:
    ldy _snd_mode               ; (réglage SON du jeu : bruitages seuls ou aucun, pas de musique)
    beq :+
    rts
:   tax
    lda _sh6
    pha
    lda #MUS_PAGE
    jsr map6
    txa
    jsr mplay
    pla
    jmp map6
mplay:
    sta _music_cur
    asl a
    asl a
    asl a                       ; 8 octets par morceau
    tay
    ldx #0
@ch:
    lda song_tab,y
    sta ch_lo,x
    sta lp_lo,x
    lda song_tab+1,y
    sta ch_hi,x
    sta lp_hi,x
    ora ch_lo,x
    beq :+
    lda #1
:   sta ch_t,x                  ; 1 : lire au prochain tick ; 0 : muette
    lda #0
    sta ch_on,x
    sta ch_dk,x
    lda #10
    sta ch_v0,x
    lda #2
    sta ch_duty,x
    iny
    iny
    inx
    cpx #4
    bne @ch
    jsr silence
    lda #$0F
    sta $4015
    rts

; void music_stop(void)
_music_stop:
    lda #0
    ldx #3
:   sta ch_t,x
    sta ch_on,x
    dex
    bpl :-
    lda #$FF
    sta _music_cur
silence:
    lda #$30
    sta $4000
    sta $4004
    sta $400C
    lda #$80
    sta $4008
    lda #$08                    ; (balayage coupé)
    sta $4001
    sta $4005
    rts

_music_tick:
    ldx #0
@loop:
    lda ch_t,x
    beq @next
    dec ch_t,x
    bne @env
    jsr read_ch
@env:
    jsr env_ch
@next:
    lda _sfx_lock,x
    beq :+
    dec _sfx_lock,x
    bne :+
    lda #1
    sta ch_new,x                ; (fin du bruitage : période rejouée)
    cpx #2
    bcs :+
    txa                         ; (carrés : glissando matériel coupé, sinon la
    asl a                       ;  musique qui reprend glisse et « vibre »)
    asl a
    tay
    lda #$08
    sta $4001,y
:   inx
    cpx #4
    bne @loop
    rts

; lit les commandes de la voie X jusqu'à une note ou un silence
read_ch:
    lda ch_lo,x
    sta mp
    lda ch_hi,x
    sta mp+1
    ldy #0
@cmd:
    lda (mp),y
    iny
    cmp #$50
    bcc @note
    beq @rest
    cmp #$F0
    beq @ins
    cmp #$FD
    beq @mark
    cmp #$FE
    beq @jump
    ; $FF : fin
    lda #0
    sta ch_t,x
    sta ch_on,x
    jmp @store
@mark:
    tya
    clc
    adc mp
    sta lp_lo,x
    lda mp+1
    adc #0
    sta lp_hi,x
    jmp @cmd
@jump:
    lda lp_lo,x
    sta mp
    lda lp_hi,x
    sta mp+1
    ldy #0
    jmp @cmd
@ins:
    lda (mp),y
    iny
    sta ch_duty,x
    lda (mp),y
    iny
    sta ch_v0,x
    lda (mp),y
    iny
    sta ch_dk,x
    jmp @cmd
@rest:
    lda #0
    sta ch_on,x
    lda (mp),y
    iny
    sta ch_t,x
    jmp @store
@note:
    sta mtmp
    lda (mp),y
    iny
    sta ch_t,x
    lda #1
    sta ch_on,x
    sta ch_new,x
    lda ch_v0,x
    sta ch_vol,x
    lda ch_dk,x
    sta ch_dc,x
    cpx #3
    beq @noise
    sty mty
    ldy mtmp
    lda note_lo,y
    sta ch_plo,x
    lda note_hi,y
    sta ch_phi,x
    ldy mty
    jmp @store
@noise:
    lda mtmp
    and #$0F
    sta ch_plo,x
    lda mtmp
    and #$10
    beq :+
    lda #$80
:   ora ch_plo,x
    sta ch_plo,x
@store:
    tya
    clc
    adc mp
    sta ch_lo,x
    lda mp+1
    adc #0
    sta ch_hi,x
    rts

; enveloppe et registres de la voie X
env_ch:
    lda ch_on,x
    bne :+
    jmp @off
:
    lda ch_dk,x
    beq @regs
    dec ch_dc,x
    bne @regs
    lda ch_dk,x
    sta ch_dc,x
    lda ch_vol,x
    beq @regs
    dec ch_vol,x
@regs:
    lda _sfx_lock,x
    bne @rts
    cpx #2
    beq @tri
    cpx #3
    beq @noi
    ; carrés
    txa
    asl a
    asl a
    tay
    lda ch_duty,x
    lsr a
    ror a
    ror a
    and #$C0
    ora #$30
    ora ch_vol,x
    sta $4000,y
    lda ch_plo,x
    sta $4002,y
    lda ch_new,x
    beq @rts
    lda ch_phi,x
    ora #$08
    sta $4003,y
    lda #0
    sta ch_new,x
@rts:
    rts
@tri:
    lda ch_t,x                  ; (dernière trame de la note : coupure, notes détachées)
    cmp #1
    beq @trioff
    lda #$FF
    sta $4008
    lda ch_plo,x
    sta $400A
    lda ch_new,x
    beq @rts
    lda ch_phi,x
    ora #$08
    sta $400B
    lda #0
    sta ch_new,x
    rts
@trioff:
    lda #$80
    sta $4008
    rts
@noi:
    lda ch_vol,x
    ora #$30
    sta $400C
    lda ch_plo,x
    sta $400E
    lda ch_new,x
    beq @rts
    lda #$08
    sta $400F
    lda #0
    sta ch_new,x
    rts
@off:
    lda _sfx_lock,x
    bne @rts
    cpx #2
    beq @trioff
    txa
    asl a
    asl a
    tay
    lda #$30
    sta $4000,y
    rts
