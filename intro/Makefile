# Londres 1903 — séquence d'ouverture autonome (UxROM).
CC65 ?= cc65
CA65 ?= ca65
LD65 ?= ld65
BUILD ?= build
CFLAGS = -t nes -Oirs --static-locals -g -I src
CSRC = main.c lib.c story.c royal.c
SSRC = crt0.s music.s music_data.s gfx_data.s sprx.s
OBJS = $(addprefix $(BUILD)/,$(CSRC:.c=.o) $(SSRC:.s=.o))
ROM = ../dist/intro_londres.nes

all: $(ROM)

src/gfx_data.s src/gfx.h: tools/gen_gfx.py tools/gfxlib.py tools/scenes.py tools/bigart.py tools/sprites.py ../assets/tiles.chr
	python3 tools/gen_gfx.py

src/music_data.s: tools/gen_music.py
	python3 tools/gen_music.py

$(BUILD)/%.o: src/%.c src/lib.h src/gfx.h src/story.h | $(BUILD)
	$(CC65) $(CFLAGS) -o $(BUILD)/$*.s $<
	$(CA65) -t nes -g -o $@ $(BUILD)/$*.s

$(BUILD)/%.o: src/%.s | $(BUILD)
	$(CA65) -t nes -g -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

$(ROM): $(OBJS) cfg/uxrom.cfg
	$(LD65) -C cfg/uxrom.cfg -o $@ -m $(BUILD)/intro.map -Ln $(BUILD)/intro.lbl $(OBJS) nes.lib

.PHONY: all
