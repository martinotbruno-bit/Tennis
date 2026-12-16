; généré par tools/gen_cfg.py (d'après tools/layout.py) : ne pas modifier
S1_PAGE = 34
S2_PAGE = 15
MUS_PAGE = 56
GAME_SO = $7855
GAME_NOPT = 24
GAME_OPT_SOUND = 22
.macro WCOPY_TABLE
    .byte 56, <$8BC0, >$8BC0, <$6000, >$6000, <$1440, >$1440
    .byte 57, <$8000, >$8000, <$7440, >$7440, <$03C0, >$03C0
    .byte 57, <$83C0, >$83C0, <$7B00, >$7B00, <$0480, >$0480
.endmacro
