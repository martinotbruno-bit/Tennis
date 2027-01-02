; généré par tools/gen_cfg.py (d'après tools/layout.py) : ne pas modifier
S1_PAGE = 34
S2_PAGE = 15
MUS_PAGE = 56
GAME_SO = $7855
GAME_NOPT = 24
GAME_OPT_SOUND = 22
.macro WCOPY_TABLE
    .byte 56, <$8BB8, >$8BB8, <$6000, >$6000, <$1448, >$1448
    .byte 57, <$8000, >$8000, <$7448, >$7448, <$0398, >$0398
    .byte 57, <$8398, >$8398, <$7B00, >$7B00, <$0480, >$0480
.endmacro
