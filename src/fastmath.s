; Royal Martinot — calculs chauds du moteur en assembleur (banque fixe), 3.12.
; Résultats identiques au bit près aux versions en C qu'ils remplacent
; (gamefix.c), vérifiés en appelant les deux versions sur des milliers
; d'entrées tirées au hasard :
;   - launch : trajectoire d'une frappe (≈ 5 200 cycles en C) ;
;   - rnd_spread : écart aléatoire (le C faisait un modulo sur 16 bits).
; Les divisions et multiplications génériques du C sont remplacées par des
; routines à la taille exacte des opérandes (16/8, 8x8, 16x8).

.export _launch, _rnd_spread, rnd_tl, rnd_th, _can_hit, _bank_call1, _far_call1, _iabs, _clamp_player
.exportzp _bc_bank, _fc_bank, _fc_fn
.import _set_bank, popax
.export _center14
.importzp _cur_bank
.import _bx, _by, _bz, _bvx, _bvy, _bvz, _bgrav, _bounces, _b_live, _b_netcord
.import _land_x, _land_y, _rand8
.import _ms, _hitter, _b_serve, _sc_swap, _plx, _ply, _cfg, _sc_server, _srv_slot
.importzp sp, ptr1, ptr2, ptr3, ptr4, tmp1, tmp2, tmp3, tmp4, sreg

NET_Y = 132
ZN_MIN = 160            ; ((NET_H + 3) * FP) >> 2

