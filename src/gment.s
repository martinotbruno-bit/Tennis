; Royal Martinot — (3.53) Grand Martinot (et Martinworld Tour) : entrée de
; nuit, avant le gros plan du podium (podium.c, gm_st = 1). Banque 27.
;  - trames 0-127 : deux projecteurs (disques dorés en trame, 4 sprites
;    chacun, une tuile retournée) balaient les tribunes, la fanfare se tait,
;    le public murmure ;
;  - 128-175 : ils descendent se fixer sur le tunnel, en bas de l'écran ;
;  - 176-335 : le vainqueur (en double : les deux) sort du tunnel et monte
;    le tapis rouge, de dos, entre la haie d'honneur des ramasseurs (qui
;    applaudissent une fois qu'il est passé), sous les flashs des
;    photographes ; un seul projecteur le suit, à ses pieds ;
;  - 336 : sur l'estrade dorée, il se retourne et lève les bras : feu
;    d'artifice, clameur, fanfare ;
;  - 480 (ou A, après 60 trames) : le gros plan (podium_build, gm_st = 3).
; Décor : tribunes (rangées 0-3, et sur les côtés des rangées 12 à 29),
; filets dorés (4 et 8), titre (5, écrit par podium.c), estrade (10-11),
; tapis à liseré doré (colonnes 14-17, rangées 12-25), tunnel (12-19,
; 26-29). Tuiles $60-$67 de la table du décor (podium_build les remplace).

.export _gm_enter_build, _gm_enter_tick
.import _gm_st, _podium_build, _pod_t, _fl_t, _c_pl, _c_pl2, _c_dbl, _zb_nt
.import _pal_buf, _pal_set_player, _ppu_on, _ppu_off, _music_play, _sfx_crowd
.import _spr_begin, _spr_end, _spr1, _spr_person_v, _view_x, _trophy_tile
.import _clear_screen, _chr_borrow_restore, _bank_call
.import _pv_x, _pv_y, _pv_c, _pv_front, _pv_pose, _pv_flip
.import _far_call, _fw_draw, _fw_sound, pusha, pushax
.importzp _persp, _pj_sg, _pal_dirty, _pad1_new, tmp1, tmp2, tmp3

GE_Y   = _zb_nt+0           ; pieds du vainqueur (0 : pas encore sorti) ; zb_nt : libre ici
GE_K   = _zb_nt+1           ; ramasseur
GE_Q   = _zb_nt+2           ; quart du disque
GE_SX  = _zb_nt+3
GE_SY  = _zb_nt+4
GE_A   = _zb_nt+5           ; projecteurs : 2 k ou 3 t
GE_B   = _zb_nt+6           ; 4 k

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007

T_FAN  = $60                    ; public ($60, $61)
T_HL   = $62                    ; filet (couleur 2)
T_C1   = $63                    ; plein, couleur 1 (tapis ; cadre du tunnel)
T_EL   = $64                    ; tapis, liseré à gauche
T_ER   = $65                    ; tapis, liseré à droite
T_TOP  = $66                    ; dessus de l'estrade
T_C2   = $67                    ; plein, couleur 2 (estrade ; fond du tunnel)

POSE_IDLE = 0
POSE_RUN1 = 1
POSE_JOY  = 6
MUS_VICTORY = 4
BANK_TRAIN = 20
T_WALK = 176                    ; le vainqueur sort du tunnel
T_UP   = 336                    ; sur l'estrade
T_END  = 480
Y_TOP  = 84                     ; ses pieds, sur l'estrade
PAD_AS = $90                    ; A, START

.segment "RODATA27"

; plan 0 puis plan 1
ge_chr:
        .byte $00,$66,$66,$7E,$7E,$7E,$00,$00, $FF,$FF,$FF,$81,$81,$81,$FF,$00 ; public : têtes, maillots, sièges
        .byte $00,$33,$33,$3F,$3F,$3F,$00,$00, $FF,$FF,$FF,$C0,$C0,$C0,$FF,$00
        .byte $00,$00,$00,$00,$00,$00,$00,$00, $00,$00,$00,$FF,$FF,$00,$00,$00 ; filet
GE_CHR_N = * - ge_chr
; puis 4 tuiles d'octets répétés (plan 0, plan 1) : plein 1, liserés, estrade
ge_rep: .byte $FF,$00, $3F,$C0, $FC,$03
GE_REP_N = * - ge_rep
ge_top: .byte $FF,$FF,$00,$00,$00,$00,$00,$00, $FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF ; estrade
        .byte $00,$00,$00,$00,$00,$00,$00,$00, $FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF ; plein 2

