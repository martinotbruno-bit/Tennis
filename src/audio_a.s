; Royal Martinot — son (3.44 : ancien audio.c réécrit en assembleur, banque
; fixe ; même logique, mêmes écritures dans les registres de l'APU).
; Bruitages : carré 1 et bruit ; musiques et jingles (jamais pendant les
; échanges, cf. CDC 11.2) : carré 2 (mélodie), triangle (basse), carré 1
; (harmonie) et bruit (percussions), ces deux derniers cédant la place aux
; bruitages. Toutes les mélodies sont des compositions originales.
;
; Le lecteur de musique (audio_tick, sprp.s) est appelé par la NMI à chaque
; trame. Les morceaux sont dans la banque 10 (music_data.c) et copiés en RAM
; de cartouche (mus_buf) par music_play_f (musbank.c, banque 10).

.export _noise_hold, _noise_pri, _audio_lock, _music_cur, _snd_mode, _note_period, _mus_buf, _step_t
.export _music_stop, _music_play, _music_none
.export _sfx_hit, _sfx_bounce, _sfx_net, _sfx_fault, _sfx_whistle, _sfx_crowd
.export _sfx_menu_move, _sfx_menu_ok, _sfx_menu_val, _sfx_menu_back, _sfx_menu_no, _sfx_toss
.export _sfx_step, _snd_set, _sfx_canon, _sfx_perfect, _sfx_clap, _sfx_ooh
.export _sfx_groan, _sfx_hush, _sfx_out, _sfx_svfault, _sfx_let, _sfx_umpire
.export _sfx_swing, _sfx_fw_launch, _sfx_fw_pop
.import _trk_ptr, _canon3, _p1_hold, _cfg, _dpcm_addr, _dpcm_len, _dpcm_rate
.import _music_play_f, _far_call1
.importzp _frame_cnt, _fc_bank, _fc_fn, tmp1, tmp2, tmp3

CFG_SURFACE = 14            ; MatchCfg.surface
CFG_ENV     = 18            ; MatchCfg.env
ENV_MARGAUX = 4
BANK_MUSIC  = 10
MUS_BUF     = 520
V_POK       = 3

.segment "BSS"
_noise_hold: .res 1         ; le canal de bruit sert à un bruitage (trames) : pas de pas
_audio_lock: .res 1         ; 1 : état en cours de modification, la NMI attend
_music_cur:  .res 1         ; morceau en cours (MUS_*)
_snd_mode:   .res 1         ; 0 musique + bruitages, 1 bruitages seuls, 2 aucun son
_noise_pri:  .res 1         ; priorité du son de bruit en cours (aussi lu par bounce_f, extra2.c)

.segment "WBSS"
_mus_buf:    .res MUS_BUF   ; (3.12 : rempli par music_play_f, banque 10)

.segment "VRAMBUF"
_step_t:     .res 1         ; trame du dernier pas

.segment "RODATA"
_note_period:
    .word 1709,1613,1523,1437,1356,1280,1208,1140,1076,1016,959,905
    .word 854,806,761,718,678,640,604,570,538,507,479,452
    .word 427,403,380,359,338,319,301,284,268,253,239,225
    .word 213,201,189,179,169,159,150,142,134,126,119,112
; rebond : bruit propre à chaque surface (terre sourde, gazon doux, dur sec,
; moquette mate, sable feutré, glace claquante)
bnc_per: .byte $0E, $0D, $0A, $0C, $0F, $07

.segment "CODE"

; void music_stop(void)
_music_stop:
    lda #0
    sta _trk_ptr+0
    sta _trk_ptr+1
    sta _trk_ptr+2
    sta _trk_ptr+3
    sta _trk_ptr+4
    sta _trk_ptr+5
    sta _trk_ptr+6
    sta _trk_ptr+7
    sta _canon3             ; (3.66) fin du canon du générique
    lda #$30
    sta $4004
    lda #$80
    sta $4008
    lda _p1_hold
    bne :+
    lda #$30
    sta $4000
:   rts

; void music_play(u8 id) : corps dans la banque des musiques (musbank.c)
_music_play:
    ldx #BANK_MUSIC
    stx _fc_bank
    ldx #<_music_play_f
    stx _fc_fn
    ldx #>_music_play_f
    stx _fc_fn+1
    ldx #0
    jmp _far_call1

; u8 music_none(void) : 1 si aucune musique
_music_none:
    ldx #0
    lda _trk_ptr+0
    ora _trk_ptr+1
    beq :+
    txa
    rts
:   lda #1
    rts

; Carré 1. Balayage « inactif » : $08 (sens descendant, décalage 0) et non
; $00 : sur la vraie NES, avec le sens montant et un décalage 0, l'unité de
; balayage coupe toute note de période > $3FF, même désactivée.
; pulse1 : A = enveloppe, X = balayage, tmp1/tmp2 = période (bas/haut)
pulse1:
    ldy #12                 ; l'harmonie de la musique attend
    sty _p1_hold
    sta $4000
    stx $4001
    lda tmp1
    sta $4002
    lda tmp2
    ora #$08
    sta $4003
    rts

; pulse1 avec une période constante
.macro P1 env, sweep, per
    lda #<(per)
    sta tmp1
    lda #>(per)
    sta tmp2
    lda #env
    ldx #sweep
.endmacro

; Canal de bruit partagé : chaque son a une priorité ; tant qu'un son plus
; important n'est pas fini (noise_hold), un son moins important est ignoré.
; noise : A = enveloppe, X = période, tmp1 = priorité, tmp2 = durée
noise:
    ldy _noise_hold
    beq :+
    ldy tmp1
    cpy _noise_pri
    bcc @rt
:   ldy tmp1
    sty _noise_pri
    ldy tmp2
    sty _noise_hold
    sta $400C
    stx $400E
    lda #$08
    sta $400F
@rt:
    rts

.macro NZ env, per, pri, hold
    lda #pri
    sta tmp1
    lda #hold
    sta tmp2
    lda #env
    ldx #per
    jsr noise
.endmacro

; Échantillons DPCM (dpcm.s) : voix de l'arbitre et « pok ». Un « pok » ne
; coupe jamais une annonce. Au court Margaux, la princesse annonce d'une
; voix plus aiguë (lecture 2 crans plus rapide). dpcm : A = échantillon
dpcm:
    tax
    lda _snd_mode
    cmp #2
    beq @rt
    lda _dpcm_rate,x
    cpx #V_POK
    bne @voice
    lda $4015
    and #$10
    bne @rt                 ; une annonce est en cours
    lda _dpcm_rate,x
    bne @go                 ; (débits jamais nuls)
@voice:
    ldy _cfg+CFG_ENV
    cpy #ENV_MARGAUX
    bne @go
    clc
    adc #2
@go:
    ldy #$0F                ; arrête l'échantillon en cours
    sty $4015
    sta $4010
    lda _dpcm_addr,x
    sta $4012
    lda _dpcm_len,x
    sta $4013
    lda #$1F
    sta $4015
@rt:
    rts

; void sfx_hit(u8 power) : « pok », note brève qui descend, plus grave si la
; frappe est forte (période 120 + power * 30) ; « pok » échantillonné ; corps
; au triangle (libre pendant le match, sans musique : période 260 + power * 6)
_sfx_hit:
    sta tmp3
    lsr a                   ; 15 * power = 16 * power - power (sur 16 bits)
    lsr a
    lsr a
    lsr a
    sta tmp2
    lda tmp3
    asl a
    asl a
    asl a
    asl a
    sec
    sbc tmp3
    sta tmp1
    bcs :+
    dec tmp2
:
    asl tmp1                ; 30 * power
    rol tmp2
    lda tmp1
    clc
    adc #120
    sta tmp1
    bcc :+
    inc tmp2
:   lda #$81
    ldx #$8A
    jsr pulse1
    lda #V_POK
    jsr dpcm
    lda _trk_ptr+2
    ora _trk_ptr+3
    bne @rt
    lda tmp3                ; 3 * power
    asl a
    sta tmp1
    lda #0
    rol a
    sta tmp2
    lda tmp1
    clc
    adc tmp3
    sta tmp1
    bcc :+
    inc tmp2
:   asl tmp1                ; 6 * power
    rol tmp2
    lda #$0A                ; compteur linéaire : ~40 ms
    sta $4008
    lda tmp1
    clc
    adc #<260
    sta $400A
    lda tmp2
    adc #>260
    ora #$08
    sta $400B
@rt:
    rts

; période du rebond selon la surface (dur par défaut) -> A
surf_per:
    ldx _cfg+CFG_SURFACE
    cpx #6
    bcc :+
    ldx #2
:   lda bnc_per,x
    rts

; void sfx_bounce(void) : dribble avant le service et balle du ramasseur :
; souffle bref et discret, seulement si le canal de bruit est libre
_sfx_bounce:
    lda _noise_hold
    bne :+
    jsr surf_per
    tax
    lda #$14
    sta $400C
    stx $400E
    lda #$28
    sta $400F
:   rts

_sfx_net:
    NZ $03, $0E, 3, 12
    P1 $83, $08, 900
    jmp pulse1
_sfx_fault:
    P1 $84, $08, 1140
    jmp pulse1
_sfx_whistle:
    P1 $45, $B1, 100
    jmp pulse1
; void sfx_crowd(u8 s) : réaction du public
_sfx_crowd:
    and #7
    clc
    adc #$08
    ldx #2
    stx tmp1
    ldx #40
    stx tmp2
    ldx #$02
    jmp noise

; sons des menus : volume fixe, durée courte (compteur de longueur : 10
; demi-trames)
menu_tone:
    jsr pulse1
    lda tmp2
    sta $4003
    rts
_sfx_menu_move:
    P1 $95, $08, 240
    jmp menu_tone
_sfx_menu_ok:
    P1 $95, $89, 180
    jmp menu_tone
; void sfx_menu_val(u8 right) : glissando vers l'aigu (droite) ou le grave
_sfx_menu_val:
    tay
    beq :+
    P1 $55, $9A, 320
    jmp menu_tone
:   P1 $55, $92, 220
    jmp menu_tone
_sfx_menu_back:                 ; (3.94e : plus grave et qui descend plus vite, bien distinct de « valider », qui monte)
    P1 $95, $A2, 260
    jmp menu_tone
; (3.94e) « impossible » : bourdon grave, onde étroite, qui descend encore
_sfx_menu_no:
    P1 $5A, $83, 640
    jmp menu_tone
_sfx_toss:
    P1 $81, $8B, 400
    jmp pulse1

; void sfx_step(void) : pas, bruit sourd très bref à faible volume, jamais
; par-dessus un autre son de bruit ; un au plus toutes les 6 trames, tous
; joueurs confondus ; un cran plus grave que le rebond (feutré)
_sfx_step:
    lda _noise_hold
    bne @rt
    lda _frame_cnt
    sec
    sbc _step_t
    cmp #6
    bcc @rt
    lda _frame_cnt
    sta _step_t
    jsr surf_per
    cmp #15
    bcs :+
    adc #1
:   tax
    lda #$11                ; volume constant 1, compteur de durée actif
    sta $400C
    stx $400E
    lda #$18                ; durée très courte
    sta $400F
@rt:
    rts

; void snd_set(u8 m) : 2 = APU muet, 1 = musique arrêtée, 0 = tout
_snd_set:
    sta _snd_mode
    ldx #$0F
    cmp #2
    bne :+
    ldx #0
:   stx $4015
    tax
    beq :+
    lda #1
    sta _audio_lock
    jsr _music_stop
    lda #0
    sta _audio_lock
:   rts

; service canon : « boum » sourd, puis un claquement qui descend
_sfx_canon:
    NZ $05, $0F, 4, 15
    P1 $84, $93, 140
    jmp pulse1
; frappe parfaite : impact plus sec et plus aigu
_sfx_perfect:
    P1 $83, $8B, 70
    jsr pulse1
    NZ $02, $03, 3, 10
    rts
; un seul applaudissement timide (générique)
_sfx_clap:
    NZ $01, $05, 2, 8
    rts
; public : « OOOH » (balle dehors de peu), soupir (double faute), silence
_sfx_ooh:
    NZ $0B, $05, 4, 40
    P1 $4C, $BA, 520
    jmp pulse1
_sfx_groan:
    NZ $09, $09, 4, 30
    P1 $4B, $B3, 420
    jmp pulse1
_sfx_hush:
    lda #$30
    sta $400C
    lda #0
    sta _noise_hold
    rts

; annonce : la voix domine. Bip discret (volume 3) ; le public se tait (le
; canal de bruit est réservé 30 trames). Dehors, service faux (0, 1) : bip
; grave (période $150) ; let, score : aigu ($05C). A = annonce
_sfx_out:
    lda #0
    beq _sfx_umpire
_sfx_svfault:
    lda #1
    bne _sfx_umpire
_sfx_let:
    lda #2
_sfx_umpire:
    ldx #$93                ; bip discret : 50 %, volume fixe 3
    stx $4000
    ldx #$08
    stx $4001
    ldx #$50
    ldy #1
    cmp #2
    bcc :+
    ldx #$5C
    ldy #0
:   stx $4002
    sty $4003
    ldx #12
    stx _p1_hold
    ldx #$30                ; silence du public
    stx $400C
    ldx #5
    stx _noise_pri
    ldx #30
    stx _noise_hold
    jmp dpcm

; geste de raquette : souffle sourd, bref et discret, si le bruit est libre
_sfx_swing:
    lda _noise_hold
    bne :+
    lda #$14
    sta $400C
    lda #$07
    sta $400E
    lda #$28
    sta $400F
:   rts

; feu d'artifice : sifflement de la fusée qui monte, puis « pop »
_sfx_fw_launch:
    P1 $4A, $BB, 700
    jmp pulse1
_sfx_fw_pop:
    NZ $04, $0C, 3, 12
    P1 $82, $08, 1600
    jmp pulse1
