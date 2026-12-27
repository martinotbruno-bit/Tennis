; Royal Martinot — (3.50) cérémonie du podium, premier plan : le vrai court
; de la compétition (lieu, surface, lumière et vue du dernier match), un
; podium à trois marches au milieu du court, entre le filet et la ligne de
; service du bas, et les premiers à la taille du match. (3.52) Ils entrent
; l'un après l'autre en courant (le 3e par la droite, puis le 2e et le
; vainqueur par la gauche), devant le podium, et sautent sur leur marche (en
; double : les deux vainqueurs ensemble, sur la marche du milieu, plus
; large), sous les applaudissements ; le vainqueur serre le poing
; puis lève les bras. Ensuite le gros plan (podium.c, joueurs agrandis) : au
; bout de 250 trames, ou sur A / START.
;
; Banque 23 (3.66 ; avant : fin de la banque 10, place rendue aux musiques) ;
; appelé par bank_call et far_call.
;
; Marches en sprites, palette 3 (rouge foncé, blanc, gris), dans des tuiles de
; sprites inutiles pendant ce plan : $0B à $0D (tête de l'arbitre de chaise,
; posée par load_court) pour la face et le chiffre 1, les 4 tuiles de la coupe
; (trophy_tile, prises par l'arbitre pendant le match) pour les chiffres 2 et
; 3, à cheval sur deux tuiles. (Pas $10 à $17 : jambes des joueurs de face.)
; Joueurs : spr_person_v, puis leur palette (0 à 2) reposée dans l'OAM. En
; perspective, spr_person projette lui-même la place à plat ; les marches sont
; projetées par _proj. État : début de zb_nt (tampon du zoom, libre ici).

.export _podw_build, _podw_tick
.import _cfg, _c_pl, _c_pl2, _c_dbl, _c_pod, _comp_podium, _load_court
.import _bank_call, _far_call, _pal_set_court, _venue_pal_f, _pal_set_player
.import _pal_buf, _vram_adr, _vram_put, _vram_fill, _txt_at, _ppu_on, _music_play
.import _spr_begin, _spr_end, _spr1, _spr_person_v, _proj, _view_x
.import _pv_x, _pv_y, _pv_c, _pv_front, _pv_pose, _pv_flip
.import _sfx_crowd, _oam_buf, _is_pal, _zb_nt, _trophy_tile
.import pusha, pushax
.importzp _persp, _proj_x, _proj_y, _pj_sg, _oam_i, _ppu_emph, _pal_dirty
.importzp _scroll_x, _scroll_y, _scroll_nt, tmp1, tmp2, tmp3, tmp4

PW_C   = _zb_nt+0       ; personnages (4)
PW_T   = _zb_nt+4       ; trames depuis le début
PW_K   = _zb_nt+5       ; boucles
PW_R   = _zb_nt+6
PW_O   = _zb_nt+7
PW_D   = _zb_nt+8       ; 0 simple, 4 double (indice des tables)
PW_G   = _zb_nt+9       ; tuile gauche du chiffre de chaque marche (2e, 1er, 3e)
PW_FACE = $0B

CFG_SURF = 14
CFG_COND = 15
CFG_ENV  = 18
COND_NIGHT  = 1
COND_SUNSET = 3
ENV_HALL    = 2
ENV_CASTLE  = 5
PW_Y   = 176            ; pied du podium (à plat)
PW_END = 250
MUS_VICTORY = 4
POSE_IDLE = 0
POSE_RUN1 = 1
POSE_JOY  = 6
POSE_FIST = 16

.segment "BANK23"              ; (3.66 : de la banque 10, pleine avec le Canon de Pachelbel)

; face ($0B), 1 ($0C, $0D), puis 2 et 3 (coupe) : chiffre à cheval sur deux
; tuiles ; plan 0 puis plan 1 ; gris = 1, foncé = 2, blanc = 3 (arête du haut)
pw_chr:
        .byte $FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF, $00,$00,$00,$00,$00,$00,$00,$00
        .byte $FF,$FF,$FE,$FC,$FE,$FE,$FC,$FF, $FF,$00,$01,$03,$01,$01,$03,$00
        .byte $FF,$FF,$FF,$FF,$FF,$FF,$7F,$FF, $FF,$00,$00,$00,$00,$00,$80,$00
        .byte $FF,$FF,$FC,$FF,$FC,$FD,$FC,$FF, $FF,$00,$03,$00,$03,$02,$03,$00
        .byte $FF,$FF,$7F,$7F,$7F,$FF,$7F,$FF, $FF,$00,$80,$80,$80,$00,$80,$00
        .byte $FF,$FF,$FC,$FF,$FE,$FF,$FC,$FF, $FF,$00,$03,$00,$01,$00,$03,$00
        .byte $FF,$FF,$7F,$7F,$7F,$7F,$7F,$FF, $FF,$00,$80,$80,$80,$80,$80,$00

; marches (2e, 1er, 3e) : x à plat, largeur (tuiles), rangées, chiffre ; simple puis double
st_x:   .byte 104, 120, 136, 0,   96, 112, 144, 0
st_w:   .byte 2, 2, 2, 0,         2, 4, 2, 0
st_n:   .byte 2, 3, 1
; joueurs (simple : 1er, 2e, 3e ; double : 1er, partenaire, 2e, 3e)
pl_x:   .byte 128, 112, 144, 0,   120, 136, 104, 152
pl_h:   .byte 24, 16, 8, 0,       24, 24, 16, 8
pl_p:   .byte 0, 1, 2, 0,         0, 1, 2, 2
; (3.52) entrée : arrivée au pied de la marche (début du saut ; 0 : personne),
; côté d'entrée (0 : gauche, 1 : droite), course à 2 px par trame
pl_a:   .byte 150, 100, 60, 0,    150, 150, 100, 60
pl_r:   .byte 0, 0, 1, 0,         0, 0, 0, 1
; course 24 px devant le pied du podium (8 sprites au plus par ligne : la
; rangée du bas des marches en compte déjà 8 en double), puis saut sur la
; marche en 16 trames : montée régulière de 24 + h px, plus cet arc
pw_jmp: .byte 0, 2, 5, 6, 8, 9, 10, 10, 11, 10, 10, 9, 8, 6, 5, 2, 0
pl_w:   .byte 1, 0, 0, 0,         1, 1, 0, 0
title:  .byte "REMISE DES PRIX", 0

; ---------------------------------------------------------------------------
_podw_build:
        lda #5                          ; classement (c_pod, comp.c)
        jsr pusha
        lda #<_comp_podium
        ldx #>_comp_podium
        jsr pushax
        lda #0
        tax
        jsr _far_call
        ; personnages : simple 1er, 2e, 3e ; double 1er, partenaire, 2e, 3e
        ldy #0
        sty PW_D
        lda _c_pl
        sta PW_C
        lda _c_dbl
        beq :+
        lda _c_pl2
        sta PW_C+1
        iny
        lda #4
        sta PW_D
:       ldx _c_pod+1
        lda _c_pl,x
        sta PW_C+1,y
        ldx _c_pod+2
        lda _c_pl,x
        sta PW_C+2,y
        lda #0
        sta PW_T
        sta _view_x
        sta _view_x+1
        sta _view_x+2
        sta _view_x+3
        ; le court du dernier match (vue gardée dans cfg)
        ldx #$20
        jsr _vram_adr
        lda #3
        jsr pusha
        lda #<_load_court
        ldx #>_load_court
        jsr _bank_call
        ; palettes : surface et lumière (crépuscule : celle du jour), lieu
        lda _cfg+CFG_COND
        cmp #COND_SUNSET
        bne :+
        lda #0
:       sta tmp4
        lda _cfg+CFG_SURF
        jsr pusha
        lda tmp4
        jsr pusha
        lda _cfg+CFG_ENV
        jsr _pal_set_court
        lda #30
        jsr pusha
        lda #<_venue_pal_f
        ldx #>_venue_pal_f
        jsr pushax
        lda tmp4
        ldx #0
        jsr _far_call
        lda #1                          ; accentuation, palettes (banque 1 : place ; 3.98)
        jsr pusha
        lda #<pw_emph
        ldx #>pw_emph
        jsr _bank_call
        lda #<($1000 + PW_FACE * 16)   ; face et 1
        ldx #>($1000 + PW_FACE * 16)
        jsr _vram_adr
        ldx #0
:       lda pw_chr,x
        jsr _vram_put
        inx
        cpx #48
        bne :-
        lda _trophy_tile               ; 2 et 3 : tuiles de la coupe
        sta PW_G
        lsr a
        lsr a
        lsr a
        lsr a
        ora #$10
        tax
        lda _trophy_tile
        asl a
        asl a
        asl a
        asl a
        jsr _vram_adr
        ldx #48
:       lda pw_chr,x
        jsr _vram_put
        inx
        cpx #112
        bne :-
        lda #PW_FACE+1
        sta PW_G+1
        lda PW_G
        clc
        adc #2
        sta PW_G+2
        ; zone du score : le titre (palette du texte)
        lda #0
        ldx #$20
        jsr _vram_adr
        lda #0
        jsr pusha
        lda #128
        ldx #0
        jsr _vram_fill
        lda #$C0
        ldx #$23
        jsr _vram_adr
        lda #$55
        jsr pusha
        lda #8
        ldx #0
        jsr _vram_fill
        lda #8
        jsr pusha
        lda #2                          ; (3.98 : rangée 2, la 1 est coupée sur mini NES)
        jsr pusha
        lda #<title
        ldx #>title
        jsr _txt_at
        lda #0
        sta _scroll_x
        sta _scroll_y
        sta _scroll_nt
        lda #1
        sta _pal_dirty
        jsr _ppu_on
        lda #MUS_VICTORY
        jmp _music_play

; ---------------------------------------------------------------------------
; u16 __fastcall__ podw_tick(u16 pad) : 1 quand le plan est fini
_podw_tick:
        sta tmp3                        ; (manette)
        ldx #0                          ; (3.61) pas de glissement au fondu des menus : le
        stx _scroll_y                   ; court resterait à glisser sous les marches (sprites)
        lda PW_T
        cmp #PW_END
        bcc :+
        jmp @end
:       inc PW_T
        lda PW_T
        cmp #21
        bcc :+
        lda tmp3
        and #$90                        ; A ou START
        beq :+
        jmp @end
:       lda PW_T
        cmp #30
        beq @cr
        cmp #70
        beq @cr
        cmp #110
        bne @draw
        lda #7
        .byte $2C
@cr:    lda #5
        jsr _sfx_crowd
@draw:  jsr _spr_begin
        ; joueurs (avant les marches dans l'OAM : devant elles)
        lda PW_D
        sta PW_K
@pl:    ldx PW_K
        lda #0
        sta _pv_x+1
        sta _pv_y+1
        sta _pv_flip
        sta _pj_sg
        lda #1
        sta _pv_front
        lda pl_a,x
        bne :+
        jmp @pn
:       sec
        sbc PW_T                        ; d = arrivée - t
        bcc @hop
        beq @hop
        asl a                           ; course : 2 d px du pied de la marche
        bcs @pj
        sta tmp1
        lda pl_r,x
        bne @rr
        lda pl_x,x
        sec
        sbc tmp1
        bcc @pj
        bcs @wx
@rr:    lda pl_x,x
        clc
        adc tmp1
        bcs @pj
@wx:    sta _pv_x
        lda #PW_Y + 24                  ; (devant le podium : pas sur les rangées de ses marches)
        sta _pv_y
        lda PW_T
        and #4
        lsr a
        lsr a
        adc #POSE_RUN1                  ; (de profil : sprp.s)
        bne @pc
@pj:    jmp @pn
@hop:   lda PW_T
        sec
        sbc pl_a,x
        cmp #16
        bcc :+
        lda #16
:       sta tmp2                        ; k (16 : posé)
        lda pl_h,x                      ; montée : 24 + h = 8 m
        lsr a
        lsr a
        lsr a
        adc #3
        sta tmp1                        ; m
        lda #0
        ldy tmp2
        beq @k0
:       clc
        adc tmp1
        dey
        bne :-
@k0:    lsr a                           ; m k / 2, plus l'arc du saut
        ldy tmp2
        adc pw_jmp,y
        sta tmp1
        lda #PW_Y + 24
        sec
        sbc tmp1
        sta _pv_y
        lda pl_x,x
        sta _pv_x
        lda #POSE_RUN1                  ; en l'air : jambes écartées
        cpy #16
        bcc @pc
        lda #POSE_IDLE
        ldy pl_w,x
        beq @pc
        lda PW_T
        cmp #180
        lda #POSE_IDLE
        bcc @pc
        lda PW_T
        and #16
        beq :+
        lda #POSE_JOY
        .byte $2C
:       lda #POSE_FIST
@pc:    sta tmp2
        txa
        and #3
        tay
        lda PW_C,y
        sta _pv_c
        lda tmp2
@ps:    sta _pv_pose
        lda _oam_i
        sta PW_O
        jsr _spr_person_v
        ldx PW_K                        ; palette du joueur dans l'OAM
        ldy PW_O
:       cpy _oam_i
        beq @pn
        lda _oam_buf+2,y
        and #$FC
        ora pl_p,x
        sta _oam_buf+2,y
        iny
        iny
        iny
        iny
        bne :-
@pn:    inc PW_K
        lda PW_K
        and #3
        beq :+
        jmp @pl
:
        ; marches : 2e, 1er, 3e
        lda #0
        sta PW_K
@st:    lda #0
        sta PW_R
@sr:    lda #0
        sta PW_O
@sc:    ; tuile : rangée du haut = dessus (et chiffre au milieu), sinon face
        ldx PW_K
        lda PW_R
        clc
        adc #1
        cmp st_n,x
        bne @fc
        lda PW_K
        ora PW_D
        tay
        lda st_w,y
        lsr a
        sec
        sbc #1                          ; colonne du chiffre (gauche) : w / 2 - 1
        sta tmp2
        lda PW_O
        sec
        sbc tmp2
        beq @dl
        cmp #1
        beq @dr
        lda #PW_FACE
        bne @tl
@fc:    lda #PW_FACE
        bne @tl
@dl:    lda PW_G,x
        bne @tl
@dr:    lda PW_G,x
        clc
        adc #1
@tl:    sta tmp2
        ; place à plat : x + 8 c + 4, PW_Y - 8 r - 4
        lda PW_K
        ora PW_D
        tay
        lda PW_O
        asl a
        asl a
        asl a
        adc st_x,y
        adc #4
        sta tmp1
        ; (3.63) seul le pied est projeté : les rangées s'empilent de 8 en 8
        ; à l'écran, sans fente entre les rangées
        ldx #PW_Y - 4
        lda _persp
        beq :+
        lda tmp1
        jsr _proj
        lda _proj_x
        sta tmp1
        ldx _proj_y
:       lda PW_R
        asl a
        asl a
        asl a
        clc
        adc #5
        sta tmp3
        txa
        sec
        sbc tmp3
        tax
        lda tmp1
        sec
        sbc #4
        jsr pusha
        txa
        jsr pusha
        lda tmp2
        jsr pusha
        lda #3
        jsr _spr1
        ; colonne suivante
        inc PW_O
        lda PW_K
        ora PW_D
        tay
        lda PW_O
        cmp st_w,y
        beq :+
        jmp @sc
:       inc PW_R
        ldx PW_K
        lda PW_R
        cmp st_n,x
        beq :+
        jmp @sr
:       inc PW_K
        lda PW_K
        cmp #3
        beq :+
        jmp @st
:
        jsr _spr_end
        lda #0
        tax
        rts
@end:   lda #0
        sta _persp                      ; (gros plan : à plat ; l'accentuation tombe avec ppu_off)
        lda #1
        ldx #0
        rts

.segment "RODATA1"               ; (3.98 : de la banque 27, place du coup de raquette dq.s)

pw_emph:
        ; accentuation : crépuscule et château de nuit rouges, nuit bleutée
        lda _is_pal
        beq :+
        lda #$40
        .byte $2C
:       lda #$20
        sta tmp1                        ; (rouge selon la norme)
        lda _cfg+CFG_COND
        cmp #COND_SUNSET
        beq @red
        ldx #0
        cmp #COND_NIGHT
        bne @emph
        lda _cfg+CFG_ENV
        cmp #ENV_HALL
        beq @emph
        ldx #$80
        cmp #ENV_CASTLE
        bne @emph
@red:   ldx tmp1
@emph:  stx _ppu_emph
        ; joueurs (palettes de sprites 0 à 2), marches (palette 3)
        ldx #0
:       stx PW_K
        txa
        jsr pusha
        ldx PW_K
        lda PW_C,x
        jsr _pal_set_player
        ldx PW_K
        inx
        cpx #3
        bne :-
        lda #$06
        sta _pal_buf+16+13
        lda #$30
        sta _pal_buf+16+14
        lda #$10
        sta _pal_buf+16+15
        rts
