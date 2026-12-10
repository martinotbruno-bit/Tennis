; Royal Martinot — podium (3.52), banque 20 : le vainqueur agrandi n'a plus
; de raquette. Appelé par pod_extra_build (train.c), écran coupé, après
; podium_build qui a doublé les poses du vainqueur dans la table du décor
; (T_PLAYER : repos ; T_ALT : poing serré en simple ; en double, le 2e
; vainqueur au repos en T_PLAYER + 24, les bras levés n'ont pas de raquette).
; La raquette est dessinée en couleur 3 hors du corps : à droite au repos,
; à gauche au poing serré. Chaque entrée des tables : tuile du bloc de 24
; (4 x 6, ordre de big_person), première et dernière rangée de la tuile,
; masque des pixels ; ceux de couleur 3 sous le masque passent en couleur 0.
.export _pod_noracket, _pod_fx, _pod_dbl
.import _gm_st, _c_dbl, _oam_buf, _pal_buf, _pod_t, _pal_sv, _fl_t, _medals, _cup_t
.import _far_call, _clap_tick_f, _sfx_crowd, _music_play, pusha, pushax, incsp2, _pod_buf
.importzp sp
.importzp tmp1, tmp2, tmp3, tmp4, ptr1, ptr2, sreg, _pal_dirty

PPUSTATUS = $2002
PPUADDR   = $2006
PPUDATA   = $2007
T_PLAYER  = $60
T_ALT     = $B3
T_BRD     = $09                 ; panneaux de la bâche : " ROYALMTIN" ($09..$12)
S_JUMP    = $40                 ; copies des 3 joueurs agrandis (72 tuiles de sprites)
BANK_CLAP = 12
MUS_MEDAL = 18

.segment "BANK20"

_pod_noracket:
        lda #6 * 4
        sta ptr1                ; fin des entrées : repos
        lda #T_PLAYER
        ldx #0
        jsr strip
        lda _c_dbl
        beq :+
        lda #T_PLAYER + 24      ; double : le 2e vainqueur, au repos
        ldx #0
        jsr strip
        jmp jcopy
:       lda #13 * 4
        sta ptr1                ; poing serré : 7 entrées
        lda #T_ALT
        ldx #6 * 4
        jsr strip
        jmp jcopy

; A : première tuile du bloc ; X : première entrée ; ptr1 : fin des entrées
strip:  sta tmp1
@ent:   lda rk,x                ; tuile du bloc (+ $80 : peau, plan 0 gardé)
        and #$7F
        clc
        adc tmp1
        sta tmp2                ; tuile (table $0000)
        lsr a
        lsr a
        lsr a
        lsr a
        sta tmp4                ; adresse, octet haut
        lda rk+1,x
        sta tmp3                ; rangée
@row:   lda tmp2
        asl a
        asl a
        asl a
        asl a
        ora tmp3
        tay                     ; adresse, octet bas (plan 0 ; plan 1 : + 8)
        jsr rd
        sta ptr1+1              ; plan 0
        tya
        ora #8
        jsr rd
        sta sreg                ; plan 1
        and ptr1+1
        and rk+3,x              ; pixels de couleur 3 sous le masque
        eor #$FF
        sta ptr2
        lda rk,x
        bpl :+
        lda #$FF                ; (peau : couleur 3 -> 1, plan 0 intact)
        ora ptr2
        sta ptr2+1
        bne :++
:       lda ptr2
        sta ptr2+1
:       tya
        jsr seta
        lda ptr1+1
        and ptr2+1
        sta PPUDATA
        tya
        ora #8
        jsr seta
        lda sreg
        and ptr2
        sta PPUDATA
        inc tmp3
        lda rk+2,x
        cmp tmp3
        bcs @row
        inx
        inx
        inx
        inx
        cpx ptr1
        bne @ent
        rts
rd:     jsr seta                ; lecture : une à vide (tampon du PPU), puis l'octet
        lda PPUDATA
        lda PPUDATA
        rts
seta:   bit PPUSTATUS           ; A : octet bas, tmp4 : octet haut
        pha
        lda tmp4
        sta PPUADDR
        pla
        sta PPUADDR
        rts

; repos (raquette à droite), puis poing serré (à gauche)
rk:     .byte 14,4,7,$03, 15,4,7,$FF, 20,0,7,$03, 21,0,7,$FF, 22,0,3,$03, 23,0,7,$FF
        .byte 10,0,7,$FF, 11,0,7,$C0, 16,0,7,$FF, 17,0,7,$C0, 18,0,3,$FF, 19,0,3,$C0
        .byte 17+$80,2,7,$30    ; (le manche, sur la jambe : couleur de peau)

; ---------------------------------------------------------------------------
; (3.52) copie des 72 tuiles des joueurs agrandis (T_PLAYER.., table du
; décor) dans la table des sprites (S_JUMP..) : ils sautent en sprites sur
; leur marche avant de reprendre leur place dans le décor (tampon : pod_buf,
; libre après podium_build ; pas vram_buf, dont la NMI lit la fin $FF)
jcopy:  lda #0
        sta tmp1                ; tuile t
@t:     lda tmp1
        clc
        adc #T_PLAYER
        jsr rd16
        lda tmp1
        clc
        adc #S_JUMP
        jsr tadr
        lda tmp4
        ora #$10                ; (table des sprites)
        sta tmp4
        tya
        jsr seta
        ldx #0
:       lda _pod_buf,x
        sta PPUDATA
        inx
        cpx #16
        bne :-
        inc tmp1
        lda tmp1
        cmp #72
        bne @t

; ---------------------------------------------------------------------------
; (3.52) la bâche derrière le court, sous les tribunes (poddecor.s place les
; tuiles) : lettres de la police (plan 1 : lettre, plan 0 : lettre et ombre)
; recopiées en blanc à ombre grise sur fond rouge foncé (plan 0 gardé, plan
; 1 = non plan 0 ou plan 1) ; son ombre sur la surface : poddecor.s
        ldx #0
@k:     stx tmp1
        lda bl,x
        jsr rd16
        lda tmp1
        clc
        adc #T_BRD
        jsr tadr
        jsr seta
        ldx #0
:       lda _pod_buf,x          ; plan 0
        sta PPUDATA
        inx
        cpx #8
        bne :-
        ldx #0
:       lda _pod_buf,x          ; plan 1
        eor #$FF
        ora _pod_buf+8,x
        sta PPUDATA
        inx
        cpx #8
        bne :-
        ldx tmp1
        inx
        cpx #BL_N
        bne @k
        rts
bl:     .byte " ROYALMTIN"
BL_N = * - bl

; A : tuile (table $0000) lue dans pod_buf (16 octets)
rd16:   jsr tadr
        jsr seta
        lda PPUDATA             ; (lecture à vide)
        ldx #0
:       lda PPUDATA
        sta _pod_buf,x
        inx
        cpx #16
        bne :-
        rts
tadr:   pha                     ; tuile A : tmp4 = A >> 4, A = Y = A << 4
        lsr a
        lsr a
        lsr a
        lsr a
        sta tmp4
        pla
        asl a
        asl a
        asl a
        asl a
        tay
        rts

.segment "RODATA8"                ; (banque du podium : appelé à chaque trame)

; ---------------------------------------------------------------------------
; void pod_fx(void), à chaque trame du gros plan (pod_extra_tick) :
; applaudissements des finalistes, chacun à son rythme (le 3e frappe 4
; trames après le 2e), et sauts des joueurs sur le podium
_pod_fx:
        lda _cup_t
        beq @jump
        lda _pod_t
        and #3
        bne @r
        lda _pod_t
        lsr a
        lsr a
        and #1
        sta tmp1                ; finaliste i
        ldx _gm_st
        cpx #3
        bne @nogm
        ora _c_dbl              ; (3.53) Grand Martinot : le finaliste seul (en double : en sprites)
        bne @r
        beq @cl
@nogm:  lda tmp1
        beq @cl
        lda _c_dbl
        bne @r                  ; (double : un seul finaliste)
@cl:    lda tmp1                ; (3.57) rythmes différents : le 2e frappe vite
        bne @p1                 ; (toutes les 16 trames), le 3e lentement (toutes
        lda _pod_t              ; les 32), salves décalées de 40 trames
        and #8
        beq @st
        lda _pod_t
        jmp @sv
@p1:    lda _pod_t
        sec
        sbc #4
        and #16
        beq @st
        lda _pod_t
        clc
        adc #40
@sv:    and #127
        cmp #64                 ; par salves : la moitié du temps
        lda #0
        rol a
        eor #1
@st:    sta tmp2
        lda #BANK_CLAP
        jsr pusha
        lda #<_clap_tick_f
        ldx #>_clap_tick_f
        jsr pushax
        lda tmp2
        ldx tmp1
        jmp _far_call
@r:     rts
@jump:  lda _gm_st
        cmp #3
        beq @r                  ; (3.53) Grand Martinot : pas de sauts
        lda _medals
        beq @r
        lda _pod_t+1
        bne @r
        ldx #0                  ; joueurs : 0-2 en simple, 3-6 en double
        ldy #3
        lda _c_dbl
        beq :+
        ldx #3
        ldy #7
:       sty tmp3                ; (fin)
@j:     lda _pod_t
        sec
        sbc j_st,x              ; dt = pod_t - départ
        bcc @nx
        cmp j_d,x
        bcc @draw
        beq @land
@nx:    inx
        cpx tmp3
        bne @j
        rts
@draw:  sta tmp4                ; dt
        stx tmp3                ; j
        cmp #0
        bne :+                  ; (dt = 0 : couleurs du joueur au sprite 1)
        lda j_pal,x
        beq :+
        jsr psrc
        ldy #16 + 4
        jsr pcopy
:       ldx tmp3
        lda j_s0,x
        clc
        adc tmp4
        tay
        lda jtab,y
        clc
        adc j_yf,x
        ldy #0                  ; (entrées 0 à 23)
        jmp jdraw
@land:  stx tmp3
        ldy #0                  ; joueur en sprites masqué
        lda #$FF
:       sta _oam_buf,y
        iny
        iny
        iny
        iny
        cpy #24 * 4
        bne :-
        lda j_pal,x
        bne :+
        lda j_yf,x              ; 3e en double : reste en sprites (entrées 30 à 53)
        ldy #120
        jsr jdraw
        jmp @fl
:       jsr psrc                ; les autres : leur palette du décor rétablie
        jsr pcopy
@fl:    lda #3
        sta _fl_t               ; flash des photographes
        lda #4
        jsr _sfx_crowd
        ldx tmp3
        cpx #2
        beq :+
        cpx #6
        bne @r2
:       lda #MUS_MEDAL          ; tout le monde est en place : la musique
        jmp _music_play
@r2:    rts
psrc:   asl a                   ; X = 4 p (source), Y = 4 p (décor)
        asl a
        tax
        tay
        rts
pcopy:  lda _pal_sv+1,x
        sta _pal_buf+1,y
        lda _pal_sv+2,x
        sta _pal_buf+2,y
        lda _pal_sv+3,x
        sta _pal_buf+3,y
        lda #1
        sta _pal_dirty
        rts

; joueur j (X) en 24 sprites, haut à la rangée A (pixels), à partir de
; l'octet Y de l'OAM ; sprites derrière le décor tant qu'ils touchent la
; marche (il surgit de derrière), masqués sous la marche (y > 192)
jdraw:  sta ptr1                ; y0
        lda j_x,x
        sta ptr1+1
        lda j_tl,x
        sta ptr2
        lda j_sp,x
        sta ptr2+1
        lda j_yf,x
        clc
        adc #48
        sta sreg                ; haut de la marche
        ldx #0
@k:     txa
        and #$FC
        asl a
        clc
        adc ptr1
        sta tmp2                ; y de la rangée
        cmp #193
        bcc :+
        lda #$FF
        sta _oam_buf,y
        bne @nk
:       sbc #0                  ; (C = 0 : y - 1)
        sta _oam_buf,y
        lda toff,x
        clc
        adc ptr2
        sta _oam_buf+1,y
        lda tmp2
        clc
        adc #7                  ; (bas de la rangée sur la marche ou plus bas)
        cmp sreg
        lda ptr2+1
        bcc :+
        ora #$20                ; (derrière le décor)
:       sta _oam_buf+2,y
        txa
        and #3
        asl a
        asl a
        asl a
        clc
        adc ptr1+1
        sta _oam_buf+3,y
@nk:    iny
        iny
        iny
        iny
        inx
        cpx #24
        bne @k
        rts

; tuile de chaque sprite (rangée r, colonne c : ordre de big_person)
toff:   .byte 0, 1, 4, 5, 2, 3, 6, 7, 8, 9, 12, 13, 10, 11, 14, 15, 16, 17, 20, 21, 18, 19, 22, 23
; saut : hauteur au-dessus de la place finale, trame par trame (départ caché
; derrière la marche, sommet 14 px au-dessus, atterrissage)
jtab:   .byte 96, 84, 73, 62, 52, 43, 34, 26, 19, 13, 7, 2, 253, 250, 247, 245, 243
        .byte 242, 242, 243, 244, 246, 248, 252, 0, 0
; joueurs : simple (3e, 2e, 1er), double (3e, 2e, vainqueurs A et B)
j_st:   .byte 20, 60, 100,  20, 50, 78, 106     ; départ (pod_t)
j_tl:   .byte S_JUMP + 48, S_JUMP + 24, S_JUMP,  $20, S_JUMP + 48, S_JUMP, S_JUMP + 24
j_x:    .byte 160, 64, 112,  176, 48, 96, 128
j_yf:   .byte 128, 112, 96,  128, 112, 96, 96    ; haut du joueur en place
j_pal:  .byte 3, 2, 1,  0, 3, 1, 2               ; palette du décor (0 : 3e en double)
j_sp:   .byte 1, 1, 1,  0, 1, 1, 1               ; palette des sprites
j_s0:   .byte 3, 2, 0,  3, 2, 0, 0               ; début dans jtab (selon la hauteur de la marche)
j_d:    .byte 23, 24, 26,  23, 24, 26, 26        ; durée

; ---------------------------------------------------------------------------
; void __fastcall__ pod_dbl(u16 sa, u16 da), rendu coupé : la tuile du PPU
; en sa agrandie deux fois en 4 tuiles écrites en da (haut-gauche,
; haut-droite, bas-gauche, bas-droite ; chaque bit devient 2 bits).
; (3.52 : remplace dbl_tile en C, 538 octets ; la place sert aux sauts)
_pod_dbl:
        sta ptr2                ; da
        stx ptr2+1
        ldy #1
        lda (sp),y
        sta ptr1+1              ; sa
        dey
        lda (sp),y
        sta ptr1
        jsr incsp2
        bit PPUSTATUS
        lda ptr1+1
        sta PPUADDR
        lda ptr1
        sta PPUADDR
        lda PPUDATA             ; (lecture à vide)
        ldx #0
:       lda PPUDATA
        sta _pod_buf,x
        inx
        cpx #16
        bne :-
        bit PPUSTATUS
        lda ptr2+1
        sta PPUADDR
        lda ptr2
        sta PPUADDR
        ldx #0                  ; bloc : quart de tuile et plan
@b:     ldy #0                  ; rangée agrandie i
@i:     sty tmp1
        tya
        lsr a
        clc
        adc d_src,x             ; octet source : rangée i / 2 du quart
        tay
        lda _pod_buf,y
        ldy d_hi,x
        beq :+
        lsr a                   ; moitié gauche : quartet haut
        lsr a
        lsr a
        lsr a
:       and #15
        tay
        lda d_dbl,y
        sta PPUDATA
        ldy tmp1
        iny
        cpy #8
        bne @i
        inx
        cpx #8
        bne @b
        rts
d_src:  .byte 0, 8, 0, 8, 4, 12, 4, 12
d_hi:   .byte 1, 1, 0, 0, 1, 1, 0, 0
d_dbl:  .byte $00, $03, $0C, $0F, $30, $33, $3C, $3F, $C0, $C3, $CC, $CF, $F0, $F3, $FC, $FF
