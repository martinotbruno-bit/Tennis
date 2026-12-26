# Londres 1903 — séquence d'ouverture : morceaux binaires pour la ROM du jeu
# (MMC3, voir tools/layout.py) et ROM autonome de même agencement.
CC65 ?= cc65
CA65 ?= ca65
LD65 ?= ld65
BUILD ?= build
CFLAGS = -t nes -Oirs --static-locals -g -I src
CSRC = main.c lib.c story.c vig.c royal.c
SSRC = crt0.s music.s music_data.s gfx_data.s sprx.s
OBJS = $(addprefix $(BUILD)/,$(CSRC:.c=.o) $(SSRC:.s=.o))
ROM = ../dist/intro_londres.nes

all: $(ROM)

src/gfx_data.s src/gfx.h: tools/layout.py tools/gen_gfx.py tools/gfxlib.py tools/scenes.py tools/bigart.py tools/sprites.py ../assets/tiles.chr
	python3 tools/gen_gfx.py

src/music_data.s: tools/gen_music.py
	python3 tools/gen_music.py

$(BUILD)/%.o: src/%.c ../tools/accents.py src/lib.h src/gfx.h src/story.h | $(BUILD)
	python3 ../tools/accents.py $< $(BUILD)/$*.acc.c   # (3.72) lettres accentuées
	$(CC65) $(CFLAGS) -o $(BUILD)/$*.s $(BUILD)/$*.acc.c
	$(CA65) -t nes -g -o $@ $(BUILD)/$*.s

cfg/intro.cfg src/layout.inc: tools/layout.py tools/gen_cfg.py
	python3 tools/gen_cfg.py $(BUILD)

$(BUILD)/crt0.o $(BUILD)/music.o: src/layout.inc

$(BUILD)/stub.o: src/stub.s
	$(CA65) -t nes -o $@ $<

$(BUILD)/%.o: src/%.s | $(BUILD)
	$(CA65) -t nes -g -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

# (morceaux : $(BUILD)/blob_<région>.bin, voir cfg/intro.cfg)
$(BUILD)/blobs.stamp: $(OBJS) cfg/intro.cfg
	$(LD65) -C cfg/intro.cfg -o $(BUILD)/intro.bin -m $(BUILD)/intro.map -Ln $(BUILD)/intro.lbl $(OBJS) nes.lib
	touch $@

$(ROM): $(BUILD)/blobs.stamp $(BUILD)/stub.o cfg/stub.cfg tools/mkrom.py
	$(LD65) -C cfg/stub.cfg -o $(BUILD)/stub.bin $(BUILD)/stub.o
	python3 tools/mkrom.py $(BUILD) $@

.PHONY: all
