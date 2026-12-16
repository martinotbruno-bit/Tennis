; (temporaire) onglet SEQUENCES de l'écran titre : revoir chaque séquence du
; jeu pour la tester. Trois morceaux, rangés où il reste de la place (après
; les données de chaque banque, qui ne bougent pas) :
;  - seq_build (banque 26 depuis la 3.55) : la liste (écran effacé par screens.c) ; title_cur sert de curseur ;
;  - seq_tick (banque 19) : curseur, A lance, B revient au titre ;
;  - seq_go (banque 26) : une compétition est créée avec les réglages du menu
;    (start_comp, comme au lancement normal ; un tournoi, le Grand Martinot
;    pour ses séquences), puis la séquence est appelée directement.
; Les fonctions de screens.c (banque 1) sont appelées par bank_call.

.export _seq_build, _seq_tick, _seq_go
.import pusha, pushax, _bank_call, _far_call, _txt_at, _ppu_on
.import _spr_begin, _spr1, _spr_end, _ball_base
.import _title_screen, _start_comp, _comp_cfg, _present_screen, _comp_end_screen
.import _fly_build, _champ_tick, _gm_fin_seq
.import _chr_reload, _ppu_off
.importzp _scroll_x, _scroll_nt
.import _opt_val, _scr_state, _last_mode, _title_cur, _go_req, _c_rank, _c_over
.import _c_stage, _music_play

SS_SEQ    = 18
SS_FLY    = 12
SS_CHAMP  = 14
NSEQ      = 10
MUS_FINAL = 6
MUS_MEDAL = 18
O_MODE    = 1
O_COMP    = 11
MODE_COMP = 3
CT_KO     = 0
CT_SEASON = 3
CT_GRAND  = 5
GO_CREDITS = 6
BANK_FLY  = 20
BANK_HL   = 15
PAD_A     = $80
PAD_B     = $40
PAD_START = $10
PAD_UP    = $08
PAD_DOWN  = $04
W         = 10                  ; largeur d'un nom (zéro compris)

; ---------------------------------------------------------------------------
.segment "RODATA26"           ; (3.55 : banque 12 trop pleine pour deux noms de plus)
sq_names:
        .byte "SEQUENCES", 0                  ; (titre, rangée 5)
        .byte "SURVOL", 0, 0, 0, 0              ; survol du stade avant la finale
        .byte "AFFICHE", 0, 0, 0                ; affiche du match
        .byte "PODIUM", 0, 0, 0, 0              ; remise des prix (plan large, gros plan)
        .byte "CHAMPION", 0, 0                  ; le champion brandit la coupe (HD)
        .byte "INTRO", 0, 0, 0, 0, 0            ; séquence d'ouverture « Londres 1903 » (redémarrage)
        .byte "PODIUM GM", 0                    ; remise du trophée du Grand Martinot
        .byte "HONNEUR", 0, 0, 0                ; (3.55) tour d'honneur du Grand Martinot
        .byte "PARADE", 0, 0, 0, 0              ; parade en ville
        .byte "JOURNAL", 0, 0, 0                ; la une du journal
        .byte "GENERIQUE", 0                    ; générique de fin