; quart de disque (haut-gauche) en trame : le projecteur (tuile de la coupe)
ge_spot: .byte $05,$0A,$15,$2A,$55,$AA,$55,$AA, 0,0,0,0,0,0,0,0

; morceaux de rangées (comme poddecor.s) : adresse, n (>= $80 : répété), tuiles
ge_run:
        .byte $20,$80, $80+32, T_HL                     ; filets dorés
        .byte $21,$00, $80+32, T_HL
        .byte $21,$4C, $80+8, T_TOP                     ; estrade
        .byte $21,$6C, $80+8, T_C2
        .byte $23,$4C, $80+8, T_C1                      ; tunnel : cadre
        .byte $23,$6C, 8, T_C1,T_C2,T_C2,T_C2,T_C2,T_C2,T_C2,T_C1
        .byte $23,$8C, 8, T_C1,T_C2,T_C2,T_C2,T_C2,T_C2,T_C2,T_C1
        .byte $23,$AC, 8, T_C1,T_C2,T_C2,T_C2,T_C2,T_C2,T_C2,T_C1
        ; attributs : rangées 4-11 dorées (2), tapis (1), tunnel (3)
        .byte $23,$C8, $80+16, $AA
        .byte $23,$DB, 2, $44,$11
        .byte $23,$E3, 2, $44,$11
        .byte $23,$EB, 2, $44,$11
        .byte $23,$F3, 2, $F4,$F1
        .byte $23,$FB, 2, $0F,$0F
        .byte 0

; palettes du décor : nuit, maillots, sièges, peau ; tapis rouge, or ;
; or (ombre, estrade, lettres) ; tunnel ; sprites 3 : projecteurs, feux
ge_pal: .byte $01,$21,$06,$27, $01,$16,$28,$30, $01,$17,$28,$38, $01,$00,$0F,$10
ge_spr3: .byte $01,$28,$10,$30

; haie d'honneur : x, pieds (gauche, droite en quinconce), personnage
kid_x:  .byte 100, 156, 100, 156, 100, 156
kid_y:  .byte 120, 138, 156, 174, 192, 210
kid_c:  .byte 3, 7, 9, 12, 5, 10

; ---------------------------------------------------------------------------
; void gm_enter_build(void) — rendu coupé (comp_end_screen, podium_build)
_gm_enter_build:
        bit PPUSTATUS
        lda #$06                ; tuiles $60.. ($0600)
        sta PPUADDR
        lda #$00
        sta PPUADDR
        tax
:       lda ge_chr,x
        sta PPUDATA
        inx
        cpx #GE_CHR_N
        bne :-
        ldx #0                  ; $63-$65 : octets répétés
@rp:    lda ge_rep,x
        ldy #8
:       sta PPUDATA
        dey
        bne :-
        inx
        cpx #GE_REP_N
        bne @rp
        ldx #0                  ; $66-$67
:       lda ge_top,x
        sta PPUDATA
        inx
        cpx #32
        bne :-
        lda _trophy_tile        ; projecteur : tuile de sprites de la coupe
        jsr spadr
        ldx #0
:       lda ge_spot,x
        sta PPUDATA
        inx
        cpx #16
        bne :-
        ; tribunes du haut (rangées 0-3), en quinconce
        lda #$20
        sta PPUADDR
        ldx #0
        stx PPUADDR
:       txa
        lsr a
        lsr a
        lsr a
        lsr a
        lsr a
        stx tmp1
        eor tmp1
        and #1
        ora #T_FAN
        sta PPUDATA
        inx
        cpx #128
        bne :-
        ; tribunes des côtés (colonnes 0-1, 30-31) et tapis, rangées 12 à 29
        lda #$80
        sta tmp1
        lda #$21
        sta tmp2                ; $2180 : rangée 12
        lda #12
        sta tmp3
@row:   lda tmp2
        sta PPUADDR
        lda tmp1
        sta PPUADDR
        lda #T_FAN
        sta PPUDATA
        lda #T_FAN+1
        sta PPUDATA
        lda tmp2
        sta PPUADDR
        lda tmp1
        ora #30
        sta PPUADDR
        lda #T_FAN+1
        sta PPUDATA
        lda #T_FAN
        sta PPUDATA
        lda tmp3
        cmp #26
        bcs :+
        lda tmp2                ; tapis (rangées 12-25)
        sta PPUADDR
        lda tmp1
        ora #14
        sta PPUADDR
        lda #T_EL
        sta PPUDATA
        lda #T_C1
        sta PPUDATA
        sta PPUDATA
        lda #T_ER
        sta PPUDATA
