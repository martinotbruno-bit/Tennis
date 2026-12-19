; Royal Martinot — lancement d'une musique (3.12 : déplacé de la banque
; fixe, pleine, dans la banque des musiques ; relais music_play, audio_a.s).
; Les pistes du morceau sont copiées en RAM de cartouche : la NMI les lit
; quelle que soit la banque en place.
; (3.64) en assembleur (la version C prenait 421 octets) et sans table des
; longueurs : chaque piste est copiée jusqu'à sa paire de fin ($FF, 0).
; Place rendue aux musiques de l'entrée et de la parade du Grand Martinot.
;
; u16 __fastcall__ music_play_f(u16 id)

.export _music_play_f
.import _trk_ptr, _trk_start, _trk_timer, _music_loop, _mel_duty, _harm_duty
.import _song_trk, _song_loop, _song_duty
.import _canon3, _cn_hi, _cn_v, _mus_buf, _audio_lock, _music_cur, _snd_mode, _music_stop
.importzp ptr1, ptr2, tmp1, tmp2

NSONG = 22                      ; morceaux 1 à 21 (MUS_ANTHEM)

.segment "BANK10"

_music_play_f:
        pha
        lda #1
        sta _audio_lock
        jsr _music_stop
        pla
        sta _music_cur
        ldx _snd_mode           ; musique coupée (réglage SON)
        bne @off1
        tax
        beq @off1
        cmp #NSONG
        bcc :+
@off1:  jmp @off
:
        lda _song_loop,x
        sta _music_loop
        txa
        asl a
        tay
        lda _song_duty,y
        sta _mel_duty
        lda _song_duty+1,y
        sta _harm_duty
        lda #<_mus_buf
        sta ptr2
        lda #>_mus_buf
        sta ptr2+1
        tya
        asl a
        asl a
        sta tmp1                ; id x 8 : pistes du morceau dans song_trk
        lda #0
        sta tmp2                ; voix k x 2
@k:     ldy tmp1
        lda _song_trk,y
        sta ptr1
        lda _song_trk+1,y
        sta ptr1+1
        ora ptr1
        beq @nx
        ldx tmp2
        lda ptr2
        sta _trk_ptr,x
        sta _trk_start,x
        lda ptr2+1
        sta _trk_ptr+1,x
        sta _trk_start+1,x
        lda #1
        sta _trk_timer,x
@c:     ldy #0                  ; une paire (note, durée)
        lda (ptr1),y
        sta (ptr2),y
        tax
        iny
        lda (ptr1),y
        sta (ptr2),y
        lda ptr1
        clc
        adc #2
        sta ptr1
        bcc :+
        inc ptr1+1
:       lda ptr2
        clc
        adc #2
        sta ptr2
        bcc :+
        inc ptr2+1
:       cpx #$FF
        bne @c
@nx:    inc tmp1
        inc tmp1
        inc tmp2
        inc tmp2
        lda tmp2
        cmp #8
        bne @k
        lda _music_cur          ; (3.66) générique de fin : Canon de Pachelbel
        cmp #10                 ; MUS_CREDITS
        bne @off
        lda _trk_start          ; la piste de la mélodie, lue par les deux
        sta ptr1                ; violons, commence par trois cycles de silence
        lda _trk_start+1        ; (3 paires chacun) : 2e violon (voix 4, carré 1)
        sta ptr1+1              ; depuis l'octet 6, 1er (voix 0, carré 2) depuis
        ldx #4                  ; l'octet 12 : l'un entre deux mesures après
        ldy #6                  ; l'autre ; tous deux rebouclent à l'octet 18
@cv:    tya
        clc
        adc ptr1
        sta _trk_ptr,x
        lda ptr1+1
        adc #0
        sta _trk_ptr+1,x
        lda #18
        clc
        adc ptr1
        sta _trk_start,x
        lda ptr1+1
        adc #0
        sta _trk_start+1,x
        lda #1
        sta _trk_timer,x
        iny
        iny
        iny
        iny
        iny
        iny
        dex
        dex
        cpx #2                  ; (la basse garde sa piste)
        bne :+
        dex
        dex
:       cpx #$FE
        bne @cv
        lda #$FE                ; 3e violon muet (voix 6 non lancée) : le carré 1
        sta _cn_v+2             ; ne joue que le 2e (l'alternance vibrait)
        lda #1
        sta _canon3
        lda #$FF
        sta _cn_hi
@off:   lda #0
        sta _audio_lock
        tax
        rts