; void seq_build(void) — liste des séquences
; (écran effacé avant l'appel : screen_begin, screens.c ; 3.55 : banque 26)
_seq_build:
        lda #0
        sta _title_cur
@l:     lda #8
        jsr pusha
        lda _title_cur          ; rangée 5 + 2 i (titre, puis les séquences)
        asl a
        adc #5
        jsr pusha
        lda _title_cur          ; sq_names + 10 i
        asl a
        asl a
        adc _title_cur
        asl a
        adc #<sq_names
        ldx #>sq_names
        bcc :+
        inx
:       jsr _txt_at
        inc _title_cur
        lda _title_cur
        cmp #NSEQ + 1
        bne @l
        lda #0
        sta _title_cur
        lda #SS_SEQ
        sta _scr_state
        jmp _ppu_on

; ---------------------------------------------------------------------------
.segment "RODATA19"

; u16 __fastcall__ seq_tick(u16 pad)
_seq_tick:
        tay
        and #PAD_UP
        beq :+
        dec _title_cur
        bpl :+
        lda #NSEQ - 1
        sta _title_cur
:       tya
        and #PAD_DOWN
        beq :+
        inc _title_cur
        lda _title_cur
        cmp #NSEQ
        bcc :+
        lda #0
        sta _title_cur
:       tya
        and #PAD_B
        beq :+
        lda #1                  ; B : retour au titre
        jsr pusha
        lda #<_title_screen
        ldx #>_title_screen
        jmp _bank_call
:       tya
        and #PAD_A | PAD_START
        beq @spr
        lda #26                 ; A : seq_go(title_cur + 1), banque 26
        jsr pusha
        lda #<_seq_go
        ldx #>_seq_go
        jsr pushax
        ldx #0
        lda _title_cur
        clc
        adc #1
        jsr _far_call
        lda #23                 ; (3.55) HONNEUR, PARADE, JOURNAL : après le
        jsr pusha               ; podium du Grand Martinot, gm_fin_seq
        lda #<_gm_fin_seq       ; (gmtour.c, banque 23 ; les autres : rien)
        ldx #>_gm_fin_seq
        jsr pushax
        lda _title_cur
        jmp _far_call
@spr:   jsr _spr_begin          ; balle devant la séquence choisie
        lda #52
        jsr pusha
        lda _title_cur
        asl a
        adc #7
        asl a
        asl a
        asl a
        sbc #0                  ; (C = 0 : - 1)
        jsr pusha
        lda _ball_base
        clc
        adc #8
        jsr pusha
        lda #3
        jsr _spr1
        jmp _spr_end

; ---------------------------------------------------------------------------
.segment "RODATA26"

; u16 __fastcall__ seq_go(u16 k) — k = 1 à NSEQ
_seq_go:
        cmp #5
        bne :+
        lda #0                  ; INTRO : la séquence d'ouverture, comme à l'allumage
        sta $2000               ; (NMI coupée : l'amorce la prépare elle-même)
        jmp ($FFFC)             ; (puis le jeu redémarre : la sauvegarde est gardée)
:       ldx #MODE_COMP
        stx _opt_val+O_MODE
        stx _last_mode
        ldx #CT_KO
        cmp #5
        bcc :+
        ldx #CT_GRAND
        cmp #10
        bcc :+
        ldx #GO_CREDITS         ; générique de fin
        stx _go_req
        rts
:       pha
        stx _opt_val+O_COMP
        jsr b1
        lda #<_start_comp       ; (Grand Martinot : sa bande-annonce)
        ldx #>_start_comp
        jsr _bank_call
        pla
        cmp #5
        beq @ret
        pha
        lda #5                  ; écran coupé, tuiles d'origine, réglages (banque 5)
        jsr pusha
        lda #<seq_prep
        ldx #>seq_prep
        jsr _bank_call
        pla
        cmp #1
        bne :+
        lda #BANK_FLY           ; survol du stade, puis l'affiche
        jsr pusha
        lda #<_fly_build
        ldx #>_fly_build
        jsr _bank_call
        lda #SS_FLY
        bne @set
@ret:   rts
:       cmp #4
        bne :+
        lda #BANK_HL            ; le champion brandit la coupe
        jsr pusha
        lda #<_champ_tick
        ldx #>_champ_tick
        jsr pushax
        lda #0
        ldx #1
        jsr _far_call
        lda #SS_CHAMP
@set:   sta _scr_state
        rts
:       pha
        jsr b1                  ; (pusha change Y)
        pla
        cmp #2
        bne :+
        lda #<_present_screen   ; 2 : affiche du match
        ldx #>_present_screen
        jmp _bank_call
:       lda #<_comp_end_screen  ; 3, 6 à 9 : remise des prix, podium du Grand Martinot (puis gm_fin_seq)
        ldx #>_comp_end_screen
        jmp _bank_call

b1:     lda #1                  ; banque 1 (screens.c) en argument
        jmp pusha

.segment "RODATA5"

; préparation commune (hors bande-annonce) : on quitte la bande-annonce
; comme à sa fin (écran coupé AVANT de réécrire la CHR-RAM, défilement à 0),
; puis réglages du match et compétition gagnée
seq_prep:
        ; (3.67) musique de la séquence comme dans le jeu : SURVOL = la finale
        ; du tournoi (3e tour à 8 joueurs), sur la Sarabande qui joue depuis
        ; l'écran d'étape ; CHAMPION = la musique de la remise des médailles
        ; (sinon la marche du titre continuait)
        lda _title_cur
        bne :+
        lda #2
        sta _c_stage
        lda #MUS_FINAL
        bne @mus
:       cmp #3
        bne :+
        lda #MUS_MEDAL
@mus:   jsr _music_play
:       lda #0
        sta _scroll_x
        sta _scroll_nt
        jsr _ppu_off
        jsr _chr_reload
        lda #1
        jsr pusha
        lda #<_comp_cfg
        ldx #>_comp_cfg
        jsr _bank_call
        inc _c_rank             ; (0 après comp_new) : vainqueur, compétition finie
        inc _c_over
        rts
