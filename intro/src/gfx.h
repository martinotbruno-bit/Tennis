/* généré par tools/gen_gfx.py : ne pas modifier */
#ifndef GFX_H
#define GFX_H
#define FONT_FIRST 0xD9
extern const u8 font_chr[];
extern const u8 font_map[];   /* code ASCII - $20 -> tuile */
extern const u8 spr_chr[];
extern const u8 m_ratg1[];
extern const u8 m_ratg2[];
extern const u8 m_star1[];
extern const u8 m_star2[];
extern const u8 m_excl[];
extern const u8 m_sweat[];
extern const u8 m_pups[];
extern const u8 m_pupl[];
extern const u8 m_conf[];
extern const u8 m_swu[];
extern const u8 m_swd[];
extern const u8 m_swf[];
extern const u8 m_gent1[];
extern const u8 m_gent2[];
extern const u8 m_gentn1[];
extern const u8 m_gentn2[];
extern const u8 m_gentp[];
extern const u8 m_gentc1[];
extern const u8 m_gentc2[];
extern const u8 m_gents[];
extern const u8 m_gentsn[];
extern const u8 m_lady1[];
extern const u8 m_lady2[];
extern const u8 m_ladyp[];
extern const u8 m_bird1[];
extern const u8 m_bird2[];
extern const u8 m_rat1[];
extern const u8 m_rat2[];
extern const u8 m_ratb1[];
extern const u8 m_ratb2[];
extern const u8 m_bin[];
extern const u8 m_binp[];
extern const u8 m_bru[];
extern const u8 m_bruw[];
extern const u8 m_bruw2[];
extern const u8 m_bruu[];
extern const u8 m_bruh[];
extern const u8 m_brub[];
extern const u8 m_bruc[];
extern const u8 m_pav0[];
extern const u8 m_pav1[];
extern const u8 m_port0[];
extern const u8 m_port1[];
extern const u8 m_spk[];
extern const u8 m_spkb[];
extern const u8 m_spk1[];
extern const u8 m_spk1b[];
extern const u8 m_racket[];
extern const u8 m_pole[];
#define TILE_S0 0x00
#define SPR_TILES 35   /* sprites gardés pendant un gros plan */
#define TITLE_SPLIT 0
extern const u8 title_chr[];
extern const u8 title_nt0[];
#define TITLE_BANK 0
extern const u8 title_pal[];
extern const u8 parade_a0[];
extern const u8 parade_a1[];
extern const u8 parade_a2[];
#define PARADE_FRAMES 3
#define PARADE_SPLIT 0
extern const u8 parade_chr[];
extern const u8 parade_nt0[];
#define PARADE_BANK 1
extern const u8 parade_pal[];
extern const u8 street_a0[];
extern const u8 street_a1[];
#define STREET_FRAMES 2
#define STREET_SPLIT 0
extern const u8 street_chr[];
extern const u8 street_nt0[];
#define STREET_BANK 2
extern const u8 street_pal[];
extern const u8 street_storm[];
#define GROUND_Y 192
#define LAMP1_X 44
#define LAMP2_X 240
#define BENCH_X 186
#define BIN_X 12
extern const u8 ratmad_a0[];
extern const u8 ratmad_a1[];
extern const u8 ratmad_a2[];
#define RATMAD_FRAMES 3
extern const u8 ratmad_chr2[];
#define RATMAD_SPLIT 18
extern const u8 ratmad_chr[];
extern const u8 ratmad_nt0[];
#define RATMAD_BANK 3
extern const u8 ratmad_pal[];
#define RM_EX1 94
#define RM_EX2 162
#define RM_EY 116
extern const u8 panic_a0[];
extern const u8 panic_a1[];
extern const u8 panic_a2[];
#define PANIC_FRAMES 3
extern const u8 panic_chr2[];
#define PANIC_SPLIT 19
extern const u8 panic_chr[];
extern const u8 panic_nt0[];
#define PANIC_BANK 4
extern const u8 panic_pal[];
#define EYE_LX 54
#define EYE_LY 134
#define EYE_GX 168
#define EYE_GY 128
extern const u8 hero_chr2[];
#define HERO_SPLIT 18
extern const u8 hero_chr[];
extern const u8 hero_nt0[];
#define HERO_BANK 5
extern const u8 hero_pal[];
extern const u8 mock_a0[];
extern const u8 mock_a1[];
extern const u8 mock_a2[];
#define MOCK_FRAMES 3
extern const u8 mock_chr2[];
#define MOCK_SPLIT 20
extern const u8 mock_chr[];
extern const u8 mock_nt0[];
#define MOCK_BANK 6
extern const u8 mock_pal[];
extern const u8 stun_a0[];
extern const u8 stun_a1[];
extern const u8 stun_a2[];
#define STUN_FRAMES 3
extern const u8 stun_chr2[];
#define STUN_SPLIT 20
extern const u8 stun_chr[];
extern const u8 stun_nt0[];
#define STUN_BANK 7
extern const u8 stun_pal[];
extern const u8 eager_a0[];
extern const u8 eager_a1[];
extern const u8 eager_a2[];
#define EAGER_FRAMES 3
extern const u8 eager_chr2[];
#define EAGER_SPLIT 20
extern const u8 eager_chr[];
extern const u8 eager_nt0[];
#define EAGER_BANK 8
extern const u8 eager_pal[];
extern const u8 throne_a0[];
extern const u8 throne_a1[];
extern const u8 throne_a2[];
#define THRONE_FRAMES 3
extern const u8 throne_chr2[];
#define THRONE_SPLIT 17
extern const u8 throne_chr[];
extern const u8 throne_nt0[];
#define THRONE_BANK 9
extern const u8 throne_pal[];
#define HAND_X 148
#define HAND_Y 134
#define LOGO_SPLIT 0
extern const u8 logo_chr[];
extern const u8 logo_nt0[];
#define LOGO_BANK 10
extern const u8 logo_pal[];
#define EPILOG_SPLIT 0
extern const u8 epilog_chr[];
extern const u8 epilog_nt0[];
#define EPILOG_BANK 11
extern const u8 epilog_pal[];
extern const u8 scene_cont[];   /* suites d'écrans coupés : (scène x 4 + morceau, banque, adresse), $FF */
extern const u8 scene_bank[];   /* par scène : banques des tuiles, tuiles du bas, écrans 0 et 1 */
#define FONT_BANK 29
#define SPR_BANK 28
#endif
