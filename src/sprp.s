; Royal Martinot — affichage d'un personnage 16 x 24 (banque fixe, assembleur).
;
; Version assembleur de spr_person (ancienne version C dans gfx.c) : c'était
; la fonction la plus coûteuse de chaque trame (environ 570 cycles par
; personnage, passage des 7 arguments compris). Même comportement :
;  - rognage du coin haut-gauche (0..240, 0..216) ;
;  - tuiles selon le sexe, la vue (face/dos) et la pose ;
;  - course de profil selon le sens du déplacement, bruit de pas ;
;  - Margaux (personnage 16) : rangée de la tête remplacée par ses tuiles.

.segment "ZEROPAGE"      ; vue en perspective (voir _proj, en fin de fichier)
_persp:  .res 1         ; 1 : match en vue perspective
_proj_x: .res 1
_proj_y: .res 1
_proj_s: .res 1
pj_v:    .res 1
pj_vh:   .res 1
pj_v0:   .res 1
pj_sg:   .res 1          ; indice du joueur (spr_person)
pj_m:    .res 1
pj_lo:   .res 1
pj_hi:   .res 1
.segment "CODE"
.export _spr_person, _spr_person_v
.export _pv_x = px, _pv_y = py, _pv_c = pc, _pv_front = pfront, _pv_pose = ppose, _pv_flip = pflip, _pj_sg = pj_sg
.export _run_x, _run_y, _run_dir, _run_pose
.import _row1_ovr, _view_x, _swap_on, _rp_slow, _ms
MS_REPLAY = 5
.import _spr_meta, _oam_buf, _bank_call, pusha
.importzp _meta_x, _meta_y, _meta_tile, _meta_attr, _meta_t1, _meta_t2, _oam_i
.import _person_map_m, _person_map_f, _person_row, _prof_map, _char_female
.import _row_l, _row_r
.import _marg_map, _marg_mapr, _marg_prof_l, _marg_prof_r, _acc_prof, _acc_sup
.import _sfx_step
.import _ms_timer, _confetti_tile
.export _win_fx
.import incsp8
.importzp sp, tmp1, tmp2, tmp3, ptr1, ptr3, ptr4

POSE_RUN1 = 1
POSE_RUN2 = 2
POSE_LIFT = 64          ; drapeau : personnage relevé d'1 px (3.21 : pose sur 6 bits)
POSE_DOWN = 128         ; drapeau : personnage abaissé d'1 px
NPOSE     = 42
MARGAUX   = 16
NCHARS    = 17

; positions et état de course par personnage (RAM de cartouche)
.segment "WBSS"
_run_x:    .res NCHARS * 2
_run_y:    .res NCHARS * 2
_run_dir:  .res NCHARS
_run_pose: .res NCHARS

.segment "WBSS"         ; RAM de cartouche (la RAM interne est pleine)
px:     .res 2
py:     .res 2
pc:     .res 1
pfront: .res 1
ppose:  .res 1
pflip:  .res 1
ppal:   .res 1
pv_mode: .res 1         ; 1 : appel par spr_person_v
ptile:  .res 1
pt1:    .res 1
pt2:    .res 1
plift:  .res 1
pdx:    .res 2
pdy:    .res 2

.segment "RODATA"
; image de course de profil par pose (décalage dans prof_map), $FF : pas une
; pose de course. Ordre de la course : 1, 3 (passage), 2, 4 (passage).
; (3.19) $FE : frappe dont le haut du corps ne dépend pas des jambes (coup
; droit armé, accompagnement, revers armé, impact, volée, revers à deux mains,
; revers coupé) : si le joueur se déplace, jambes de la course (rangée du bas
; de la pose 26, le pas après le service : jambes de course sans raquette).
; Aucune tuile de plus.
runfr:  .byte $FF, 0, 3, $FE, $FE, $FF, $FF, $FF, $FE, $FF, $FF
        .byte $FF, $FE, $FE, $FF, $FF, $FF, $FF, $FF, 6, 9, $FF
        .byte $FE, $FE, $FE, $FE, $FF          ; 22-26 : revers
        .byte $FF, $FF, $FF, $FF, $FF          ; 27-31 (3.40 : la 31, bras levés debout)
        .byte $FF, $FF, $FF, $FF               ; 32-35 (3.21) : smash jambes écartées, course de victoire
        .byte $FF, $FF, $FF, $FF               ; 36 (3.22) glissade ; 37, 38 (3.25) « Allez ! », main sur la tête ; 39 glissade vers la droite
        .byte $FE, $FF                         ; 40, 41 (3.29) revers à une main, balle lointaine à gauche (sans miroir)
        .byte $FF                              ; 42 (3.40) assise (POSE_SIT)