:       lda tmp1
        clc
        adc #32
        sta tmp1
        bcc :+
        inc tmp2
:       inc tmp3
        lda tmp3
        cmp #30
        bne @row
        ; morceaux de rangées et attributs
        ldx #0
@run:   lda ge_run,x
        beq @pal
        sta PPUADDR
        lda ge_run+1,x
        sta PPUADDR
        lda ge_run+2,x
        inx
        inx
        inx
        cmp #$80
        bcs @rep
        tay
:       lda ge_run,x
        sta PPUDATA
        inx
        dey
        bne :-
        beq @run
@rep:   and #$7F
        tay
        lda ge_run,x
:       sta PPUDATA
        dey
        bne :-
        inx
        bne @run
        ; palettes ; sprites : 0 vainqueur(s), 1 ramasseurs, 3 projecteurs
@pal:   ldx #15
:       lda ge_pal,x
        sta _pal_buf,x
        dex
        bpl :-
        ldx #3
:       lda ge_spr3,x
        sta _pal_buf+28,x
        dex
        bpl :-
        lda #0
        jsr pusha
        lda _c_pl
        jsr _pal_set_player
        lda #1
        jsr pusha
        lda #3
        jsr _pal_set_player
        lda #0
        sta _persp
        sta _fl_t
        ldx #3
:       sta _view_x,x
        dex
        bpl :-
        lda _pal_buf
        sta _pal_buf+16
        lda #1
        sta _pal_dirty
        rts

; tuile de sprites A -> adresse PPU ($1000 + 16 A)
spadr:  ldx #$01
        stx tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        asl a
        rol tmp1
        bit PPUSTATUS
        ldx tmp1
        stx PPUADDR
        sta PPUADDR
        rts

; ---------------------------------------------------------------------------
; void gm_enter_tick(void) — pod_t déjà avancé (gm_tick)
_gm_enter_tick:
        lda _pod_t+1
        ldx _pod_t
        ; fin : 480 trames, ou A après 60
        cmp #>T_END
        bcc :+
        cpx #<T_END
        bcs @end
:       ora _pod_t+1            ; (A : 0 tant que pod_t < 256)
        bne :+
        cpx #61
        bcc @go
:       lda _pad1_new
        and #PAD_AS
        beq @go
@end:   lda #3
        sta _gm_st
        jsr _ppu_off
        jsr _clear_screen       ; (le tunnel restait sous les noms)
        jsr _chr_borrow_restore ; (la tuile de la coupe, prise par le projecteur)
        lda #8                  ; (podium.c, banque 8)
        jsr pusha
        lda #<_podium_build
        ldx #>_podium_build
        jsr _bank_call
        jmp _ppu_on
@go:    ; sons : la fanfare se tait, le public murmure ; puis clameurs
        jsr evt
        jsr _spr_begin
        ; le vainqueur : y (pieds), 0 tant qu'il n'est pas sorti
        jsr winy
        sta GE_Y
        cmp #0
        beq @kids
        lda #128
        ldx _c_pl
        ldy #0
        jsr walker
        lda _c_dbl
        beq :+
        lda #148
        ldx _c_pl2
        ldy #2
        jsr walker
        ; le projecteur à ses pieds
:       lda GE_Y
        sec
        sbc #10
        tay
        lda #120
        jsr spot
        jmp @kids2
@kids:  ; projecteurs : les tribunes, puis le tunnel
        jsr beams
@kids2: ; haie d'honneur (4 en double : place dans l'OAM)
        ldx #5
        lda _c_dbl
        beq :+
        ldx #3
:       stx GE_K
@k:     ldx GE_K
        lda kid_x,x
        sta _pv_x
        lda kid_y,x
        sta _pv_y
        lda kid_c,x
        sta _pv_c
        lda #1
        sta _pv_front
        sta _pj_sg              ; (palette 1)
        lda #0
        sta _pv_x+1
        sta _pv_y+1
        sta _pv_flip
        ldy GE_Y                ; applaudit une fois le vainqueur passé
        beq @idle
        lda kid_y,x
        cmp GE_Y
        bcc @idle
        beq @idle
        lda _pod_t
        and #8
        beq @idle
        lda #POSE_JOY
        bne @ps
@idle:  lda #POSE_IDLE
@ps:    sta _pv_pose
        jsr _spr_person_v
        dec GE_K
        bpl @k
        ; feu d'artifice sur l'estrade
        lda _pod_t+1
        beq @noff
        lda _pod_t
        sec
        sbc #<T_UP
        cmp #130
        bcs @noff
        eor #$FF
        clc
        adc #131                ; 130 .. 1
        pha
        jsr _fw_sound
        lda #BANK_TRAIN
        jsr pusha
        lda #<_fw_draw
        ldx #>_fw_draw
        jsr pushax
        pla
        ldx #0
        jsr _far_call
