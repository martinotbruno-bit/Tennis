; Royal Martinot — (3.98) coup de raquette à l'adversaire.
;
; u16 __fastcall__ dead_act(u16 p) (banque 27) : appelée par human_update
; (game.c) quand un joueur humain frappe après le point (MS_DEAD). Si lui et
; un adversaire sont face à face près du filet (chacun à moins de 28 px du
; filet, moins de 20 px d'écart en largeur), c'est un coup de raquette à
; l'adversaire : celui-ci tombe (pose du plongeon, au sol, « tchak »), coup
; de sifflet, l'agresseur est disqualifié : le match est perdu pour son
; équipe (sc_over = 2 : disqualification, lue par final_tick, highlight.c :
; portrait de l'agresseur abattu, « DISQUALIFIÉ », sans poignée de main).
; Sinon : la balle faute renvoyée (dead_hit, extra2.c, banque 30). Rend 1
; si le geste a eu lieu. Les sons et l'annonce : dq_fx (banque 18).

.export _dead_act
.import _cfg, _npl, _plx, _ply, _pose_force, _dive_t, _dive_x, _dive_y, _ang_err, _ang_p, _pal_buf, _perf_t, _perf_x, _perf_y
.importzp _pal_dirty
.import _sc_over, _sc_winner, _ms, _ms_timer, _ang_t
.import _sfx_perfect, _sfx_whistle, _sfx_crowd, _music_play, _chr_nm, _set_msg
.import _dead_hit, _far_call1, pushax
.importzp _fc_bank, _fc_fn, tmp1, tmp2, tmp3

.include "assets_swap.inc"
CFG_CHR   = 6
CFG_DEMO  = 20
MS_OVER   = 4
POSE_DIVE = 21
POSE_IDLE = 0
POSE_SUPINE = 30
POSE_SMASHW = 34              ; (3.98 : poings levés, VRUN1/2 du jeu F : pas de petite raquette
                              ; dans la main ; la grande, dq_blood, prolonge le poing)
POSE_SMASHHW = 35
DQ_T0     = 230               ; durée de la scène (ms_timer)
DQ_HIT    = 16                ; premier coup (raquette armée avant), puis un toutes les 16 trames
DQ_FALL   = 60                ; trame de la chute (après 3 coups : 16, 32, 48)
DQ_HX     = <-8               ; tête de la victime allongée (sang, éclat), par rapport à sa place
DQ_HY     = <-10
MUS_DEFEAT = 5
NET_Y     = 132
BANK_X2   = 30

.assert _ply = _plx + 8, lderror, "dq.s : ply après plx"

.segment "BANK27"

; A = (u8)(plx[X] >> 6) ; garde Y
pxx:    txa
        asl a
        tax
        lda _plx+1,x
        sta tmp2
        lda _plx,x
        asl a
        rol tmp2
        asl a
        rol tmp2
        lda tmp2
        rts
; C = 0 : le joueur X est à moins de 28 px du filet
near:   txa
        ora #4                  ; ply[X]
        tax
        jsr pxx
        sec
        sbc #NET_Y-12
        cmp #25
        rts

_dead_act:
        sta tmp1                ; p
        lda _cfg                ; match (GM_MATCH 0), hors démonstration
        ora _cfg+CFG_DEMO
        bne @no
        ldx tmp1
        jsr near
        bcs @no
        ldy #0
@lp:    tya
        eor tmp1
        lsr a
        bcc @nx                 ; même équipe
        tya
        tax
        jsr near
        bcs @nx
        tya
        tax
        jsr pxx
        sta tmp3
        ldx tmp1
        jsr pxx
        sec
        sbc tmp3
        clc
        adc #16
        cmp #33
        bcc @hit
@nx:    iny
        cpy _npl
        bcc @lp
@no:    lda #BANK_X2
        ldx #<_dead_hit
        ldy #>_dead_hit
        bne @far
@hit:   sty _ang_err            ; la victime (ang_err : libre, le match s'arrête)
        tya
        and #1
        sta _sc_winner
        lda #2
        sta _sc_over
        lda #MS_OVER
        sta _ms
        lda #DQ_T0
        sta _ms_timer
        lda #0
        sta _ang_t
        lda #18
        ldx #<dq_fx
        ldy #>dq_fx
@far:   sta _fc_bank
        stx _fc_fn
        sty _fc_fn+1
        lda tmp1
        ldx #0
        jmp _far_call1

.segment "BANK18"

; début de la scène (une fois ; musique de défaite, « DISQUALIFIÉ ») ;
; A = l'agresseur : il arme un smash, les
; autres en garde ; positions retenues (dive_x, dive_y : personne ne plonge),
; tenues par dq_scene
dq_fx:  sta _ang_p
        ldx #3
        lda #POSE_IDLE
:       sta _pose_force,x
        dex
        bpl :-
        ldx _ang_p
        lda #POSE_SMASHW
        sta _pose_force,x
        ldx #15
:       lda _plx,x
        sta _dive_x,x
        dex
        bpl :-
        lda #MUS_DEFEAT
        jsr _music_play
        lda #<s_dq
        ldx #>s_dq
        jsr pushax
        lda #<(s_dq + 11)
        ldx #>(s_dq + 11)
        jsr pushax
        lda #DQ_T0
        jsr _set_msg
        lda #1
        ldx #0
        rts
s_dq:   .byte "DISQUALIFIE", 0

; (3.98) confettis qui tombent (fin du match, champion ; highlight.c, même
; banque ; en C, 100 octets) : 12 sprites, x = 21 i + 6, y = ((hl_t (1 +
; (i & 1)) + 23 i) & $BF) + 8, palette i & 3
.export _hl_confetti
.import _hl_t, _oam_buf, _lbl_n, _lbl_brk, _hl_txt
.importzp _oam_i, tmp4
.segment "BANK15"
_hl_confetti:
        ldx _oam_i
        ldy #0
        lda #6
        sta tmp1                ; x
        lda #0
        sta tmp2                ; 23 i
@l:     tya
        lsr a
        lda _hl_t
        bcc :+
        asl a
:       clc
        adc tmp2
        and #$BF
        clc
        adc #7                  ; (+ 8, - 1 : la ligne d'après)
        sta _oam_buf,x
        lda #$8B                ; (confetti_tile)
        sta _oam_buf+1,x
        tya
        and #3
        sta _oam_buf+2,x
        lda tmp1
        sta _oam_buf+3,x
        adc #21
        sta tmp1
        lda tmp2
        adc #23
        sta tmp2
        txa
        adc #4
        bcs @f                  ; (OAM pleine : oam_i reste sur le dernier)
        tax
        iny
        cpy #12
        bne @l
@f:     stx _oam_i
        rts

; (3.98) titre de l'image (highlight.c ; en C, 182 octets) : A = lettres
; montrées, X = y ; une ou deux lignes (coupure à lbl_brk, 10 pixels plus
; bas), centrées ; lettres en sprites SWAP_BASE + i, palette 2
.export _hl_label
_hl_label:
        sta tmp3                ; lettres montrées
        stx tmp4                ; y
        lda _lbl_brk
        cmp #$FF
        bne :+
        lda _lbl_n
:       jsr @cx
        ldy #0
        ldx _oam_i
@l:     cpy _lbl_n
        bcs @e
        cpy tmp3
        bcs @e
        cpy _lbl_brk
        bne @c
        tya                     ; 2e ligne : lbl_n - i - 1 lettres
        eor #$FF
        clc
        adc _lbl_n
        jsr @cx
        lda tmp4
        adc #10
        sta tmp4
        bne @n2
@c:     lda _hl_txt,y
        cmp #' '
        beq @n
        lda tmp4
        sbc #1                  ; (C = 1 : y - 1, la ligne d'après)
        sta _oam_buf,x
        tya
        adc #SWAP_BASE-1        ; (C = 1)
        sta _oam_buf+1,x
        lda #2
        sta _oam_buf+2,x
        lda tmp1
        sta _oam_buf+3,x
        txa
        clc
        adc #4
        bcs @n                  ; (OAM pleine : oam_i reste sur le dernier)
        tax
@n:     lda tmp1
        clc
        adc #8
        sta tmp1
@n2:    iny
        bne @l
@e:     stx _oam_i
        rts
@cx:    asl a                   ; x = 128 - 4 n
        asl a
        eor #$FF
        clc
        adc #129
        sta tmp1
        rts

; (3.98) titre de la disqualification : dqtitle.s (banque 20 depuis la 4.00)

; (3.98) u16 dq_party(u16) (banque 12 depuis la 4.01, 0 avant) : fête de victoire en fin de match
; (game.c win_party, feux d'artifice) : quand un humain gagne contre
; l'ordinateur, ou entre humains, ou en démonstration ; jamais après une
; disqualification : à la place, chaque trame de la scène (dq_scene)
.export _dq_party
.segment "BANK12"                ; (4.01 : banque 12, par far_call depuis game.c ; 0 avant)
_dq_party:
        lda _ms
        cmp #MS_OVER
        bne @0
        lda _sc_over
        cmp #2
        bcc @n
        bne @0                  ; (4.00) 3 : disqualifié pour abus répétés, ni fête ni scène
        lda #15                 ; disqualification : la scène (dq_scene)
        sta _fc_bank
        lda #<_dq_scene
        sta _fc_fn
        lda #>_dq_scene
        sta _fc_fn+1
        jsr _far_call1
@0:     lda #0                  ; (u8 : A seul)
        rts
@n:     ldx _sc_winner          ; pas de fête si l'ordinateur bat un humain
        lda _cfg+2,x
        cmp #2                  ; (CTRL_CPU)
        bne @1
        txa
        eor #1
        tax
        lda _cfg+2,x
        cmp #2
        bne @0
@1:     lda #1
        rts

; (3.98) la scène de la disqualification, chaque trame de MS_OVER (dq_party,
; banque 0) : tout le monde tenu en place ; l'agresseur arme un smash
; (DQ_HIT trames), l'abat sur la victime (éclat, « tchak »), elle tombe
; à DQ_FALL, allongée sur le dos (jeu de tuiles F : extras.c swap_tick), du
; sang au visage (goutte de la sueur, en rouge : extras.c), coup de sifflet,
; public. (Musique de défaite et « DISQUALIFIÉ » : dq_fx, au début.)
.export _dq_scene
.segment "BANK15"
_dq_scene:
        ldx #15                 ; positions tenues
:       lda _dive_x,x
        sta _plx,x
        dex
        bpl :-
        lda _ang_err            ; la victime : sa tête (éclat, sang)
        asl a
        tax
        jsr pxx2
        clc
        adc #DQ_HX
        sta _perf_x
        txa                     ; ply
        clc
        adc #8
        tax
        jsr pxx2
        clc
        adc #DQ_HY
        sta _perf_y
        lda #DQ_T0              ; trames écoulées
        sec
        sbc _ms_timer
        cmp #DQ_FALL
        beq @kb
        bcs @r
        cmp #DQ_HIT
        bcc @r                  ; avant : la raquette armée
        tay                     ; un coup toutes les 16 trames (raquette
        adc #8 - 1              ; abattue, SMASHHW), réarmée (SMASHW) 8
        lsr a                   ; trames après : 32 + bit 3 de (t + 8)
        lsr a                   ; (C = 1 : + 8)
        lsr a
        and #1
        ora #POSE_SMASHW
        ldx _ang_p
        sta _pose_force,x
        tya
        and #15
        bne @r
        lda #6                  ; le coup (éclair, son : dq_blood)
        sta _perf_t
@r:     rts
@kb:    lda _ang_err            ; la chute : projetée 12 pixels en arrière,
        tay                     ; loin du filet, allongée sur le dos
        asl a
        tax
        lda _dive_y+1,x
        cmp #>(NET_Y * 64)
        lda #<-3                ; (12 pixels : 3 x 256 / 64)
        bcc :+
        lda #2
:       adc _dive_y+1,x         ; (C = 0 du côté haut ; côté bas, C = 1 : 2 + 1)
        sta _dive_y+1,x
        lda #POSE_SUPINE
        sta _pose_force,y       ; (l'agresseur reste sur la fin de son geste)
        lda #$16                ; sang (palette 3, couleur 2 : la sueur)
        sta _pal_buf+30
        sta _pal_dirty
        jsr _sfx_whistle
        lda #7
        jmp _sfx_crowd
; A = (u8)(plx[X / 2] >> 6) (X pair, plx + 8 : ply) ; garde X
pxx2:   lda _plx+1,x
        sta tmp2
        lda _plx,x
        asl a
        rol tmp2
        asl a
        rol tmp2
        lda tmp2
        rts

; (3.98) label_load (highlight.c ; en C, 200 octets) : lettres du titre
; (hl_txt) copiées de la police dans les tuiles de sprites SWAP_BASE + i ;
; coupure de ligne au premier espace après la 3e lettre, sauf si le titre
; tient en 8 lettres
.export _label_load
.import _chr_copy, _chr_data, pusha
_label_load:
        lda #$FF
        sta _lbl_brk
        lda #0
        sta _lbl_n
@l:     ldy _lbl_n
        lda _hl_txt,y
        beq @end
        cmp #' '
        bne @ch
        lda _lbl_brk
        cmp #$FF
        bne @nx
        cpy #3
        bcc @nx
        sty _lbl_brk
        bcs @nx
@ch:    cmp #$60
        bcs @nx
        pha
        lda #2                  ; (BANK_CHR)
        jsr pusha
        pla
        ldx #0                  ; chr_data + 16 c
        stx tmp2
        jsr @x16
        adc #<_chr_data
        tay
        lda tmp2
        adc #>_chr_data
        tax
        tya
        jsr pushax
        lda _lbl_n              ; $1000 + 16 (SWAP_BASE + i)
        clc
        adc #SWAP_BASE
        ldx #0
        stx tmp2
        jsr @x16
        tay
        lda tmp2
        ora #$10
        tax
        tya
        jsr pushax
        lda #16
        ldx #0
        jsr _chr_copy
@nx:    inc _lbl_n
        bne @l
@end:   ldx #0                  ; lettres (sans les espaces)
        ldy _lbl_n
@c:     dey
        bmi @d
        lda _hl_txt,y
        cmp #' '
        beq @c
        inx
        bne @c
@d:     cpx #9
        bcs :+
        lda #$FF
        sta _lbl_brk
:       rts
@x16:   asl a
        rol tmp2
        asl a
        rol tmp2
        asl a
        rol tmp2
        asl a
        rol tmp2
        clc
        rts

; (3.98) hl_hit (highlight.c ; en C avant) : à chaque frappe, game.c ; A =
; joueur p, X = genre k (bit 7 : service : le tampon du ralenti repart de
; cette frappe). Notes du ralenti (hl_hi, hl_hp, hl_hk, hl_hf, hl_hv), plongeon
; sur un canon (hl_cdv : le public), et coup le plus rapide du match (hors
; service : st_fast, st_fastp ; mreset.c)
.export _hl_hit
.import _hl_hi, _hl_hp, _hl_hk, _hl_hv, _hl_hf, _hl_cdv, _hl_bok, _dive_canon, _rp_count, _rp_head, _rp_seq
.import _sfx_crowd, _st_fast, _st_fastp, _twp
.segment "BANK15"
_hl_hit:
        sta tmp1                ; p
        txa
        bpl @ns
        and #$7F
        tax
        lda #0
        sta _hl_hv
        sta _dive_canon
        sta _hl_cdv
        sta _hl_cdv+1
        sta _rp_count
        lda #$FF                ; (4.01) service : aucun entre-jambes en cours (twp, en
        sta _twp                ; RAM non remise à zéro : à l'allumage, il valait 0 et
        bne @c                  ; tout coup du joueur 1 passait pour un entre-jambes)
@ns:    lda _sh_speed           ; coup le plus rapide
        cmp _st_fast
        bcc @c
        sta _st_fast
        lda tmp1
        sta _st_fastp
@c:     lda tmp1
        cmp _twp                ; (4.01) coup entre les jambes : genre 5
        bne :+                  ; (hl_select le ramène à 3, le revers, pour les images)
        ldx #5
:       and #1
        tay                     ; t
        lda _rp_head
        sta _hl_hi,y
        lda tmp1
        sta _hl_hp,y
        txa
        sta _hl_hk,y
        lda #0
        sta _hl_bok
        sta tmp2                ; plongeon sur le canon de p ?
        cpx #4
        bne @nd
        ldx tmp1
        inx
        cpx _dive_canon
        bne @nd
        inc tmp2
@nd:    lda tmp2
        sta _hl_cdv,y
        tya
        asl a
        tax
        lda _rp_seq
        sta _hl_hf,x
        lda _rp_seq+1
        sta _hl_hf+1,x
        lda #1
        cpy #0
        beq :+
        asl a
:       ora _hl_hv
        sta _hl_hv
        lda tmp2
        beq :+
        lda #5
        jmp _sfx_crowd
:       rts

; (3.98) hl_serve (highlight.c ; en C avant) : à chaque service (game.c),
; vitesse en km/h - 80 façon télé (hl_spd x 1,375 + 0 à 7), record du match
; (st_vmax, st_vmaxp), puis sv_note (svread.s : IA adaptative)
.export _hl_serve
.import _hl_spd, _hl_srv, _st_vmax, _st_vmaxp, _rand8, _sv_note, _far_call, pusha, pushax
_hl_serve:
        jsr _rand8
        and #7
        sta tmp1
        lda _hl_spd
        lsr a
        lsr a
        sta tmp2
        lsr a
        clc
        adc tmp2
        clc
        adc tmp1
        clc
        adc _hl_spd
        sta _hl_spd
        lda _hl_srv
        and #1
        tax
        lda _hl_spd
        cmp _st_vmax,x
        beq @n
        bcc @n
        sta _st_vmax,x
        lda _hl_srv
        sta _st_vmaxp,x
@n:     lda #12                 ; (4.01) sv_note en banque 12 (svread.s), par far_call
        jsr pusha
        lda #<_sv_note
        ldx #>_sv_note
        jsr pushax
        lda #0
        tax
        jmp _far_call

; (3.98) fast_txt_f (palbank.c, écran des résultats) : écrit en A/X
; « COUP MAX 198 KM/H PAR » ; rend la longueur. km/h comme le service
; (highlight.c) : 1,375 x la vitesse + 80
.export _fast_txt_f
_fast_txt_f:
        sta ptr1
        stx ptr1+1
        ldy #0
@p:     lda ft_s1,y
        beq :+
        sta (ptr1),y
        iny
        bne @p
:       lda _st_fast            ; v = f + f/4 + f/8 + 80 (tmp1, tmp2)
        lsr a
        lsr a
        sta tmp1
        lsr a
        clc
        adc tmp1
        adc #80
        clc
        adc _st_fast
        sta tmp1
        lda #0
        adc #0
        sta tmp2
        ldx #'0'-1              ; centaines
@h:     inx
        lda tmp1
        sec
        sbc #100
        sta tmp1
        bcs @h
        dec tmp2
        bpl @h
        adc #100                ; (C = 0)
        sta tmp1
        txa
        sta (ptr1),y
        iny
        ldx #'0'-1              ; dizaines
@t:     inx
        lda tmp1
        sec
        sbc #10
        sta tmp1
        bcs @t
        adc #10+'0'             ; (C = 0) unités
        pha
        txa
        sta (ptr1),y
        iny
        pla
        sta (ptr1),y
        iny
        ldx #0
@s:     lda ft_s2,x
        beq :+
        sta (ptr1),y
        iny
        inx
        bne @s
:       tya
        ldx #0
        rts
ft_s1:  .byte "COUP MAX ", 0
ft_s2:  .byte " KM/H PAR ", 0

; (3.98) perf_adj (perfadj.c en C, 206 octets ; game.c do_hit, après
; shot_select, bank_call 15) : frappe parfaite, plus profonde (près de la
; ligne de fond, sans la passer) et, dirigée, plus près de la ligne de côté
; (sauf le lob, déjà profond, et le croisé court, son angle propre) ; (3.75)
; balle lourde : le coup qui suit un coup parfait est moins précis, moins
; rapide et plus court, sauf s'il est lui-même parfait ; l'ordinateur la subit
; moins aux niveaux Expert et Champion. perf_heavy : numéro de la frappe qui
; reçoit la balle lourde (rally_hits vaut 1 au service ; 0 : aucune)
.export _perf_adj, _perf_heavy
.import _cheat_f
.import _hit_perf, _hit_margin, _rally_hits, _last_shot, _sh_p, _sh_pad, _sh_spread, _sh_speed, _sh_depth
.segment "BSS"
_perf_heavy: .res 1
.segment "BANK15"
_perf_adj:
        bit _cheat_f            ; (4.02) code secret, le joueur 2 ne conclut pas (cheat.s) :
        bvc @nc                 ; ses coups sortent en longueur ; ceux du joueur 1
        lda #0                  ; restent dans le court (dispersion nulle,
        sta _sh_depth+1         ; profondeur 70 au plus)
        ldx #110
        lda _sh_p
        bne :+
        sta _sh_spread
        ldx #70
        cpx _sh_depth
        bcs @nc
:       stx _sh_depth
@nc:
        ldx #0                  ; balle lourde pour ce coup ?
        lda _hit_perf
        bne :+
        lda _perf_heavy
        cmp _rally_hits
        bne :+
        inx
:       lda _hit_perf           ; la suivante, après un coup parfait
        beq :+
        ldy _rally_hits
        iny
        tya
:       sta _perf_heavy
        txa
        beq @n
        ldy _sh_p               ; balle lourde : dispersion + 9 (+ 5 :
        lda #9                  ; l'ordinateur Expert ou Champion)
        ldx _cfg+2,y
        cpx #2                  ; (CTRL_CPU)
        bne :+
        ldx _cfg+10,y
        cpx #2
        bcc :+
        lda #5
:       clc
        adc _sh_spread
        sta _sh_spread
        lda _sh_speed           ; vitesse - 1/8
        lsr a
        lsr a
        lsr a
        sta tmp1
        lda _sh_speed
        sec
        sbc tmp1
        sta _sh_speed
        lda _sh_depth+1         ; profondeur - 8 au-delà de 40
        bmi @r
        bne :+
        lda _sh_depth
        cmp #41
        bcc @r
:       lda _sh_depth
        sec
        sbc #8
        sta _sh_depth
        bcs @r
        dec _sh_depth+1
@r:     rts
@n:     lda _hit_perf           ; coup parfait (sauf lob, croisé court)
        beq @r
        lda _last_shot
        cmp #2                  ; (SH_LOB)
        beq @r
        cmp #5                  ; (SH_SHORT)
        beq @r
        ldx #80                 ; profondeur + 6, 80 au plus
        lda _sh_depth+1
        bmi @lt
        bne @st
        lda _sh_depth
        cmp #74
        bcc @lt
@st:    stx _sh_depth
        lda #0
        sta _sh_depth+1
        beq @m
@lt:    lda _sh_depth
        clc
        adc #6
        sta _sh_depth
        bcc @m
        inc _sh_depth+1
@m:     lda _sh_pad             ; dirigé : angle plus près de la ligne
        and #$03                ; (PAD_LEFT | PAD_RIGHT)
        beq @r
        lda _hit_margin
        cmp #8
        bcc @r
        sbc #4
        sta _hit_margin
        rts

; (3.98) après la chute (mdraw.c, AVANT les joueurs dans l'OAM : devant eux
; à l'écran) : le sang au visage de la victime allongée, la goutte de la
; sueur (tuile 14, palette 3, couleur 2 passée au rouge par dq_scene) ; à la
; tête calculée par dq_scene (perf_x, perf_y), projetée en perspective ; sa
; raquette lâchée par terre, près de la main (celle des fins de match, jeu F
; chargé : prop_tile13 + 2, tamis cordé)
.export _dq_blood
.import _proj, _oam_buf, _prop_tile13, _shk_t, _sfx_canon, _sfx_hit, _swap_on
.importzp _persp, _proj_x, _proj_y, _ppu_emph, ptr1, ptr2
dq_hx = ptr1                    ; coin du tamis de la grande raquette
dq_hy = ptr1+1                  ; (page zéro du runtime : _proj ne s'en sert pas)
dq_i  = tmp1
dq_t  = tmp4
DQ_RX = 4                       ; raquette, par rapport au visage
DQ_AX = 4                       ; main de l'agresseur, par rapport à ses pieds
DQ_AY = <-20
DQ_PX = 6                       ; flaque de sang : à gauche du visage, sous la tête
DQ_RY = 9
.segment "BANK13"
_dq_blood:
        lda _ms_timer
        cmp #DQ_T0 - DQ_FALL
        bcc :+
        jmp @agg                ; avant la chute : l'agression
:       ldx _ang_p              ; après : l'agresseur baisse les poings
        lda #POSE_IDLE          ; (debout, sa raquette en main)
        sta _pose_force,x
        lda _perf_x
        ldx _perf_y
        ldy #14                 ; (goutte ; palette 3)
        jsr @spr
        lda _perf_x             ; flaque sous la tête (l'ombre, tuile 5,
        sec                     ; couleur 2 : rouge en palette 3)
        sbc #DQ_PX
        ldx _perf_y
        inx
        inx
        inx
        ldy #5
        jsr @spr
        lda _perf_x
        clc
        adc #DQ_RX
        pha
        lda _perf_y             ; près de la main loin du filet : au-dessous
        cmp #NET_Y              ; du côté bas, au-dessus du côté haut
        bcc :+
        adc #DQ_RY - 1          ; (C = 1 : + DQ_RY)
        bcc :++                 ; (toujours)
:       sbc #13 - 1             ; (C = 0 : - 13)
:       tax
        pla
        ldy _prop_tile13
        iny
        iny
        sty tmp2
        ldy #2                  ; (palette 2, comme aux fins de match)
        bne @sp2
@spr:   sty tmp2
        ldy #3
@sp2:   sty tmp3
        ldy _persp              ; A = x, X = y à plat
        beq :+
        jsr _proj
        lda _proj_x
        ldx _proj_y
:       ldy _oam_i
        sta _oam_buf+3,y
        dex                     ; (y - 1, comme spr1)
        txa
        sta _oam_buf,y
        lda tmp2
        sta _oam_buf+1,y
        lda tmp3
        sta _oam_buf+2,y
        tya
        clc
        adc #4
        sta _oam_i
@r:     rts
; (avant la chute) la grande raquette de l'agresseur, 12 x 13 : levée
; au-dessus de lui, abattue sur la tête de la victime pendant l'éclat ;
; à la trame du coup (perf_t = 6, posé par dq_scene) : écran qui tremble,
; éclair rouge (accentuation, 4 trames), « tchak » lourd
@agg:   eor #$FF                ; (A = ms_timer) trames écoulées
        sec
        adc #DQ_T0
        sta ptr2
        cmp #DQ_HIT
        bcc @e2                 ; (avant le 1er coup)
        and #15
        beq @hit                ; un coup toutes les 16 trames (dq_scene)
        cmp #4
        bne @e2
        beq @fl                 ; fin de l'éclair, 4 trames après
@hit:   lda #4                  ; (4 au plus : shake.c)
        sta _shk_t
        jsr _sfx_canon          ; (bruit sourd)
        lda #3
        jsr _sfx_hit            ; (impact le plus fort)
@fl:    lda _ppu_emph           ; (bit inversé deux fois : l'accentuation
        eor #$20                ; d'avant revient ; NTSC : rouge)
        sta _ppu_emph
@e2:    lda _swap_on            ; tuiles de la raquette pas encore chargées
        cmp #3                  ; (jeu F, extras.c)
        beq :+
        rts
:       lda _ang_p              ; la main de l'agresseur (à sa droite, à
        asl a                   ; hauteur de tête, dans ses deux poses)
        tax
        jsr @fp
        clc
        adc #DQ_AX
        sta dq_hx
        txa                     ; (ply = plx + 8)
        clc
        adc #8
        tax
        jsr @fp
        clc
        adc #DQ_AY
        sta dq_hy
        ldy #0                  ; abattue (6 trames à chaque coup) ?
        lda ptr2
        cmp #DQ_HIT
        bcc :+
        and #15
        cmp #6
        bcs :+
        iny
:       lda _perf_y             ; (C = 1 : victime en bas ; debout, sa tête
        cmp #NET_Y - 10         ; dépasse le filet)
        tya                     ; vers le haut si abattue sur la victime du
        adc #0                  ; haut, ou armée contre celle du bas
        and #1
        tay                     ; Y = 1 : tamis au-dessus de la main
        lda dq_hx               ; le manche : son bout dans la main
        sec
        sbc #4
        pha
        lda dq_hy
        clc
        adc rk_hy,y
        tax
        lda #BIGR_T + 1
        sta tmp2
        lda dq_hy               ; le tamis
        clc
        adc rk_ty,y
        sta dq_hy
        lda rk_at,y
        tay
        pla
        jsr @sp2
        lda dq_hx
        sec
        sbc #8
        sta dq_hx
        ldx #9                  ; les 4 quarts du tamis
@q:     stx dq_i
        lda dq_hx
        clc
        adc bq,x
        sta dq_t
        lda dq_hy
        clc
        adc bq+1,x
        ldy bq+2,x
        tax
        lda #BIGR_T
        sta tmp2
        lda dq_t
        jsr @sp2
        ldx dq_i
        dex
        dex
        dex
        bpl @q
@rt:    rts
; A = plx[X / 2] >> 6 (X pair ; plx + 8 : ply) ; garde X
@fp:    lda _plx,x
        sta tmp3
        lda _plx+1,x
        asl tmp3
        rol a
        asl tmp3
        rol a
        rts
rk_hy:  .byte 0, <-7            ; manche : vers le bas (retourné), vers le haut
rk_ty:  .byte 6, <-20           ; tamis
rk_at:  .byte $82, 2
bq:     .byte 0, 0, 2,  8, 0, $42,  0, 8, $82,  8, 8, $C2

; (3.98) cer.c, en assembleur (place en banque 13, pour la jupe et les
; cheveux de la joueuse allongée, jeu F) :
; cer_pre (avant le placement pour le service, game.c) : les joueurs partent
; de là où ils sont ; cer_free (all_free) : poses libres, immobiles, vue
; d'origine
.export _cer_pre, _cer_free
.import _cer_sx, _cer_sy, _pl_moving, _view_x
.segment "BANK13"
_cer_pre:
        ldx #7
:       lda _plx,x
        sta _cer_sx,x
        lda _ply,x
        sta _cer_sy,x
        dex
        bpl :-
        rts
_cer_free:
        ldx #3
:       lda #$FF
        sta _pose_force,x
        lda #0
        sta _pl_moving,x
        sta _view_x,x
        dex
        bpl :-
        rts
