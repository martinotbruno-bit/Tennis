; généré par tools/gen_cfg.py (d'après tools/layout.py) : ne pas modifier
S1_PAGE = 34
S2_PAGE = 15
MUS_PAGE = 56
.macro WCOPY_TABLE
    .byte 56, <$8C00, >$8C00, <$6000, >$6000, <$1400, >$1400
    .byte 57, <$8000, >$8000, <$7400, >$7400, <$0400, >$0400
    .byte 57, <$8400, >$8400, <$7B00, >$7B00, <$0480, >$0480
.endmacro