POSE_SIT  = 42                                 ; (3.40 : hors de la table des rangées ; la 31 est les bras levés)
POSE_DIVE = 21
POSE_SUPINE = 30
.import cu_find_c, _dive_have
.importzp _cu_map                              ; (3.90 : profil d'un joueur créé, gfx_a.s)
PROF_SIT  = 12                                 ; image 4 de prof_map : assis de profil

.segment "CODE"

; void __fastcall__ spr_person(s16 x, s16 y, u8 c, u8 front, u8 pose, u8 flip, u8 pal)
; pile : (sp)+0 flip, +1 pose, +2 front, +3 c, +4/5 y, +6/7 x ; pal dans A
; void spr_person_v(void) : même chose, paramètres déjà posés par l'appelant
; (pv_x, pv_y, pv_c, pv_front, pv_pose, pv_flip, pj_sg) : évite 8 octets
; poussés puis relus sur la pile C pour chaque joueur, à chaque trame
; (match_draw)
; (3.22) rangées map[y], map[y + 1], map[y + 2] -> tuiles de gauche (ptile,
; pt1, pt2) et de droite (ptr3, ptr3 + 1, ptr4) ; X détruit
.macro ROWS3 map
    ldx map,y
    lda _row_r,x
    sta ptr3
    lda _row_l,x
    sta ptile
    ldx map+1,y
    lda _row_r,x
    sta ptr3+1
    lda _row_l,x
    sta pt1
    ldx map+2,y
    lda _row_r,x
    sta ptr4
    lda _row_l,x
    sta pt2
.endmacro
; (3.25) profil (course, assis) : prof_map, en sous-programme (deux appels,
; cas plus rares : place de la banque fixe)
rows_prof:
    ROWS3 _prof_map
    rts
; (3.91) tête de Margaux (appelé par spr_person, après ses 6 sprites)
.segment "BANK19"
marg_put:
    lda _oam_i
    sec
    sbc #24
    tax                     ; première entrée OAM de ce personnage
    lda ppose
    cmp #POSE_SIT           ; assise : de profil
    beq @mprof
    ldy pc
    lda _run_dir,y
    and #$03
    beq @mhead
    ldy ppose
    lda runfr,y
    bpl @mprof
@mhead:
    lda ppose               ; marg_map[face * NPOSE + pose]
    ldy pfront
    beq :+
    clc
    adc #NPOSE
:   tay
    lda _marg_map,y
    beq @mdone               ; (3.90) tête vide (plongeon, allongée) : rangée telle quelle
    sta tmp1
    lda _marg_mapr,y
    sta tmp2
    jmp @mput
@mprof:
    lda _marg_prof_l
    sta tmp1
    lda _marg_prof_r
    sta tmp2
@mput:
    ; en miroir, les deux tuiles s'échangent ; le 2e sprite est 4 octets plus
    ; loin, l'index reboucle sur 256 (rotation des sprites)
    lda pflip
    beq @mnf
    lda tmp1
    ldy tmp2
    sty tmp1
    sta tmp2
@mnf:
    lda tmp1
    sta _oam_buf+1,x
    inx
    inx
    inx
    inx
    lda tmp2
    sta _oam_buf+1,x
@mdone:
    rts

; (3.90) accessoire d'un joueur créé, en banque 19 (appelé par spr_person,
; profil dans ptr1) : un sprite de plus sur la tête, avant les 6 du
; personnage (donc par-dessus, et oam_i - 24 désigne toujours le personnage).
; De face, de dos ; de profil (course, assis) ; au plongeon (tête de l'étape
; affichée, dive_tick) ; allongé (jeu F). Tuiles : gen_assets.py.
.segment "BANK19"
; de face / de dos : [accessoire * 4 + joueuse * 2 + de face] ; 1 casquette,
; 2 lunettes (de face), 3 bandeau (joueuse, de face) ; 0 rien
acc_tile:
    .byte 0, 0, 0, 0, $EF, $FA, $EF, $FA, 0, $FD, 0, $FD, 0, 0, 0, $FE   ; (3.94c : casquette de dos, $EF)
; de profil, allongé : acc_prof, acc_sup (gen_assets.py, banque 19)
; plongeon : coin de la tête de l'étape (envol, vol, réception, appui ; 4 :
; plongeon d'origine) moins 1 en x (tête de profil : ancre x 4 pour x 5)
dv_x:   .byte 8, 9, 9, 8, 6
dv_y:   .byte 4, 14, 18, 5, 16
acc_put:
    ldy #8
    lda (ptr1),y
    and #$0E                ; accessoire * 4 + joueuse * 2
    sta tmp2
    lda ppose
    cmp #POSE_SUPINE
    beq @sup
    cmp #POSE_DIVE
    beq @dive
    cmp #POSE_SIT
    beq @prof
    ldx pc
    lda _run_dir,x
    and #$03
    beq @front
    ldy ppose
    lda runfr,y
    bpl @prof
@front:
    lda tmp2
    ora pfront
    tay
    lda acc_tile,y
    ldx #4
    ldy #0
    beq @put                ; (toujours)
@sup:
    lda tmp2
    lsr a
    lsr a
    tay
    lda _acc_sup,y
    ldx #0
    ldy #12
    bne @put                ; (toujours)
@dive:
    ldx pfront              ; jeu affiché : A de dos, B de face
    lda _dive_have,x
    and #$7F
    lsr a
    cmp #5
    bcs @front              ; (4.00 : 5 et 6, coup entre les jambes : tête debout, comme de face / de dos)
    tax
    lda dv_y,x
    pha
    lda dv_x,x
    tax
    pla
    tay
    jmp @pt
@prof:
    ldx #4
    ldy #0
@pt:
    lda tmp2
    lsr a
    sty tmp3
    tay
    lda _acc_prof,y
    ldy tmp3
@put:
    sta tmp1
    sty tmp3                ; décalage vertical
    lda tmp1                ; (tuile 0 : rien)
    beq @no
    lda pflip               ; miroir : ancre 8 - x, sprite retourné
    beq :+
    txa
    eor #$FF
    clc
    adc #9
    tax