; temporaires (page zéro du C, libres pendant ces routines : pas d'appel au C)
TX    = ptr1            ; cible x (16 bits)
TY    = ptr2            ; cible y
NUM   = ptr3            ; dividende / produit
DIV   = ptr4            ; diviseur 16 bits / facteur
T     = tmp1            ; durée (trames)
GRAV  = tmp2
FRAC  = sreg            ; fraction du trajet au filet (16 bits)
TRIES = tmp3
TN    = tmp4

.segment "ZEROPAGE"
q16:  .res 2            ; quotient
m16:  .res 2            ; multiplicande
p16:  .res 2            ; produit
zn:   .res 2
neg:  .res 1
p1v:  .res 2            ; premier terme de la hauteur au filet
_bc_bank: .res 1        ; banque de bank_call (macro, runtime.h)
_fc_bank: .res 1        ; banque de far_call
_fc_fn:   .res 2        ; fonction appelée (bank_call, far_call)
fc_arg:   .res 2        ; argument puis résultat de far_call

.segment "CODE"

; ---------------------------------------------------------------------------
; void __fastcall__ launch(s16 tx, s16 ty, u8 T, u8 grav)
; pile du C : (sp) T, (sp+1) ty, (sp+3) tx ; A = grav
_launch:
    sta GRAV
    ldy #0
    lda (sp),y
    sta T
    iny
    lda (sp),y
    sta TY
    iny
    lda (sp),y
    sta TY+1
    iny
    lda (sp),y
    sta TX
    iny
    lda (sp),y
    sta TX+1
    ; (5 octets d'arguments retirés de la pile du C)
    lda sp
    clc
    adc #5
    sta sp
    bcc :+
    inc sp+1
:
    ; frac = 0 ; m16 = PX(by) = by >> 6 (arithmétique)
    lda #0
    sta FRAC
    sta FRAC+1
    lda _by
    sta m16
    lda _by+1
    sta m16+1
    ldx #6
@px:
    lda m16+1
    cmp #$80
    ror m16+1
    ror m16
    dex
    bne @px
    ; n (NUM) = NET_Y - PX(by)
    sec
    lda #<NET_Y
    sbc m16
    sta NUM
    lda #>NET_Y
    sbc m16+1
    sta NUM+1
    ; d (DIV) = ty - PX(by)
    sec
    lda TY
    sbc m16
    sta DIV
    lda TY+1
    sbc m16+1
    sta DIV+1
    ; (n < 0) == (d < 0) && d != 0
    lda NUM+1
    eor DIV+1
    bmi @nofrac
    lda DIV
    ora DIV+1
    beq @nofrac
    lda NUM+1
    bpl @pos
    ; n = -n ; d = -d
    sec
    lda #0
    sbc NUM
    sta NUM
    lda #0
    sbc NUM+1
    sta NUM+1
    sec
    lda #0
    sbc DIV
    sta DIV
    lda #0
    sbc DIV+1
    sta DIV+1
@pos:
    ; frac = ((u16)n << 8) / (u16)d
    lda NUM
    sta NUM+1
    lda #0
    sta NUM
    jsr udiv16          ; q16 = NUM / DIV
    lda q16
    sta FRAC
    lda q16+1
    sta FRAC+1
@nofrac:
    ; p1 = (((u16)bz >> 4) * (256 - frac)) >> 6 : ne dépend pas de T,
    ; calculé une fois avant la boucle (frac de 1 à 255 ; sinon inutile)
    lda FRAC+1
    bne @nop1
    lda FRAC
    beq @nop1
    lda _bz
    sta m16
    lda _bz+1
    lsr a
    ror m16
    lsr a
    ror m16
    lsr a
    ror m16
    lsr a
    ror m16
    sta m16+1
    sec
    lda #0
    sbc FRAC
    tax
    jsr mul16x8
    ldx #6
@sh6:
    lsr p16+1
    ror p16
    dex
    bne @sh6
    lda p16
    sta p1v
    lda p16+1
    sta p1v+1
@nop1:
    ; boucle : tries < 5 && frac && frac < 256
    lda #0
    sta TRIES
@loop:
    lda TRIES
    cmp #5
    bcc :+
    jmp @done
:   lda FRAC+1
    beq :+
    jmp @done           ; frac >= 256
:   lda FRAC
    bne :+
    jmp @done           ; frac == 0
:
    ; tn = (frac * T) >> 8
    lda FRAC
    ldx T
    jsr mul8            ; p16 = A * X
    lda p16+1
    sta TN
    lda p1v
    sta zn
    lda p1v+1
    sta zn+1
    ; p2 = (((u16)grav * tn) >> 3) * (u16)(T - tn)
    lda GRAV
    ldx TN
    jsr mul8
    ldx #3
@sh3:
    lsr p16+1
    ror p16
    dex
    bne @sh3
    lda p16
    sta m16
    lda p16+1
    sta m16+1
    sec
    lda T
    sbc TN
    tax
    jsr mul16x8
    ; zn = p1 + p2
    clc
    lda zn
    adc p16
    sta zn
    lda zn+1
    adc p16+1
    sta zn+1
    ; zn >= ZN_MIN (signé) : fin
    lda zn
    cmp #<ZN_MIN
    lda zn+1
    sbc #>ZN_MIN
    bvc :+
    eor #$80
:   bpl @done
    ; T = (u8)(T + (T >> 3) + 3)
    lda T
    lsr a
    lsr a
    lsr a
    sec                 ; (+ 1, puis + 2)
    adc T
    clc
    adc #2
    sta T
    inc TRIES
    jmp @loop
@done:
    ; bvz = (s16)(((u16)grav * T) >> 1) - bz / T
    lda _bz
    sta NUM
    lda _bz+1
    sta NUM+1
    jsr sdiv8           ; q16 = NUM / T (signé, vers zéro)
    lda GRAV
    ldx T
    jsr mul8
    lsr p16+1
    ror p16
    sec
    lda p16
    sbc q16
    sta _bvz
    lda p16+1
    sbc q16+1
    sta _bvz+1
    ; bvx = (tx * 64 - bx) / T
    lda TX
    sta NUM
    lda TX+1
    sta NUM+1
    jsr shl6
    sec
    lda NUM
    sbc _bx
    sta NUM
    lda NUM+1
    sbc _bx+1
    sta NUM+1
    jsr sdiv8
    lda q16
    sta _bvx
    lda q16+1
    sta _bvx+1
    ; bvy = (ty * 64 - by) / T
    lda TY
    sta NUM
    lda TY+1
    sta NUM+1
    jsr shl6
    sec
    lda NUM
    sbc _by
    sta NUM
    lda NUM+1
    sbc _by+1
    sta NUM+1
    jsr sdiv8
    lda q16
    sta _bvy
    lda q16+1
    sta _bvy+1
    ; état de la balle
    lda GRAV
    sta _bgrav
    lda TX
    sta _land_x
    lda TX+1
    sta _land_x+1
    lda TY
    sta _land_y
    lda TY+1
    sta _land_y+1
    lda #0
    sta _bounces
    sta _b_netcord
    lda #1
    sta _b_live
    rts

; NUM <<= 6
shl6:
    ldx #6
:   asl NUM
    rol NUM+1
    dex
    bne :-
    rts

; p16 = A * X (8 x 8 -> 16)
mul8:
    sta m16
    lda #0
    sta m16+1
; p16 = m16 * X (16 x 8 -> 16 bits bas) ; s'arrête dès que le
; multiplicateur n'a plus de bit à 1
mul16x8:
    lda #0
    sta p16
    sta p16+1
    txa
    beq @z
@m:
    lsr a
    tax
    bcc :+
    clc
    lda p16
    adc m16
    sta p16
    lda p16+1
    adc m16+1
    sta p16+1
:   asl m16
    rol m16+1
    txa
    bne @m
@z:
    rts

; q16 = NUM / DIV (16 / 16 non signés), DIV non nul
udiv16:
    lda #0
    sta p16             ; reste
    sta p16+1
    ldx #16
@d:
    asl NUM
    rol NUM+1
    rol p16
    rol p16+1
    sec
    lda p16
    sbc DIV
    tay
    lda p16+1
    sbc DIV+1
    bcc :+
    sta p16+1
    sty p16
    inc NUM             ; (bit du quotient)
:   dex
    bne @d
    lda NUM
    sta q16
    lda NUM+1
    sta q16+1
    rts

; q16 = NUM / T (NUM signé 16 bits, T de 1 à 255), troncature vers zéro
sdiv8:
    lda NUM+1
    sta neg
    bpl :+
    sec
    lda #0
    sbc NUM
    sta NUM
    lda #0
    sbc NUM+1
    sta NUM+1
:   lda NUM+1           ; octet haut plus petit que T : quotient haut nul,
    cmp T               ; 8 tours seulement, le reste part de l'octet haut
    bcs @full
    ldx NUM             ; (octet bas en haut, octet bas à zéro : ses bits
    stx NUM+1           ; passent dans le reste ; le quotient se forme
    ldx #0              ; dans l'octet bas, l'octet haut finit à zéro)
    stx NUM
    ldx #8
    bne @d
@full:
    lda #0              ; reste (9 bits : retenue)
    ldx #16
@d:
    asl NUM
    rol NUM+1
    rol a
    bcs @sub            ; reste >= 256 : toujours >= T
    cmp T
    bcc @no
@sub:
    sbc T
    inc NUM
@no:
    dex
    bne @d
    lda neg
    bpl @p
    sec
    lda #0
    sbc NUM
    sta q16
    lda #0
    sbc NUM+1
    sta q16+1
    rts
@p:
    lda NUM
    sta q16
    lda NUM+1
    sta q16+1
    rts

; ---------------------------------------------------------------------------
; s8 __fastcall__ rnd_spread(u8 spread) : rand8() % (2 spread + 1) - spread
; (0 si spread = 0) ; X = extension du signe, comme le C
_rnd_spread:
    cmp #0
    bne :+
    tax
    rts
:   sta tmp3            ; spread
    asl a
    clc
    adc #1              ; k = (u8)(2 spread + 1)
    sta tmp4
    jsr _rand8          ; (A ; tmp3 et tmp4 ne sont pas touchés par rand8)
    ; A % k (8 bits)
    ldx #8
    sta tmp2
    lda #0
@d:
    asl tmp2
    rol a
    bcs @s
    cmp tmp4
    bcc @n
@s:
    sbc tmp4
@n:
    dex
    bne @d
    ; (s16)(reste) - spread, puis octet bas et signe
    sec
    sbc tmp3
    ldx #0
    cmp #$80
    bcc :+
    dex
:   rts


; ---------------------------------------------------------------------------
; u8 __fastcall__ can_hit(u8 p) : le joueur p peut-il frapper la balle ?
; (même logique que l'ancienne version en C, gamefix.c ; positions en
; pixels : PX(v) = v >> 6, décalage arithmétique)
MS_RALLY = 2
CTRL_CPU = 2
CFG_CTRL = 2
CFG_LEVEL = 10
CP    = tmp1            ; joueur
CP2   = tmp2            ; joueur x 2
PXL   = ptr1            ; résultat de px (16 bits)
PXB   = ptr2            ; PX(by)

; PXL = (s16)(A:X) >> 6  (A octet bas, X octet haut)
px6:
    sta PXL
    stx PXL+1
    txa
    asl a               ; (retenue : signe)
    lda #0
    adc #$FF            ; signe : $00 si positif, $FF si négatif
    eor #$FF
    sta tmp3
    ; (S:haut:bas) << 2, puis (S:haut) = résultat
    asl PXL
    rol PXL+1
    rol tmp3
    asl PXL
    rol PXL+1
    rol tmp3
    lda PXL+1
    sta PXL
    lda tmp3
    sta PXL+1
    rts

_can_hit:
    sta CP
    asl a
    sta CP2
    ; ms == MS_RALLY && b_live && hitter != t
    lda _ms
    cmp #MS_RALLY
    bne @na
    lda _b_live
    beq @na
    lda CP
    and #1
    cmp _hitter
    beq @na
    ; bounces <= 1
    lda _bounces
    cmp #2
    bcs @na
    ; camp de la balle : (PX(by) < NET_Y) == (t ^ sc_swap)
    lda _by
    ldx _by+1
    jsr px6
    lda PXL
    sta PXB
    lda PXL+1
    sta PXB+1
    lda PXB
    cmp #<NET_Y
    lda PXB+1
    sbc #>NET_Y
    bvc :+
    eor #$80
:   asl a               ; retenue : 1 si PX(by) < NET_Y
    lda #0
    rol a
    sta tmp4
    lda CP
    and #1
    eor _sc_swap
    cmp tmp4
    bne @na
    ; service : seulement après le rebond
    lda _b_serve
    beq :+
    lda _bounces
    beq @na
:
    ; dy = PX(by) - PX(ply[p]) dans [-15, 10]
    ldy CP2
    lda _ply,y
    ldx _ply+1,y
    jsr px6
    sec
    lda PXB
    sbc PXL
    tax
    lda PXB+1
    sbc PXL+1
    ; (A:X) = dy
    bmi @dyneg
    bne @na             ; >= 256
    cpx #11
    bcs @na
    bcc @dx
@dyneg:
    cmp #$FF
    bne @na
    cpx #<(-15)
    bcs @dx
@na:
    lda #0
    tax
    rts
@dx:
    ; dx = PX(bx) - PX(plx[p]) dans [-22, 22]
    ldy CP2
    lda _plx,y
    ldx _plx+1,y
    jsr px6
    lda PXL
    sta PXB             ; (PXB : PX(plx[p]))
    lda PXL+1
    sta PXB+1
    lda _bx
    ldx _bx+1
    jsr px6
    sec
    lda PXL
    sbc PXB
    tax
    lda PXL+1
    sbc PXB+1
    bmi @dxneg
    bne @nb
    cpx #23
    bcs @nb
    bcc @z
@dxneg:
    cmp #$FF
    bne @nb
    cpx #<(-22)
    bcs @z
@nb:
    lda #0
    tax
    rts
@z:
    ; balle haute : bz > 40 x 64
    lda #<(40 * 64)
    cmp _bz
    lda #>(40 * 64)
    sbc _bz+1
    bvc :+
    eor #$80
:   bpl @yes            ; 2560 - bz >= 0 : bz <= 2560
    ; bz > 62 x 64 : trop haute
    lda #<(62 * 64)
    cmp _bz
    lda #>(62 * 64)
    sbc _bz+1
    bvc :+
    eor #$80
:   bmi @no
    lda _bounces
    bne @yes
    ; avant le rebond (smash sauté) : |PX(ply[p]) - NET_Y| <= 52 (3.94e ; avant : 70)
    ldy CP2
    lda _ply,y
    ldx _ply+1,y
    jsr px6
    sec
    lda PXL
    sbc #<NET_Y
    tax
    lda PXL+1
    sbc #>NET_Y
    bpl :+
    ; négatif : on prend l'opposé
    sta tmp3
    txa
    eor #$FF
    clc
    adc #1
    tax
    lda tmp3
    eor #$FF
    adc #0
:   bne @no             ; >= 256
    cpx #53             ; (3.94e : 52 px du filet au plus, juste derrière la ligne de service ; avant : 70,
    bcs @no             ;  presque au fond : un lob se smashait en sautant du milieu du court)
    ; ordinateur : seulement au niveau expert
    ldy CP
    lda _cfg+CFG_CTRL,y
    cmp #CTRL_CPU
    bne @yes
    lda _cfg+CFG_LEVEL,y
    cmp #2
    bne @no
@yes:
    lda #1
    ldx #0
    rts
@no:
    lda #0
    tax
    rts


; ---------------------------------------------------------------------------
; (3.12) appels d'une autre banque : la banque et la fonction passent par la
; page zéro (macros bank_call et far_call, runtime.h) au lieu de la pile du
; C : une quarantaine de cycles de moins par appel (une dizaine par trame)
; void __fastcall__ bank_call1(void (*fn)(void)) ; banque dans bc_bank
_bank_call1:
    sta _fc_fn
    stx _fc_fn+1
    lda _cur_bank
    pha
    lda _bc_bank
    jsr _set_bank
    jsr @go
    pla
    jmp _set_bank
@go:
    jmp (_fc_fn)

; u16 __fastcall__ far_call1(u16 arg) ; banque dans fc_bank, fonction dans fc_fn
_far_call1:
    sta fc_arg
    stx fc_arg+1
    lda _cur_bank
    pha
    lda _fc_bank
    jsr _set_bank
    lda fc_arg
    ldx fc_arg+1
    jsr @go
    sta fc_arg
    stx fc_arg+1
    pla
    jsr _set_bank
    lda fc_arg
    ldx fc_arg+1
    rts
@go:
    jmp (_fc_fn)

; s16 __fastcall__ iabs(s16 v)
_iabs:
    cpx #$80
    bcc @p
    eor #$FF
    clc
    adc #1
    pha
    txa
    eor #$FF
    adc #0
    tax
    pla
@p:
    rts


; ---------------------------------------------------------------------------
; void __fastcall__ clamp_player(u8 p) : bornes du joueur p ; le serveur
; reste derrière sa ligne pendant la mise en place
; (même calcul que clamp_player en C, game.c) : x de 48 à 208 px ; y de
; son côté du filet ; positions en 1/64 de pixel
MS_SERVE = 0
CFG_DOUBLES = 1
CL_YMIN = ptr1
CL_YMAX = ptr2
.macro SCMP_LT addr, val        ; N à 1 si (s16)addr,y < val
    lda addr,y
    cmp #<(val)
    lda addr+1,y
    sbc #>(val)
    bvc :+
    eor #$80
:
.endmacro
_clamp_player:
    sta tmp1
    ; serveur pendant la mise en place : ms == MS_SERVE et p == server_p()
    ; (server_p : sc_server, plus 2 x srv_slot[sc_server] en double)
    ldx #0
    lda _ms
    cmp #MS_SERVE
    bne @nsrv
    ldy _sc_server
    lda _cfg+CFG_DOUBLES
    beq :+
    lda _srv_slot,y
    asl a
:   clc
    adc _sc_server
    cmp tmp1
    bne @nsrv
    ldx #1
@nsrv:
    stx tmp2
    lda tmp1
    asl a
    tay
    ; x : 48 à 208 px
    SCMP_LT _plx, 48 * 64
    bpl @xhi
    lda #<(48 * 64)
    sta _plx,y
    lda #>(48 * 64)
    sta _plx+1,y
    jmp @y
@xhi:
    lda #<(208 * 64)            ; 208 x 64 - plx < 0 : trop à droite
    cmp _plx,y
    lda #>(208 * 64)
    sbc _plx+1,y
    bvc :+
    eor #$80
:   bpl @y
    lda #<(208 * 64)
    sta _plx,y
    lda #>(208 * 64)
    sta _plx+1,y
@y:
    ; côté : (p & 1) ^ sc_swap ; 0 en bas
    lda tmp1
    and #1
    eor _sc_swap
    bne @top
    lda #<((NET_Y + 10) * 64)
    sta CL_YMIN
    lda #>((NET_Y + 10) * 64)
    sta CL_YMIN+1
    lda #<(228 * 64)
    sta CL_YMAX
    lda #>(228 * 64)
    sta CL_YMAX+1
    lda tmp2
    beq @clampy
    lda #<(222 * 64)            ; serveur : derrière sa ligne de fond (BOT_BASE + 6)
    sta CL_YMIN
    lda #>(222 * 64)
    sta CL_YMIN+1
    jmp @clampy
@top:
    lda #<(30 * 64)
    sta CL_YMIN
    lda #>(30 * 64)
    sta CL_YMIN+1
    lda #<((NET_Y - 6) * 64)
    sta CL_YMAX
    lda #>((NET_Y - 6) * 64)
    sta CL_YMAX+1
    lda tmp2
    beq @clampy
    lda #<(47 * 64)             ; (TOP_BASE - 1)
    sta CL_YMAX
    lda #>(47 * 64)
    sta CL_YMAX+1
@clampy:
    lda _ply,y
    cmp CL_YMIN
    lda _ply+1,y
    sbc CL_YMIN+1
    bvc :+
    eor #$80
:   bpl @yhi
    lda CL_YMIN
    sta _ply,y
    lda CL_YMIN+1
    sta _ply+1,y
    rts
@yhi:
    lda CL_YMAX
    cmp _ply,y
    lda CL_YMAX+1
    sbc _ply+1,y
    bvc :+
    eor #$80
:   bpl @ok
    lda CL_YMAX
    sta _ply,y
    lda CL_YMAX+1
    sta _ply+1,y
@ok:
    rts

; ---------------------------------------------------------------------------
; Tables du générateur aléatoire (rand8, crt0.s) : les 8 pas du registre à
; décalage de Galois (16 bits, retour $39 sur l'octet bas) en une fois.
; Après 8 pas : bas = rnd_tl[haut] ; haut = bas ^ rnd_th[haut] (linéarité,
; vérifiée sur les 65 536 états par tools/../gen : identique à la boucle).
; ----------------------------------------------------------------------
; void center14(char *dst, const char *s) : ligne d'annonce de 14 caractères,
; texte centré (version C jusqu'à la 3.74, gamefix.c). (3.75) Centrage en
; demi-cases : un « ! » final n'occupe que le milieu de sa case, la ligne
; « AMORTIE ! » partait donc d'une demi-case trop à gauche.
; décalage = (29 - 2 n [+ 1 si « ! » final]) / 4
; ----------------------------------------------------------------------
_center14:
    sta ptr2
    stx ptr2+1                  ; s
    jsr popax
    sta ptr1
    stx ptr1+1                  ; dst
    ldy #0
    lda #29
    sta tmp1
@n: lda (ptr2),y                ; longueur n (14 au plus)
    beq @e
    cpy #14
    beq @e
    iny
    dec tmp1
    dec tmp1
    bne @n                      ; (toujours : tmp1 reste impair)
@e: sty tmp3
    dey                         ; (texte vide : lit s[255], sans effet : 29 ou 30, même case)
    lda (ptr2),y
    cmp #'!'
    bne :+
    inc tmp1
:   ldy #13                     ; 14 espaces
    lda #' '
:   sta (ptr1),y
    dey
    bpl :-
    lda tmp1                    ; dst += décalage
    lsr a
    lsr a
    clc
    adc ptr1
    sta ptr1
    bcc :+
    inc ptr1+1
:   ldy tmp3                    ; puis le texte
    beq @r
:   dey
    lda (ptr2),y
    sta (ptr1),y
    tya
    bne :-
@r: rts

.segment "RODATA"
rnd_tl:
    .byte $00, $39, $72, $4B, $E4, $DD, $96, $AF, $C8, $F1, $BA, $83, $2C, $15, $5E, $67
    .byte $90, $A9, $E2, $DB, $74, $4D, $06, $3F, $58, $61, $2A, $13, $BC, $85, $CE, $F7
    .byte $20, $19, $52, $6B, $C4, $FD, $B6, $8F, $E8, $D1, $9A, $A3, $0C, $35, $7E, $47
    .byte $B0, $89, $C2, $FB, $54, $6D, $26, $1F, $78, $41, $0A, $33, $9C, $A5, $EE, $D7
    .byte $40, $79, $32, $0B, $A4, $9D, $D6, $EF, $88, $B1, $FA, $C3, $6C, $55, $1E, $27
    .byte $D0, $E9, $A2, $9B, $34, $0D, $46, $7F, $18, $21, $6A, $53, $FC, $C5, $8E, $B7
    .byte $60, $59, $12, $2B, $84, $BD, $F6, $CF, $A8, $91, $DA, $E3, $4C, $75, $3E, $07
    .byte $F0, $C9, $82, $BB, $14, $2D, $66, $5F, $38, $01, $4A, $73, $DC, $E5, $AE, $97
    .byte $80, $B9, $F2, $CB, $64, $5D, $16, $2F, $48, $71, $3A, $03, $AC, $95, $DE, $E7
    .byte $10, $29, $62, $5B, $F4, $CD, $86, $BF, $D8, $E1, $AA, $93, $3C, $05, $4E, $77
    .byte $A0, $99, $D2, $EB, $44, $7D, $36, $0F, $68, $51, $1A, $23, $8C, $B5, $FE, $C7
    .byte $30, $09, $42, $7B, $D4, $ED, $A6, $9F, $F8, $C1, $8A, $B3, $1C, $25, $6E, $57
    .byte $C0, $F9, $B2, $8B, $24, $1D, $56, $6F, $08, $31, $7A, $43, $EC, $D5, $9E, $A7
    .byte $50, $69, $22, $1B, $B4, $8D, $C6, $FF, $98, $A1, $EA, $D3, $7C, $45, $0E, $37
    .byte $E0, $D9, $92, $AB, $04, $3D, $76, $4F, $28, $11, $5A, $63, $CC, $F5, $BE, $87
    .byte $70, $49, $02, $3B, $94, $AD, $E6, $DF, $B8, $81, $CA, $F3, $5C, $65, $2E, $17
rnd_th:
    .byte $00, $00, $00, $00, $00, $00, $00, $00, $01, $01, $01, $01, $01, $01, $01, $01
    .byte $03, $03, $03, $03, $03, $03, $03, $03, $02, $02, $02, $02, $02, $02, $02, $02
    .byte $07, $07, $07, $07, $07, $07, $07, $07, $06, $06, $06, $06, $06, $06, $06, $06
    .byte $04, $04, $04, $04, $04, $04, $04, $04, $05, $05, $05, $05, $05, $05, $05, $05
    .byte $0E, $0E, $0E, $0E, $0E, $0E, $0E, $0E, $0F, $0F, $0F, $0F, $0F, $0F, $0F, $0F
    .byte $0D, $0D, $0D, $0D, $0D, $0D, $0D, $0D, $0C, $0C, $0C, $0C, $0C, $0C, $0C, $0C
    .byte $09, $09, $09, $09, $09, $09, $09, $09, $08, $08, $08, $08, $08, $08, $08, $08
    .byte $0A, $0A, $0A, $0A, $0A, $0A, $0A, $0A, $0B, $0B, $0B, $0B, $0B, $0B, $0B, $0B
    .byte $1C, $1C, $1C, $1C, $1C, $1C, $1C, $1C, $1D, $1D, $1D, $1D, $1D, $1D, $1D, $1D
    .byte $1F, $1F, $1F, $1F, $1F, $1F, $1F, $1F, $1E, $1E, $1E, $1E, $1E, $1E, $1E, $1E
    .byte $1B, $1B, $1B, $1B, $1B, $1B, $1B, $1B, $1A, $1A, $1A, $1A, $1A, $1A, $1A, $1A
    .byte $18, $18, $18, $18, $18, $18, $18, $18, $19, $19, $19, $19, $19, $19, $19, $19
    .byte $12, $12, $12, $12, $12, $12, $12, $12, $13, $13, $13, $13, $13, $13, $13, $13
    .byte $11, $11, $11, $11, $11, $11, $11, $11, $10, $10, $10, $10, $10, $10, $10, $10
    .byte $15, $15, $15, $15, $15, $15, $15, $15, $14, $14, $14, $14, $14, $14, $14, $14
    .byte $16, $16, $16, $16, $16, $16, $16, $16, $17, $17, $17, $17, $17, $17, $17, $17

; ---------------------------------------------------------------------------
; (3.14) u8 dive_scan(void) : boucle de prédiction de dive_try (banque 13,
; shots.c) : la balle avance de (bvx, bvy) par trame jusqu'à être frappable
; en profondeur pour le joueur sh_p (ply - 14 px < y < ply + 9 px) ; rend le
; nombre de trames n (13 : pas avant 12 trames) et x dans dv_x. En C, près de
; 150 cycles par trame prédite.
.export _dive_scan
.import _sh_p
; (temporaires de page zéro de launch, libres pendant dive_try)
_dv_x = q16
dv_y  = m16
dv_lo = p16
dv_hi = zn
.segment "BANK13"
_dive_scan:
        lda _sh_p
        asl a
        tay
        lda _ply,y
        sec
        sbc #<(14*64)
        sta dv_lo
        lda _ply+1,y
        sbc #>(14*64)
        sta dv_lo+1
        lda _ply,y
        clc
        adc #<(9*64)
        sta dv_hi
        lda _ply+1,y
        adc #>(9*64)
        sta dv_hi+1
        lda _bx
        sta _dv_x
        lda _bx+1
        sta _dv_x+1
        lda _by
        sta dv_y
        lda _by+1
        sta dv_y+1
        ldx #0
@l:     lda dv_lo               ; lo < y ?
        cmp dv_y
        lda dv_lo+1
        sbc dv_y+1
        bvc :+
        eor #$80
:       bpl @no
        lda dv_y                ; y < hi ?
        cmp dv_hi
        lda dv_y+1
        sbc dv_hi+1
        bvc :+
        eor #$80
:       bmi @hit
@no:    cpx #12
        beq @fail
        inx
        lda _dv_x
        clc
        adc _bvx
        sta _dv_x
        lda _dv_x+1
        adc _bvx+1
        sta _dv_x+1
        lda dv_y
        clc
        adc _bvy
        sta dv_y
        lda dv_y+1
        adc _bvy+1
        sta dv_y+1
        jmp @l
@hit:   txa
        ldx #0
        rts
@fail:  lda #13
        ldx #0
        rts

; ---------------------------------------------------------------------------
; (3.14) void dive_try(void) : décision et départ du plongeon (banque 13 ;
; ancienne version C dans shots.c, commentaires d'origine là-bas). Même
; ordre des tests et des appels (rand8 seulement quand la balle est hors de
; course mais à portée de plongeon), au bit près. En C : environ 700 cycles
; pour ne rien faire, jusqu'à 7 500 avec la prédiction.
.export _dive_try
.import _b_live, _sh_short, _sh_pad, _npl, _dive_t, _dive_f, _pl_jump
.import _srv_canon, _dive_canon, _pl_state, _pl_moving, _sfx_swing
.importzp _ai_tick
DT_RALLY = 2
DT_LV    = 10                   ; cfg.level
.segment "BANK13"
dt_spd: .byte 74, 86, 110, 132  ; comme ai_speed (game.c)
dt_p:   .byte 40, 120, 220, 240

; A, X (s16) >> 6 arithmétique (PX) : tmp1 (bas), tmp2 (haut) ; utilise Y
.macro ASR6 lo, hi
        lda hi
        sta tmp1
        ldy #0
        cmp #$80
        bcc :+
        dey
:       sty tmp2
        lda lo
        asl a
        rol tmp1
        rol tmp2
        asl a
        rol tmp1
        rol tmp2
.endmacro
; signé : bmi si a < b (16 bits)
.macro SLT16 a1, b1
        lda a1
        cmp b1
        lda a1+1
        sbc b1+1
        bvc :+
        eor #$80
:
.endmacro
; tmp : ply[p] + k (16 bits) dans dst
.macro PLYK dst, k
        lda _ply,y
        clc
        adc #<(k)
        sta dst
        lda _ply+1,y
        adc #>(k)
        sta dst+1
.endmacro

dt_ret: rts
_dive_try:
        lda #0
        sta _sh_short
        lda _ms
        cmp #DT_RALLY
        bne dt_ret
        lda _b_live
        beq dt_ret
        ldx _sh_p
        txa
        and #1
        cmp _hitter
        beq dt_ret
        lda _bounces
        cmp #2
        bcs dt_ret
        lda _dive_t,x
        bne dt_ret
        lda _pl_jump,x
        bne dt_ret
        lda _b_serve
        beq :+
        lda _bounces
        beq dt_ret
:       lda #<(36*64)           ; bz > 36 px
        cmp _bz
        lda #>(36*64)
        sbc _bz+1
        bvc :+
        eor #$80
:       bmi dt_ret
        lda _sh_pad
        cmp #$FF
        bne dt_hum
        ldy #1
        lda _npl
        cmp #4
        bne :+
        ldy #3
:       sty tmp1
        txa
        eor _ai_tick
        and tmp1
        bne dt_ret
        jmp dt_hum
dt_r0:  rts
dt_hum:   lda #0                  ; cn : retour d'un service canon
        ldy _srv_canon
        beq :+
        ldy _b_serve
        beq :+
        lda #1
:       sta tmp4
        txa
        asl a
        tay                     ; Y = 2p
        PLYK ptr1, 56*64        ; y > py + 56 px : loin
        SLT16 ptr1, _by
        bmi dt_r0
        PLYK ptr1, -60*64       ; y < py - 60 px
        SLT16 _by, ptr1
        bmi dt_r0
        PLYK ptr1, -14*64       ; y <= py - 14 px et bvy <= 0 : s'éloigne
        SLT16 ptr1, _by
        bmi :+
        lda _bvy+1
        bmi dt_r0
        ora _bvy
        beq dt_r0
:       PLYK ptr1, 9*64         ; y >= py + 9 px et bvy >= 0
        SLT16 _by, ptr1
        bmi :+
        lda _bvy+1
        bmi :+
        rts
:       jsr _dive_scan
        cmp #13
        bcc :+
        rts
:
        sta tmp3                ; n
        ; d = PX(x) - PX(plx[p]) ; a = |d|
        ASR6 _dv_x, _dv_x+1
        lda tmp1
        sta ptr2
        lda tmp2
        sta ptr2+1
        lda _sh_p
        asl a
        tay
        lda _plx,y
        sta ptr1
        lda _plx+1,y
        sta ptr1+1
        ASR6 ptr1, ptr1+1
        lda ptr2
        sec
        sbc tmp1
        sta ptr2                ; d
        lda ptr2+1
        sbc tmp2
        sta ptr2+1
        bpl :+
        lda #0                  ; |d|
        sec
        sbc ptr2
        sta ptr3
        lda #0
        sbc ptr2+1
        jmp :++
:       lda ptr2
        sta ptr3
        lda ptr2+1
:       bne dt_ret2             ; |d| >= 256 : ni course ni plongeon
        ldx _sh_p
        lda _sh_pad
        cmp #$FF
        beq dt_cpu
        ; humain : 22 + n/2 < a < (cn ? 54 : 46)
        lda tmp3
        lsr a
        clc
        adc #22
        cmp ptr3
        bcs dt_ret2
        lda #46
        ldy tmp4
        beq :+
        lda #54
:       cmp ptr3
        bcc dt_ret2
        beq dt_ret2
        jmp dt_go
dt_ret2: rts
dt_cpu:   lda _cfg+DT_LV,x
        sta ptr4                ; lv
        lda _bounces            ; balle qui va sortir : on la laisse
        bne dt_in
        ldy #<(52)
        lda #<(204)
        ldx _cfg+CFG_DOUBLES
        bne :+
        ldy #<(72)
        lda #<(184)
:       sty ptr1
        sta ptr1+1
        lda _land_x+1
        bne dt_r1             ; < 0 ou > 255
        lda _land_x
        cmp ptr1
        bcc dt_r1
        lda ptr1+1
        cmp _land_x
        bcc dt_r1
        lda _land_y+1
        bne dt_r1
        lda _land_y
        cmp #45
        bcc dt_r1
        cmp #219+1
        bcs dt_r1
        jmp dt_in
dt_r1:  rts
dt_in:    ; run = 22 + ((ai_spd[lv] * n * 3) >> 8)
        ldy ptr4
        lda dt_spd,y
        sta ptr1                ; v
        lda #0
        sta ptr1+1
        sta sreg
        sta sreg+1              ; produit v * 3n (16 bits)
        lda tmp3
        sta ptr4+1
        asl a
        adc ptr4+1              ; 3n (36 au plus)
        sta ptr4+1
dt_mul:   lsr ptr4+1
        bcc :+
        lda sreg
        clc
        adc ptr1
        sta sreg
        lda sreg+1
        adc ptr1+1
        sta sreg+1
:       asl ptr1
        rol ptr1+1
        lda ptr4+1
        bne dt_mul
        lda sreg+1
        clc
        adc #22
        cmp ptr3                ; a > run ?
        bcs dt_ret3
        ; reach = n > 2 ? 24 + 3 (n - 2) : 24 ; 42 au plus ; + 8 (canon)
        lda #24
        ldy tmp3
        cpy #3
        bcc :+
        tya
        sta ptr1
        asl a
        adc ptr1                ; 3n
        clc
        adc #18                 ; 24 + 3n - 6
        cmp #43
        bcc :+
        lda #42
:       ldy tmp4
        beq :+
        clc
        adc #8
:       cmp ptr3                ; a <= reach ?
        bcc dt_ret3
        jsr _rand8
        ldy tmp4
        beq :+
        cmp #250
        bcs dt_ret3
        jmp dt_go
:       ldy ptr4
        cmp dt_p,y
        bcs dt_ret3
dt_go:  ldx _sh_p
        lda tmp4
        beq :+
        inx
        stx _dive_canon
        dex
:       lda #42
        sta _dive_t,x
        lda ptr2+1              ; d < 0
        asl a
        lda #0
        rol a
        sta _dive_f,x
        lda #0
        sta _pl_state,x
        sta _pl_moving,x
        jsr _sfx_swing
        lda #1
        sta _sh_short
dt_ret3: rts

; ---------------------------------------------------------------------------
; (3.14) s16 __fastcall__ mulfrac(s16 v, u8 k) : ((v >> 3) * k) >> 5, avec
; le produit tronqué à 16 bits comme en C (banque fixe ; l'ancienne version
; C de gamefix.c appelait la multiplication 16 x 16 générique : ~500 cycles)
.export _mulfrac
.segment "BANK0"             ; (3.32 : appelée seulement par game.c, banque 0 : place en banque fixe)
_mulfrac:
        tax                     ; X = k
        ldy #0
        lda (sp),y
        sta m16
        iny
        lda (sp),y
        cmp #$80                ; v >> 3 (arithmétique)
        ror a
        ror m16
        cmp #$80
        ror a
        ror m16
        cmp #$80
        ror a
        ror m16
        sta m16+1
        ; (3.32) k > 128 (frottement, restitution : presque toujours) :
        ; a * k = (a << 8) - a * (256 - k) sur 16 bits, même résultat au bit
        ; près, en 2 à 4 étapes au lieu de 8
        cpx #129
        bcc @mdir
        lda m16
        pha                     ; a (octet bas)
        txa
        eor #$FF
        tax
        inx                     ; X = 256 - k
        jsr mul16x8
        sec
        lda #0
        sbc p16
        sta p16
        pla
        sbc p16+1
        sta p16+1
        jmp @mdone
@mdir:  jsr mul16x8
@mdone:
        lda sp                  ; v dépilé
        clc
        adc #2
        sta sp
        bcc :+
        inc sp+1
:       lda p16+1               ; >> 5 (arithmétique)
        ldy #5
:       cmp #$80
        ror a
        ror p16
        dey
        bne :-
        tax
        lda p16
        rts

; ---------------------------------------------------------------------------
; (3.14) void bounce_fix(void) : balle ramenée au point de contact avec le
; sol (banque 20 ; ancienne version C dans train.c, même calcul) :
; t = (-bz << 6) / -bvz (64 au plus), puis bx, by -= (v x t) >> 6.
.export _bounce_fix
.segment "BANK20"
_bounce_fix:
        lda _bz+1
        bmi :+
        rts
:       lda _bvz+1
        bmi :+
        rts
:
        sec                     ; NUM = (-bz) << 6 (16 bits)
        lda #0
        sbc _bz
        sta NUM
        lda #0
        sbc _bz+1
        ldx #6
:       asl NUM
        rol a
        dex
        bne :-
        sta NUM+1
        sec                     ; DIV = -bvz
        lda #0
        sbc _bvz
        sta DIV
        lda #0
        sbc _bvz+1
        sta DIV+1
        ; (3.32) t est plafonné à 64 : seuls les 7 derniers bits du quotient
        ; comptent. R = NUM >> 7 (9 bits) : si R >= DIV, le quotient vaut 128
        ; ou plus (t = 64) ; sinon, 7 étapes de division au lieu de 16
        ; (udiv16 : environ 760 cycles par rebond ; ici environ 300)
        lda NUM                 ; B = bits 6..0 de NUM, en haut
        asl a
        sta tmp3
        lda NUM+1
        rol a                   ; R_lo = (NUM_hi << 1) | (NUM_lo >> 7)
        sta p16
        lda #0
        rol a                   ; R_hi = NUM_hi >> 7
        sta p16+1
        lda p16
        cmp DIV
        lda p16+1
        sbc DIV+1
        bcs @t64                ; quotient >= 128
        lda #0
        sta q16
        ldx #7
@dv:    asl tmp3
        rol p16
        rol p16+1
        asl q16
        sec
        lda p16
        sbc DIV
        tay
        lda p16+1
        sbc DIV+1
        bcc :+
        sta p16+1
        sty p16
        inc q16
:       dex
        bne @dv
        lda q16
        cmp #65
        bcc :+
@t64:   lda #64
:       sta tmp3                ; t
        lda _bvx
        sta m16
        lda _bvx+1
        sta m16+1
        ldx tmp3
        jsr mul16x8
        ASR6 p16, p16+1
        sec
        lda _bx
        sbc tmp1
        sta _bx
        lda _bx+1
        sbc tmp2
        sta _bx+1
        lda _bvy
        sta m16
        lda _bvy+1
        sta m16+1
        ldx tmp3
        jsr mul16x8
        ASR6 p16, p16+1
        sec
        lda _by
        sbc tmp1
        sta _by
        lda _by+1
        sbc tmp2
        sta _by+1
        rts

; ---------------------------------------------------------------------------
; (3.14) s16 __fastcall__ px6(s16 v) : v >> 6 arithmétique (macro PX de
; game.c : conversion en pixels), sans les boucles d'asrax4 + asrax2
.export _px6
.segment "CODE"
_px6:
        stx tmp1
        ldy #0
        cpx #$80
        bcc :+
        dey
:       sty tmp2
        asl a
        rol tmp1
        rol tmp2
        asl a
        rol tmp1
        rol tmp2
        lda tmp1
        ldx tmp2
        rts

; ---------------------------------------------------------------------------
; (3.43) u16 pct16(u16 a, u16 b) : (u16)((a * 100) / b), 0 si b = 0
; (pourcentages des statistiques de carrière, menuart.c). Avant en C sur
; 32 bits : la multiplication et la division longues de la bibliothèque
; (lmul, ludiv, lpush) occupaient la banque fixe pour ce seul calcul.
; Produit sur 24 bits (a * 100 < 2^23), division restauratrice 24 / 16.
.segment "CODE"
.export _pct16
.import incsp2
_pct16:
        sta ptr4                ; b
        stx ptr4+1
        ldy #0
        lda (sp),y
        sta ptr1                ; a
        iny
        lda (sp),y
        sta ptr1+1
        jsr incsp2
        lda ptr4
        ora ptr4+1
        bne :+
        tax
        rts
:       ; n = a * 100 = a * 4 + a * 32 + a * 64 (24 bits : ptr1, ptr2)
        lda #0
        sta ptr2
        ldx #2
:       asl ptr1                ; a * 4
        rol ptr1+1
        rol ptr2
        dex
        bne :-
        lda ptr1                ; acc = a * 4
        sta tmp1
        lda ptr1+1
        sta tmp2
        lda ptr2
        sta tmp3
        ldx #3                  ; a * 32
:       asl ptr1
        rol ptr1+1
        rol ptr2
        dex
        bne :-
        jsr @add
        asl ptr1                ; a * 64
        rol ptr1+1
        rol ptr2
        jsr @add
        lda tmp1                ; n
        sta ptr1
        lda tmp2
        sta ptr1+1
        lda tmp3
        sta ptr2
        ; division : quotient dans n, reste dans ptr3
        lda #0
        sta ptr3
        sta ptr3+1
        ldx #24
@d:     asl ptr1
        rol ptr1+1
        rol ptr2
        rol ptr3
        rol ptr3+1
        bcs @sub                ; reste sur 17 bits : forcément >= b
        lda ptr3
        cmp ptr4
        lda ptr3+1
        sbc ptr4+1
        bcc @nx
@sub:   lda ptr3
        sec
        sbc ptr4
        sta ptr3
        lda ptr3+1
        sbc ptr4+1
        sta ptr3+1
        inc ptr1
@nx:    dex
        bne @d
        lda ptr1
        ldx ptr1+1
        rts
@add:   clc
        lda tmp1
        adc ptr1
        sta tmp1
        lda tmp2
        adc ptr1+1
        sta tmp2
        lda tmp3
        adc ptr2
        sta tmp3
        rts