@noff:  jmp _spr_end

; y des pieds du vainqueur (A ; 0 : pas encore là) ; Z selon A
winy:   lda _pod_t+1
        bne @up
        lda _pod_t
        cmp #T_WALK
        bcc @no
        eor #$FF                ; 244 - (t - 176) = 420 - t, sur 8 bits
        sec
        adc #<420
        rts
@up:    lda _pod_t
        cmp #<T_UP
        bcs @top
        eor #$FF
        sec
        adc #<420               ; (t >= 256 : 420 - t)
        cmp #Y_TOP
        bcs :+
@top:   lda #Y_TOP
:       rts
@no:    lda #0
        rts

; A : x, X : personnage, Y : indice (palette : indice & 1) ; GE_Y : pieds
walker: sta _pv_x
        stx _pv_c
        sty _pj_sg
        lda GE_Y
        sta _pv_y
        lda #0
        sta _pv_x+1
        sta _pv_y+1
        sta _pv_flip
        lda GE_Y
        cmp #Y_TOP
        beq @top
        lda #0                  ; de dos, il marche
        sta _pv_front
        lda _pod_t
        lsr a
        lsr a
        lsr a
        and #1
        clc
        adc #POSE_RUN1
        bne @p
@top:   lda #1                  ; arrivé : de face, bras levés
        sta _pv_front
        lda _pod_t
        and #16
        beq :+
        lda #POSE_JOY
        bne @p
:       lda #POSE_IDLE
@p:     sta _pv_pose
        jmp _spr_person_v

; projecteurs avant la sortie du vainqueur (pod_t < 176)
beams:  lda _pod_t
        cmp #128
        bcs @down
        cmp #64                 ; va-et-vient sur les tribunes
        bcc :+
        eor #127
:       sta GE_A
        asl a
        adc GE_A                ; 3 t (0 .. 189)
        sta GE_A
        clc
        adc #24
        ldy #8
        jsr spot
        lda #216
        sec
        sbc GE_A
        ldy #24
        jmp spot
@down:  sbc #128                ; (C = 1) k = 0 .. 47 : vers le tunnel
        asl a
        sta GE_A                ; 2 k
        asl a
        sta GE_B                ; 4 k
        clc
        adc #8
        tay
        lda GE_A
        adc #24
        jsr spot
        lda GE_B
        clc
        adc #24
        tay
        lda #216
        sec
        sbc GE_A
        ; (suite : spot)

; disque de lumière 16 x 16 : A = x, Y = y (4 sprites, palette 3 ; une
; tuile, retournée pour chaque quart)
spot:   sta GE_SX
        sty GE_SY
        lda #0
        sta GE_Q
@q:     lda GE_Q                ; quart q : x + 8 (q & 1), y + 8 (q >> 1)
        and #1
        asl a
        asl a
        asl a
        adc GE_SX
        jsr pusha
        lda GE_Q
        and #2
        asl a
        asl a
        clc
        adc GE_SY
        jsr pusha
        lda _trophy_tile
        jsr pusha
        ldx GE_Q
        lda sflip,x
        jsr _spr1
        inc GE_Q
        lda GE_Q
        cmp #4
        bne @q
        rts
sflip:  .byte $03, $43, $83, $C3

; sons et flashs selon pod_t
evt:    lda _pod_t+1
        bne @hi
        lda _pod_t
        cmp #1
        bne :+
        lda #0                  ; la fanfare se tait (comp_end_screen l'a lancée)
        jsr _music_play
        lda #4
        jmp _sfx_crowd
:       cmp #T_WALK
        bne :+
        lda #5
        jmp _sfx_crowd
:       bcc @fl
        bcs @flash
@hi:    lda _pod_t
        cmp #<T_UP
        bne :+
        lda #MUS_VICTORY
        jsr _music_play
        lda #7
        jmp _sfx_crowd
:       bcs @fl
@flash: lda _pod_t              ; flashs pendant la marche
        asl a
        asl a
        asl a
        adc _pod_t
        adc _pod_t              ; ~ 37 t
        cmp #6
        bcs @fl
        lda #2
        sta _fl_t
@fl:    lda _fl_t
        beq @r
        dec _fl_t
        ldx #$01
        lda _fl_t
        beq :+
        ldx #$30
:       stx _pal_buf
        lda #1
        sta _pal_dirty
@r:     rts