:   txa
    clc
    adc _meta_x
    bcs @no                 ; (hors de l'écran à droite)
    pha
    ldx _oam_i
    sta _oam_buf+3,x
    pla
    lda _meta_y
    clc
    adc tmp3
    bcs @no2
    sec
    sbc #1                  ; (le PPU affiche les sprites une ligne plus bas)
    sta _oam_buf,x
    lda tmp1
    sta _oam_buf+1,x
    lda pflip
    beq :+
    lda #$40
:   ora ppal
    sta _oam_buf+2,x
    txa
    clc
    adc #4
    sta _oam_i
@no:
    rts
@no2:
    rts
.segment "CODE"
; u8 __fastcall__ row_tile(u16 a) : tuile de la rangée a & 255, côté a >> 8
; (0 gauche, 1 droite) ; pour le podium (banque 8)
.export _row_tile
_row_tile:
    tay
    txa
    bne :+
    lda _row_l,y
    ldx #0
    rts
:   lda _row_r,y
    ldx #0
    rts

_spr_person_v:
    lda #1
    sta pv_mode
    lda pj_sg
    and #1
    sta ppal
    ldx pj_sg
    lda pfront
    eor _view_x,x
    sta pfront
    jmp spr_person_common

_spr_person:
    sta pj_sg               ; indice du joueur (0..3) : position projetée gardée
    and #1                  ; pour son ombre (match_fx) ; palette = indice & 1
    sta ppal
    ldy #0
    lda (sp),y
    sta pflip
    iny
    lda (sp),y
    sta ppose
    iny
    lda (sp),y
    ldx pj_sg               ; séquences : vue inversée (de dos quand le
    eor _view_x,x           ; joueur s'éloigne, de face quand il vient)
    sta pfront
    iny
    lda (sp),y
    sta pc
    iny
    lda (sp),y
    sta py
    iny
    lda (sp),y
    sta py+1
    iny
    lda (sp),y
    sta px
    iny
    lda (sp),y
    sta px+1

spr_person_common:
    ; vue en perspective : position projetée (x, y à plat bornés à 0..255)
    lda _persp
    beq @flat
    ldy #255
    lda px+1
    bmi @x0
    beq :+
    sty px
    bne :+
@x0:
    lda #0
    sta px
:   lda py+1
    bmi @y0
    beq :+
    sty py
    bne :+
@y0:
    lda #0
    sta py
:   ldx py
    lda px
    jsr _proj
    lda pj_sg
    and #3
    tax
    lda _proj_x
    sta px
    sta _psh_x,x
    lda _proj_y
    sta py
    sta _psh_y,x
    lda #0
    sta px+1
    sta py+1
@flat:

    ; drapeaux POSE_LIFT / POSE_DOWN : 1 px plus haut (rebond, foulée) ou
    ; plus bas (genoux fléchis) ; la position mémorisée pour la course reste
    ; celle du sol
    lda ppose
    and #POSE_LIFT | POSE_DOWN
    sta plift
    eor ppose
    sta ppose
    ; coin gauche = x - 8, borné à 0..240
    sec
    lda px
    sbc #8
    tax
    lda px+1
    sbc #0
    bmi @l0
    bne @l240
    cpx #241
    bcc @lok
@l240:
    ldx #240
    bne @lok
@l0:
    ldx #0
@lok:
    stx _meta_x
    ; haut = y - 24, borné à 0..216
    sec
    lda py
    sbc #24
    tax
    lda py+1
    sbc #0
    bmi @t0
    bne @t216
    cpx #217
    bcc @tok
@t216:
    ldx #216
    bne @tok
@t0:
    ldx #0
@tok:
    lda plift
    beq @ty
    and #POSE_LIFT
    beq @tdn
    txa
    beq @ty
    dex
    jmp @ty
@tdn:
    cpx #216
    bcs @ty
    inx
@ty:
    stx _meta_y

    ; tuiles : person_map_(m|f)[person_row[face] + pose * 3 + rangée]
    ldx pfront
    lda ppose
    asl a
    clc
    adc ppose
    adc _person_row,x
    tay
    ldx pc
    lda _char_female,x
    bne @fem
    ROWS3 _person_map_m     ; (3.22) rangées -> tuiles (gauche, droite)
    jmp @tiles
@fem:
    ROWS3 _person_map_f
@tiles:
    ; assis (changement de côté) : de profil, tourné selon le miroir donné
    lda ppose
    cmp #POSE_SIT
    bne @nsit
    ldx pc
    lda #PROF_SIT
    ldy _char_female,x
    beq :+
    lda #PROF_SIT + 15
:   tay
    jsr rows_prof
    jmp @store
@nsit:
    ; joueur vu de dos dans un geste où un bras passe devant le buste : buste
    ; « bras caché », chargé à la volée (row1_ovr, slot_tick dans cer.c)
    lda pj_sg
    and #3
    tax
    lda _row1_ovr,x
    beq :+
    sta pt1
    clc
    adc #1
    sta ptr3+1              ; (cases voisines)
:

    ; (3.21) compteur de course du personnage (bits 4-7 de run_dir ; bits
    ; 0-1 : direction de profil) : + distance parcourue depuis l'image
    ; précédente (1 à 3 px), - 1/8 ; immobile, - 1. Il vaut environ la
    ; distance parcourue sur les 8 dernières images (8 en courant à 1 px par
    ; image, autant en double où l'ordinateur bouge de 2 px une trame sur
    ; deux ; un pas d'ajustement isolé ne le monte presque pas). Au ralenti,
    ; chaque image est montrée deux fois : compté à la première seulement.
    lda _ms
    cmp #MS_REPLAY
    bne :+
    lda _rp_slow
    bne @mdone
:   lda pc
    asl a
    tay
    lda px
    sec
    sbc _run_x,y
    bpl :+
    eor #$FF
    clc
    adc #1
:   sta pdx
    lda py
    sec
    sbc _run_y,y
    bpl :+
    eor #$FF
    clc
    adc #1
:   clc
    adc pdx
    cmp #4
    bcc :+
    lda #3
:   sta pdx                 ; d = |dx| + |dy|, 3 au plus
    ldx pc
    lda _run_dir,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta pdy                 ; m
    lda pdx
    bne @mmv
    lda pdy                 ; immobile : m - 1
    beq @mput
    dec pdy
    jmp @mput
@mmv:
    lda pdy                 ; m - m/8 + d, 15 au plus
    lsr a
    lsr a
    lsr a
    eor #$FF
    sec
    adc pdy
    clc
    adc pdx
    cmp #16
    bcc :+
    lda #15
:   sta pdy
@mput:
    lda pdy
    asl a
    asl a
    asl a
    asl a
    sta pdx
    lda _run_dir,x
    and #$0F
    ora pdx
    sta _run_dir,x
@mdone:

    ; course : de profil si le déplacement est surtout latéral
    ldy ppose
    lda runfr,y
    bpl @run
    cmp #$FE
    beq @hit
    ldx pc
    lda _run_dir,x
    and #$F0                ; (direction de profil effacée, compteur gardé)
    sta _run_dir,x
    jmp @store
    ; (3.19, 3.21) frappe en course : jambes de la course (rangée du bas de la
    ; pose 26) si le joueur a vraiment couru avant de frapper (compteur >= 10 :
    ; mesuré, environ 4 frappes sur 10 en simple, 3 sur 10 en double) ;
    ; arrivé à sa place, jambes écartées. Seulement quand le jeu des revers est chargé (la rangée de la
    ; pose 26 en fait partie).
@hit:
    ; le choix est fait au début du geste (pose d'avant hors des frappes) et
    ; gardé (bit 2 de run_dir) jusqu'à sa fin : pas de changement de jambes
    ; au milieu d'une frappe
    ldx pc
    ldy _run_pose,x
    lda runfr,y
    cmp #$FE
    beq @hkeep
    lda _run_dir,x
    and #$F0
    cmp #$A0
    bcc :+
    ora #$04                ; course : jambes de la course pour tout le geste
:   sta _run_dir,x
@hkeep:
    lda _run_dir,x
    and #$04
    beq @hend
    lda _swap_on
    cmp #2
    bne @hend
    ldx pfront
    lda _person_row,x
    clc
    adc #26 * 3 + 2         ; rangée du bas de la pose 26
    tay
    ldx pc
    lda _char_female,x
    bne :+
    lda _person_map_m,y
    jmp :++
:   lda _person_map_f,y
:   tay                     ; (3.22) rangée -> tuiles
    lda _row_l,y
    sta pt2
    lda _row_r,y
    sta ptr4
@hend:
    jmp @store
@run:
    lda pc
    asl a
    tay
    sec
    lda px
    sbc _run_x,y
    sta pdx
    lda px+1
    sbc _run_x+1,y
    sta pdx+1
    sec
    lda py
    sbc _run_y,y
    sta pdy
    lda py+1
    sbc _run_y+1,y
    sta pdy+1
    lda pdx
    ora pdx+1
    ora pdy
    ora pdy+1
    beq @nomove
    lda pdx+1
    sta tmp3                ; signe de dx
    bpl @dxpos
    sec
    lda #0
    sbc pdx
    sta pdx
    lda #0
    sbc pdx+1
    sta pdx+1
@dxpos:
    lda pdy+1
    bpl @dypos
    sec
    lda #0
    sbc pdy
    sta pdy
    lda #0
    sbc pdy+1
    sta pdy+1
@dypos:
    ; |dx| >= |dy| ?
    lda pdx
    cmp pdy
    lda pdx+1
    sbc pdy+1
    bcc @vert
    lda #1                  ; vers la droite
    ldx tmp3
    bpl @setdir
    lda #2                  ; vers la gauche
    bne @setdir
@vert:
    lda #0
@setdir:
    ldx pc
    sta tmp3
    lda _run_dir,x
    and #$F0                ; (compteur de course gardé)
    ora tmp3
    sta _run_dir,x
@nomove:
    ldx pc
    lda _run_dir,x
    and #$03
    beq @nodir
    ; profil : prof_map[(femme ? 15 : 0) + image * 3 + rangée]
    ldy ppose
    lda runfr,y
    ldy _char_female,x
    beq @pa
    clc
    adc #15
@pa:
    tay
    jsr rows_prof
    ldx pc
    ldy #0
    lda _run_dir,x
    and #$03
    cmp #2
    bne @pf
    iny
@pf:
    sty pflip
@nodir:
    ; bruit de pas discret à chaque appui (début des foulées A et B)
    lda ppose
    cmp #POSE_RUN1
    beq @step
    cmp #POSE_RUN2
    bne @store
@step:
    ldx pc
    cmp _run_pose,x
    beq @store
    lda ptr3                ; (3.22 : tuiles de droite gardées pendant le son)
    pha
    lda ptr3+1
    pha
    lda ptr4
    pha
    jsr _sfx_step
    pla
    sta ptr4
    pla
    sta ptr3+1
    pla
    sta ptr3

@store:
    lda pc
    asl a
    tay
    lda px
    sta _run_x,y
    lda px+1
    sta _run_x+1,y
    lda py
    sta _run_y,y
    lda py+1
    sta _run_y+1,y
    ldx pc
    lda ppose
    sta _run_pose,x
    lda _oam_i              ; (4.00) premier sprite du joueur (accessoire compris), pour le bandeau du haut
    pha
    ; (3.90) accessoire d'un joueur créé (casquette, lunettes, bandeau) :
    ; acc_put (banque 19, place de la banque fixe), seulement pour un profil
    lda _cu_map             ; (aucun joueur créé : rien à chercher, cas courant)
    ora _cu_map+1
    ora _cu_map+2
    ora _cu_map+3
    beq @nacc
    lda pc
    jsr cu_find_c           ; AX : profil, 0 si personnage ordinaire
    cpx #0
    beq @nacc
    sta ptr1
    stx ptr1+1
    lda #19                 ; (BANK_CAR)
    jsr pusha
    lda #<acc_put
    ldx #>acc_put
    jsr _bank_call
@nacc:
    lda ptile
    sta _meta_tile
    lda pt1
    sta _meta_t1
    lda pt2
    sta _meta_t2
    lda ppal
    ldy pflip
    beq @na
    ora #$40
@na:
    sta _meta_attr
    jsr _spr_meta

    ; Margaux : tuiles de sa tête (cheveux longs, blonds et bouclés) ;
    ; (3.91) marg_put, en banque 19 avec ses tables
    lda pc
    cmp #MARGAUX
    bne @done
    lda #19
    jsr pusha
    lda #<marg_put
    ldx #>marg_put
    jsr _bank_call
@done:
    ; tête dans le bandeau du haut (lignes 0 à 31 : score et annonces) : ses
    ; sprites passent derrière le texte du bandeau, qui reste lisible ; la
    ; tête reste visible entre les lettres (fond du bandeau transparent). Cas
    ; du joueur du haut au service. (4.00) Chaque sprite du joueur tout entier
    ; dans le bandeau (haut à la ligne 23 au plus), et lui seul : avant, les 2
    ; sprites 24 octets avant la fin, qui n'étaient pas toujours la tête ; le
    ; torse passait alors derrière le court et le short en prenait la couleur.
    pla
    tax
    lda _meta_y             ; (haut du joueur loin sous le bandeau : aucun sprite
    cmp #48                 ; ne peut y entrer, accessoire compris ; temps de calcul du double)
    bcs @end
@hb:
    cpx _oam_i
    bcs @end
    lda _oam_buf,x
    cmp #24
    bcs @hn
    lda _oam_buf+2,x
    ora #$20
    sta _oam_buf+2,x
@hn:
    inx
    inx
    inx
    inx
    bne @hb
@end:
    lda pv_mode
    beq :+
    lda #0
    sta pv_mode
    rts                     ; (spr_person_v : rien sur la pile)
:   jmp incsp8              ; 8 octets d'arguments sur la pile (x, y : 2 octets chacun ; c, front, pose, flip : 1)

; ---------------------------------------------------------------------------
; void win_fx(void) : fête de victoire. Pendant « JEU, SET ET MATCH ! »
; (ms_timer de 160 à 0), 10 sprites tombent en se balançant (3.98 : à la même
; vitesse, régulièrement espacés : au plus un par ligne ; avant, à 3 vitesses) :
; 5 confettis et 5 étoiles (tuile de la frappe parfaite) blanches ou jaunes.
; En assembleur : la version C débordait de la trame en double.
.segment "WBSS"
wf_y:   .res 10

.segment "RODATA"
wf_x:    .byte 24, 56, 88, 120, 152, 184, 216, 40, 136, 200
                                                 ; (3.98) même vitesse (2 lignes par image), espacés de 18 lignes ou plus :
wf_y0:   .byte 32, 50, 68, 86, 104, 122, 140, 158, 176, 194   ; jamais deux sur une ligne (plus de 8 sprites par ligne)
wf_tile: .byte 0, 3, 0, 3, 0, 3, 0, 3, 0, 3      ; 0 = tuile des confettis
wf_pal:  .byte 0, 2, 2, 3, 0, 2, 2, 3, 0, 2      ; étoiles blanches (2) et jaunes (3)
wf_sway: .byte 0, 1, 2, 3, 3, 2, 1, 0, 0, 1, 2, 3, 3, 2, 1, 0, 0   ; phase (0..7) + index (0..9)

.segment "CODE"
_win_fx:
    lda #160
    sec
    sbc _ms_timer
    lsr a
    lsr a
    lsr a
    and #7
    sta tmp1                ; phase du balancement
    lda _ms_timer
    cmp #159
    bcc @run
    ldy #9                  ; début de la fête : positions de départ
@init:
    lda wf_y0,y
    sta wf_y,y
    dey
    bpl @init
@run:
    ldx _oam_i
    ldy #9
@loop:
    lda wf_y,y              ; chute, puis retour en haut sous le bandeau
    clc
    adc #2                  ; (vitesse commune ; 4.00 : plus de table)
    cmp #216
    bcc @yok
    sbc #184
@yok:
    sta wf_y,y
    sec
    sbc #1                  ; le PPU affiche les sprites une ligne plus bas
    sta _oam_buf,x
    lda wf_tile,y
    bne @tile
    lda _confetti_tile
@tile:
    sta _oam_buf+1,x
    lda wf_pal,y
    sta _oam_buf+2,x
    sty tmp2
    tya
    clc
    adc tmp1
    tay
    lda wf_sway,y
    ldy tmp2
    clc
    adc wf_x,y
    sta _oam_buf+3,x
    inx                     ; l'index reboucle sur 256 (rotation des sprites)
    inx
    inx
    inx
    dey
    bpl @loop
    stx _oam_i
    rts

; ---------------------------------------------------------------------------
; Lecteur de musique, appelé par la NMI à chaque trame (la musique avance même
; pendant la construction d'un écran). 4 voix, copiées en RAM de cartouche par
; music_play : mélodie (carré 2), basse (triangle), harmonie (carré 1, laissé
; aux bruitages pendant p1_hold trames), percussions (bruit, laissé aux
; bruitages tant que noise_hold). Une voix : paires (note, durée) ; $FE
; silence, $FF fin (boucle si music_loop).
; ---------------------------------------------------------------------------
.export _audio_tick
.export _trk_ptr, _trk_start, _trk_timer
.export _mel_ptr, _bass_ptr, _mel_start, _bass_start, _mel_timer, _bass_timer
.export _music_loop, _mel_duty, _harm_duty, _p1_hold, _canon3, _cn_hi, _cn_v
.import _noise_hold, _music_cur, _note_period, _audio_lock

.segment "WBSS"
_trk_ptr:                   ; pointeurs des 4 voix (mélodie, basse, harmonie, percussions)
_mel_ptr:   .res 2
_bass_ptr:  .res 2
            .res 4
_trk_start:
_mel_start: .res 2
_bass_start: .res 2
            .res 4
_trk_timer:                 ; trames restantes de la note en cours (pas de 2)
_mel_timer: .res 2
_bass_timer: .res 2
            .res 4
_music_loop: .res 1
_mel_duty:  .res 1
_harm_duty: .res 1
_p1_hold:   .res 1          ; carré 1 réservé à un bruitage pendant n trames
anote:      .res 1
atrk:       .res 1

.segment "BSS"
; (3.66) Canon de Pachelbel du générique de fin : le carré 1 joue le 2e violon
; (voix 4) à chaque trame, $4003 réécrit seulement s'il change ; un 3e violon
; en arpège rapide sur le carré 1 (voix 6) a été essayé puis retiré (le son
; vibrait) : musbank.s ne lance pas la voix 6, dont les notes restent notées
_canon3:    .res 1          ; 1 : canon à trois violons (musbank.s, music_stop)
_cn_v:
cn_v:       .res 3          ; notes du 2e violon (+0) et du 3e (+2)
_cn_hi:
cn_hi:      .res 1          ; dernier octet écrit en $4003 ($FF : à réécrire)

.segment "ZEROPAGE"
aptr:   .res 2

.segment "RODATA"
; percussions : $400C (volume constant, durée), $400E (période), $400F (durée)
drum_c: .byte $16, $15, $13         ; grosse caisse, caisse claire, charleston
drum_e: .byte $0D, $06, $01
drum_f: .byte $28, $48, $18

.segment "CODE"
_audio_tick:
    lda _noise_hold
    beq :+
    dec _noise_hold
:   lda _p1_hold
    beq :+
    dec _p1_hold
:   lda _audio_lock
    bne @rts0
    lda _trk_ptr+1          ; (3.67) aucune voix (en match) : rien à faire
    ora _trk_ptr+3
    ora _trk_ptr+5
    ora _trk_ptr+7
    beq @rts0
    ldx #0
@trk:
    lda _trk_ptr+1,x        ; pointeur nul : voix absente (données hors page 0)
    beq @next
    dec _trk_timer,x
    bne @next
    lda _trk_ptr,x
    sta aptr
    lda _trk_ptr+1,x
    sta aptr+1
    ldy #0
    lda (aptr),y
    cmp #$FF
    bne @play
    lda _music_loop
    beq @stop
    lda _trk_start,x
    sta aptr
    lda _trk_start+1,x
    sta aptr+1
    lda (aptr),y
@play:
    sta anote
    iny
    lda (aptr),y
    sta _trk_timer,x
    clc
    lda aptr
    adc #2
    sta _trk_ptr,x
    lda aptr+1
    adc #0
    sta _trk_ptr+1,x
    stx atrk
    jsr @out
    ldx atrk
@next:
    inx
    inx
    cpx #8
    bne @trk
    lda _canon3             ; (3.66) 2e violon du canon sur le carré 1, à
    beq @rts0               ; chaque trame (volume changé par canon_dyn)
    lda _p1_hold
    beq :+
    lda #$FF                ; bruitage : $4003 à réécrire ensuite
    sta cn_hi
@rts0:
    rts
:   lda cn_v
    sta anote
    jmp @harm2
@stop:
    lda #0
    sta _trk_ptr,x
    sta _trk_ptr+1,x
    lda #$FE                ; fin : silence sur la voix
    sta anote
    stx atrk
    txa
    bne :+
    lda #0                  ; fin de la mélodie : morceau terminé
    sta _music_cur
:   jsr @out
    ldx atrk
    jmp @next

; sortie de la note anote sur le canal de la voix X (0, 2, 4, 6)
@out:
    cpx #4                  ; (3.66) canon : 2e et 3e violons notés, joués
    bcc @out1               ; en fin de trame (arpège)
    ldy _canon3
    beq @out1
    lda anote
    sta cn_v-4,x
    rts
@out1:
    cpx #2
    beq @bass
    bcc @mel
    cpx #4
    beq @harm
    ; percussions
    lda _noise_hold
    bne @rts
    ldy anote
    cpy #3
    bcs @rts
    lda drum_c,y
    sta $400C
    lda drum_e,y
    sta $400E
    lda drum_f,y
    sta $400F
@rts:
    rts
@mel:
    lda anote
    cmp #$FE
    bne :+
    lda #$30
    sta $4004
    rts
:   asl a
    tay
    lda _mel_duty
    sta $4004
    lda #$08                ; balayage inactif sans couper les notes graves
    sta $4005
    lda _note_period,y
    sta $4006
    lda _note_period+1,y
    ora #$08
    sta $4007
    rts
@bass:
    lda anote
    cmp #$FE
    bne :+
    lda #$80
    sta $4008
    rts
:   asl a
    tay
    lda #$FF
    sta $4008
    lda _note_period,y
    sta $400A
    lda _note_period+1,y
    ora #$08
    sta $400B
    rts
@harm:
    lda _p1_hold            ; un bruitage occupe le carré 1
    bne @rts
    lda #$FF                ; $4003 à réécrire (canon)
    sta cn_hi
@harm2:
    lda anote
    cmp #$FE
    bne :+
    lda #$30
    sta $4000
    rts
:   asl a
    tay
    lda _harm_duty
    sta $4000
    lda #$08
    sta $4001
    lda _note_period,y
    sta $4002
    lda _note_period+1,y
    ora #$08
    cmp cn_hi               ; (3.66) inchangé : pas de réécriture (clic)
    beq :+
    sta $4003
    ldy _canon3
    beq :+
    sta cn_hi
:   rts

; ---------------------------------------------------------------------------
; void __fastcall__ spr_ball(u8 x, s16 sy, u8 shy, u8 zpx) : balle et ombre.
; (x, sy) = position affichée de la balle, shy = ombre au sol, zpx = hauteur.
;  - la balle grossit avec la hauteur : 4 px, 5 px dès 20 px de haut, 6 px
;    dès 40 px (vrais lobs), et ne rapetisse que sous 16 et 34 px ; en
;    perspective, plus petite au fond qu'au premier plan (3.80) ; son ombre
;    rétrécit (grande sous 12 px, moyenne, petite dès 40 px) ;
;  - la couture blanche tourne selon l'effet : lifté vers l'avant, coupé et
;    amortie vers l'arrière (plus vite pour l'amortie), à plat immobile ;
;  - au rebond, la balle est écrasée pendant 3 trames ;
;  - dans le camp du haut, à hauteur du filet, la balle est vue à travers
;    les mailles (dessin en damier) ;
;  - palette des effets (3) : couleur de la balle selon le court.
; pile : (sp)+0 shy, +1/+2 sy, +3 x ; zpx dans A
; ---------------------------------------------------------------------------
.export _spr_ball
.import _ball_base, _bspin, _bvy
.import incsp4

SPIN_TOP   = 1
SPIN_SLICE = 2
SPIN_DROP  = 3
NET_Y      = 132

.segment "WBSS"
bz_px:  .res 1
bshy:   .res 1
bsy:    .res 2
bxx:    .res 1
brot:   .res 1          ; position de la couture (0..3)
brot_t: .res 1          ; trames avant le prochain quart de tour
blast:  .res 1          ; hauteur à la trame précédente
bsq:    .res 1          ; trames de balle écrasée restantes
btile:  .res 1
bsz:    .res 1          ; (3.80) taille à la trame précédente (0, 4, 17)
bhv:    .res 1          ; hauteur vue (perspective)
bh4:    .res 1

.segment "CODE"
_spr_ball:
    sta bz_px
    ldy #0
    lda (sp),y
    sta bshy
    iny
    lda (sp),y
    sta bsy
    iny
    lda (sp),y
    sta bsy+1
    iny
    lda (sp),y
    sta bxx

    ; rotation de la couture
    dec brot_t
    bpl @norot
    lda _bspin
    beq @norot0             ; à plat : immobile
    ldx #2                  ; un quart de tour toutes les 3 trames
    cmp #SPIN_DROP
    bne :+
    ldx #1                  ; amortie : toutes les 2 trames
:   stx brot_t
    ; sens : +1 (la couture descend) pour un lifté qui descend l'écran ;
    ; inversé si la balle monte l'écran, inversé pour le coupé et l'amortie
    ldx #1
    cmp #SPIN_TOP
    beq :+
    ldx #$FF
:   lda _bvy+1
    bpl :+
    txa
    eor #$FF
    clc
    adc #1
    tax
:   txa
    clc
    adc brot
    and #3
    sta brot
    jmp @norot
@norot0:
    lda #2
    sta brot_t
@norot:
    ; rebond : la balle touche le sol après avoir été en l'air
    lda bz_px
    cmp #2
    bcs @air
    lda blast
    cmp #2
    bcc @air
    ldx #3                  ; (3.47) écrasée 3 trames ; le lift rebondit
    lda _bspin              ; vite (2), le slice fuse à ras du sol (6)
    cmp #SPIN_TOP
    bne :+
    ldx #2
:   cmp #SPIN_SLICE
    bne :+
    ldx #6
:   stx bsq
@air:
    lda bz_px
    sta blast

    ; tuile de la balle
    lda bsq
    beq @size
    dec bsq
    lda _ball_base
    clc
    adc #12                 ; balle écrasée
    sta btile
    jmp @put
@size:
    ; (3.80) taille : 0 petite (4 px), 4 moyenne (5 px), 17 balle de 6 px.
    ; Elle grossit dès 20 px de haut (moyenne) et 40 px (6 px), mais ne
    ; rapetisse que sous 16 et 34 px : plus de balle qui sautille entre deux
    ; tailles quand sa hauteur oscille autour d'un seuil. En perspective, la
    ; hauteur est comptée un quart de moins dans le camp du fond : à hauteur
    ; égale, la balle y est plus petite qu'au premier plan (profondeur).
    lda bz_px
    ldx _persp
    beq @hadj
    ldx bshy
    cpx #NET_Y
    bcs @hadj               ; premier plan : la hauteur telle quelle
    sta bhv
    lsr a
    lsr a
    sta bh4                 ; camp du fond : 3/4 de la hauteur
    lda bhv
    sec
    sbc bh4
@hadj:
    sta bhv
    ldx #0                  ; taille en montant
    cmp #20
    bcc :+
    ldx #4
    cmp #40
    bcc :+
    ldx #17
:   cpx bsz
    bcs @sz                 ; pas plus petite que la précédente : prise
    ldx #0                  ; taille en descendant (seuils plus bas)
    lda bhv
    cmp #16
    bcc :+
    ldx #4
    cmp #34
    bcc :+
    ldx #17
:   cpx bsz
    bcc @sz                 ; plus petite que la précédente : prise
    ldx bsz                 ; sinon, la même
@sz:
    stx bsz
    stx tmp1
    ; derrière le filet : camp du haut, centre de la balle dans la bande du
    ; filet (y 124 à 134), entre les poteaux (x 48 à 208)
    cpx #5
    bcs @rot
    lda bshy
    cmp #NET_Y
    bcs @rot
    lda bsy+1
    bne @rot
    lda bsy
    cmp #124 - 3
    bcc @rot
    cmp #134 - 3 + 1
    bcs @rot
    lda bxx
    cmp #48
    bcc @rot
    cmp #209
    bcs @rot
    txa
    lsr a
    lsr a                   ; 0 petite, 1 moyenne
    clc
    adc #13
    adc _ball_base
    sta btile
    jmp @put
@rot:
    lda tmp1
    cmp #17                 ; balle de 6 px : un seul dessin, sans
    beq :+                  ; rotation (tuiles 18 à 20 : autre chose, balle « vide »)
    clc
    adc brot
:   clc
    adc _ball_base
    sta btile
@put:
    ; vue en perspective : ombre projetée, hauteur réduite selon la distance
    lda _persp
    beq @pdone
    sec
    lda bshy
    sbc bsy
    sta tmp1                ; hauteur affichée (bshy - bsy), bornée à 255
    lda #0
    sbc bsy+1
    beq :+
    lda #255
    sta tmp1
:   ldx bshy
    lda bxx
    jsr _proj
    lda _proj_x
    sta bxx
    lda _proj_y
    sta bshy
    lda tmp1
    jsr _pscale
    sta tmp1
    sec
    lda bshy
    sbc tmp1
    sta bsy
    lda #0
    sbc #0
    sta bsy+1
@pdone:
    ; balle (si elle est dans l'écran)
    lda bsy+1
    bne @shadow
    ldx _oam_i
    lda bsy
    sec
    sbc #1
    sta _oam_buf,x
    lda btile
    sta _oam_buf+1,x
    lda #3
    sta _oam_buf+2,x
    lda bxx
    sec
    sbc #3
    sta _oam_buf+3,x
    txa
    clc
    adc #4
    sta _oam_i
@shadow:
    ; ombre : grande au sol, puis moyenne et petite quand la balle monte
    lda #2
    ldx bz_px
    cpx #12
    bcc @sh
    lda _ball_base
    clc
    adc #15
    cpx #40
    bcc @sh
    adc #0                  ; retenue à 1 : + 1, petite ombre
@sh:
    ldx _oam_i
    sta _oam_buf+1,x
    lda bshy
    sec
    sbc #3 + 1
    sta _oam_buf,x
    lda #2
    sta _oam_buf+2,x
    lda bxx
    sec
    sbc #3
    sta _oam_buf+3,x
    txa
    clc
    adc #4
    sta _oam_i
    jmp incsp4

; ---------------------------------------------------------------------------
; Vue en perspective (15 %). Tables (copiées en RAM de cartouche au début du
; match) : y projeté et échelle x 128, indexés par le y à plat (0..255).
; _proj : A = x à plat, X = y à plat -> _proj_x, _proj_y, _proj_s
; _pscale : A = longueur -> A = longueur x échelle (sans multiplication : on
; ajoute ou retire longueur x |échelle - 128| / 128, sur 5 bits)
; ---------------------------------------------------------------------------
.export _psh_x, _psh_y
.export _proj, _proj2, _pscale, _persp, _proj_x, _proj_y, _proj_s, _proj_ram
.import popa
.segment "WBSS"
_psh_x:   .res 4         ; position projetée de chaque joueur (spr_person)
_psh_y:   .res 4
_proj_ram: .res 512 + 640   ; y projeté (256), m = échelle x 128 - 128 (256), produits (20 x 32)
.segment "CODE"
; void __fastcall__ proj2(u8 x, u8 y) : pour le C (y dans A, x sur la pile)
_proj2:
    tax
    jsr popa
_proj:
    pha
    lda _proj_ram,x
    sta _proj_y
    lda _proj_ram+256,x
    sta _proj_s
    pla
    sec
    sbc #128
    bcc @left
    jsr _pscale             ; à droite du centre : 128 + écart x échelle
    clc
    adc #128
    bcc :+
    lda #255
:   sta _proj_x
    rts
@left:
    eor #$FF                ; à gauche : 128 - écart x échelle
    clc
    adc #1
    jsr _pscale
    sta pj_v
    lda #128
    sec
    sbc pj_v
    bcs :+
    lda #0
:   sta _proj_x
    rts

_pscale:
    ; résultat = v ± round(v x |m| / 128), lu dans la table des produits
    ; (_proj_ram + 512 + |m| x 32 + v / 8) ; _proj_s : octet tassé (gen_assets)
    sta pj_v0
    lsr a
    lsr a
    lsr a
    sta pj_v                ; v / 8 (0..31)
    lda _proj_s
    and #$E0
    ora pj_v
    clc
    adc #<(_proj_ram + 512)
    sta pj_lo
    lda _proj_s
    and #3
    adc #>(_proj_ram + 512)
    sta pj_hi
    ldy #0
    lda _proj_s
    and #4
    bne @neg
    lda (pj_lo),y
    clc
    adc pj_v0
    bcc :+
    lda #255
:   rts
@neg:
    lda (pj_lo),y
    sta pj_m
    lda pj_v0
    sec
    sbc pj_m
    bcs :+
    lda #0
:   rts
