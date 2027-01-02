# Royal Martinot — construction de la ROM NES (MMC1, 128 Ko) et des tests
CC65 ?= cc65
CA65 ?= ca65
LD65 ?= ld65
CFLAGS = -t nes -Oirs --static-locals -g -I src
BUILD = build
ROM = $(BUILD)/royal_martinot.nes
# banque fixe ($C000)
FIXED = main rules_far gfx assets_data gamefix
# banques commutables ($8000)
BANK0 = game
BANK1 = screens
BANK5 = comp stats password
BANK3 = extras assets_court assets_persp3
BANK2 = assets_tz2 assets_nz2 outmsg assets_divx
BANK4 = manual assets_tz4 album seasend
BANK6 = assets_nude assets_gm2 assets_tz6 assets_nz6 hawk season complost
BANK7 = boot ump assets_tz7 assets_nz7 seapage
BANK8 = podium menuart assets_menu8 gmnews
BANK9 = assets_tz9 assets_nz9 rain rain3 assets_vs_hr seamenu tipsc
BANK10 = music_data assets_tz10 assets_vs assets_nz10
BANK11 = assets_persp assets_nz11 fincard
BANK12 = assets_courts12 assets_tz12 assets_menu12 assets_nz12 assets_clap assets_vsacc12 tipsb rain4
BANK13 = assets_swap shots cer assets_menu
BANK14 = assets_gm gmintro assets_help assets_tz14 assets_nz14 wrank aisig
BANK15 = highlight
BANK16 = assets_pnet assets_tz16 assets_nz16 mreset gmtourt assets_vsacc16
BANK17 =
BANK18 = rules assets_tz18 assets_nz18 zbox rain2 records erase
BANK19 = career assets_nz19 palm
BANK20 = fly assets_tz20 train mkset
BANK21 = teaser
BANK22 = sunset mdraw assets_sun gmnews2 aiweak assets_rat22 pen
BANK23 = assets_sun23 assets_dive assets_nz23 chalj gmtour defis2 gmsky3 gmparpal gmskyb23 ptmsg parx newsart credits sardyn assets_vsacc23
BANK24 = assets_sun24 assets_nz24 chal seastage hktitle seatxt mash setbt tipsa ubub gmskyb24 assets_rat24 assets_vsacc24
BANK25 = creator assets_sun25 assets_nz25 rain5 assets_redge gmnews3 defis lastm assets_rat25 assets_vs_hl
BANK26 = assets_sun26 assets_nz26 cds gmspin joy gmsky2 rato assets_rato assets_port2 courtld
BANK27 = assets_nz27 gmshow gmpar shake assets_st assets_vsacc27 menumk
BANK28 =
BANK29 = pick assets_port play2 palbank ptover tippick
BANK30 = extra2 pmark
CSRC = $(FIXED) $(BANK0) $(BANK1) $(BANK2) $(BANK3) $(BANK4) $(BANK5) $(BANK6) $(BANK7) $(BANK8) $(BANK9) $(BANK10) $(BANK11) $(BANK12) $(BANK13) $(BANK14) $(BANK15) $(BANK16) $(BANK17) $(BANK18) $(BANK19) $(BANK20) $(BANK21) $(BANK22) $(BANK23) $(BANK24) $(BANK25) $(BANK26) $(BANK27) $(BANK28) $(BANK29) $(BANK30)
OBJS = $(BUILD)/crt0.o $(BUILD)/sprp.o $(BUILD)/poses.o $(BUILD)/slip.o $(BUILD)/dpcm.o $(BUILD)/fastmove.o $(BUILD)/aifast.o $(BUILD)/audio_a.o $(BUILD)/gfx_a.o $(addprefix $(BUILD)/,$(addsuffix .o,$(CSRC))) $(BUILD)/fastmath.o $(BUILD)/mdrawa.o $(BUILD)/clap.o $(BUILD)/trk.o $(BUILD)/podwide.o $(BUILD)/poddecor.o $(BUILD)/seq.o $(BUILD)/flya.o $(BUILD)/podfx.o $(BUILD)/gmz.o $(BUILD)/s2x.o $(BUILD)/musbank.o $(BUILD)/gmeye.o $(BUILD)/parxs.o $(BUILD)/gmola.o $(BUILD)/divet.o $(BUILD)/rainlz.o $(BUILD)/spc.o $(BUILD)/raina.o $(BUILD)/dign.o $(BUILD)/spoon.o $(BUILD)/mstart.o $(BUILD)/solo.o $(BUILD)/hawkbg.o $(BUILD)/stcrowd.o $(BUILD)/strow.o $(BUILD)/stedge.o $(BUILD)/padblk.o $(BUILD)/flaga.o $(BUILD)/angry.o $(BUILD)/susp.o $(BUILD)/scen.o $(BUILD)/svread.o $(BUILD)/unlzw.o $(BUILD)/intro_blobs.o $(BUILD)/seanews.o $(BUILD)/succes.o $(BUILD)/succes2.o $(BUILD)/blink.o $(BUILD)/fquote.o $(BUILD)/honor.o $(BUILD)/best.o $(BUILD)/palm3.o $(BUILD)/swap13.o $(BUILD)/fete.o $(BUILD)/netmesh.o $(BUILD)/dq.o $(BUILD)/dqtitle.o $(BUILD)/dqquote.o

all: $(ROM)

assets/tiles.chr src/assets_data.c src/assets_court.c src/assets_nude.c src/assets_persp.c src/assets_persp3.c src/assets_pnet.c src/assets_courts12.c src/assets_swap.c src/assets_swap.inc src/assets_clap.c src/assets_redge.c src/assets_st.c src/st_edge.inc src/assets_dive.c src/assets_divx.c src/assets_rato.c src/assets_rat22.c src/assets_rat24.c src/assets_rat25.c: tools/gen_assets.py
	python3 tools/gen_assets.py
src/assets_gm.c src/assets_gm2.c: tools/gen_gm.py
	python3 tools/gen_gm.py
	python3 tools/gen_assets.py

src/assets_menu.c src/assets_menu8.c src/assets_menu12.c src/assets_menu.h: tools/gen_menu.py assets/tiles.chr
	python3 tools/gen_menu.py
src/assets_port.c src/assets_port2.c: tools/gen_port.py
	python3 tools/gen_port.py
src/assets_help.c: tools/gen_help.py
	python3 tools/gen_help.py

src/assets_vs.c src/assets_vs.h src/assets_vs_hl.c src/assets_vs_hr.c src/assets_vsacc24.c src/assets_vsacc16.c src/assets_vsacc23.c src/assets_vsacc27.c src/assets_vsacc12.c src/assets_tz.h src/assets_tz2.c src/assets_tz4.c src/assets_tz9.c src/assets_tz10.c src/assets_tz12.c src/assets_tz6.c src/assets_tz7.c src/assets_tz18.c src/assets_tz20.c src/assets_nz2.c src/assets_nz6.c src/assets_nz7.c src/assets_nz9.c src/assets_nz11.c src/assets_nz16.c src/assets_nz18.c src/assets_nz19.c src/assets_nz23.c src/assets_nz24.c src/assets_nz25.c src/assets_nz27.c src/assets_nz10.c src/assets_nz12.c src/assets_nz26.c src/assets_tz14.c src/assets_nz14.c src/assets_cens.h: tools/gen_teaser.py
	python3 tools/gen_teaser.py

src/assets_sun.c src/assets_sun23.c src/assets_sun24.c src/assets_sun25.c src/assets_sun26.c: tools/gen_sun.py
	python3 tools/gen_sun.py

src/music_data.c: tools/gen_music.py tools/music_src.c
	python3 tools/gen_music.py

$(BUILD):
	mkdir -p $(BUILD)

# segments par banque
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK0))): SEGS = --code-name BANK0 --rodata-name RODATA0
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK1))): SEGS = --code-name BANK1 --rodata-name RODATA1 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK2))): SEGS = --code-name BANK2 --rodata-name RODATA2
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK3))): SEGS = --code-name BANK3 --rodata-name RODATA3
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK4))): SEGS = --code-name BANK4 --rodata-name RODATA4
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK5))): SEGS = --code-name BANK5 --rodata-name RODATA5 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK6))): SEGS = --code-name BANK6 --rodata-name RODATA6
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK7))): SEGS = --code-name BANK7 --rodata-name RODATA7 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK8))): SEGS = --code-name BANK8 --rodata-name RODATA8 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK9))): SEGS = --code-name BANK9 --rodata-name RODATA9 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK10))): SEGS = --code-name BANK10 --rodata-name RODATA10
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK11))): SEGS = --code-name BANK11 --rodata-name RODATA11
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK12))): SEGS = --code-name BANK12 --rodata-name RODATA12
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK13))): SEGS = --code-name BANK13 --rodata-name RODATA13
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK14))): SEGS = --code-name BANK14 --rodata-name RODATA14
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK15))): SEGS = --code-name BANK15 --rodata-name RODATA15 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK16))): SEGS = --code-name BANK16 --rodata-name RODATA16
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK17))): SEGS = --code-name BANK17 --rodata-name RODATA17
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK18))): SEGS = --code-name BANK18 --rodata-name RODATA18
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK19))): SEGS = --code-name BANK19 --rodata-name RODATA19 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK20))): SEGS = --code-name BANK20 --rodata-name RODATA20 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK21))): SEGS = --code-name BANK21 --rodata-name RODATA21
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK22))): SEGS = --code-name BANK22 --rodata-name RODATA22
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK23))): SEGS = --code-name BANK23 --rodata-name RODATA23
$(BUILD)/credits.s: SEGS = --code-name BANK23 --rodata-name RODATA23 --bss-name WBSS   # (3.65 : variables en WBSS, comme en banque 9)
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK24))): SEGS = --code-name BANK24 --rodata-name RODATA24
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK25))): SEGS = --code-name BANK25 --rodata-name RODATA25
$(BUILD)/dign.s: SEGS = --code-name BANK25 --rodata-name RODATA25 --bss-name DGBUF   # (4.03) variables sur les tampons du zoom
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK26))): SEGS = --code-name BANK26 --rodata-name RODATA26
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK27))): SEGS = --code-name BANK27 --rodata-name RODATA27
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK28))): SEGS = --code-name BANK28 --rodata-name RODATA28
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK29))): SEGS = --code-name BANK29 --rodata-name RODATA29 --bss-name WBSS
$(addprefix $(BUILD)/,$(addsuffix .s,$(BANK30))): SEGS = --code-name BANK30 --rodata-name RODATA30 --bss-name WBSS
# (2.76) stats.c : code en banque 30 (banque 5 pleine), mais gardé à sa place
# dans l'ordre d'édition des liens (BANK5) : ses variables sauvegardées
# (SAVEDATA) gardent leurs adresses, celles des versions précédentes
$(BUILD)/stats.s: SEGS = --code-name BANK30 --rodata-name RODATA30 --bss-name WBSS

$(BUILD)/crt0.o: src/crt0.s assets/tiles.chr | $(BUILD)
	$(CA65) -t nes -g -o $@ src/crt0.s

$(BUILD)/sprp.o: src/sprp.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/sprp.s

$(BUILD)/aifast.o: src/aifast.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/aifast.s
$(BUILD)/audio_a.o: src/audio_a.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/audio_a.s
$(BUILD)/gfx_a.o: src/gfx_a.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/gfx_a.s
$(BUILD)/poses.o: src/poses.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/poses.s
$(BUILD)/slip.o: src/slip.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/slip.s

$(BUILD)/fastmath.o: src/fastmath.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/fastmath.s

$(BUILD)/seanews.o: src/seanews.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/seanews.s
$(BUILD)/clap.o: src/clap.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/clap.s

$(BUILD)/mdrawa.o: src/mdrawa.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/mdrawa.s
$(BUILD)/trk.o: src/trk.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/trk.s
$(BUILD)/divet.o: src/divet.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/divet.s
$(BUILD)/rainlz.o: src/rainlz.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/rainlz.s
$(BUILD)/twsuc.o: src/twsuc.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/twsuc.s
$(BUILD)/spc.o: src/spc.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/spc.s
$(BUILD)/hawkbg.o: src/hawkbg.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/hawkbg.s
$(BUILD)/podwide.o: src/podwide.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/podwide.s
$(BUILD)/poddecor.o: src/poddecor.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/poddecor.s
$(BUILD)/podfx.o: src/podfx.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/podfx.s
$(BUILD)/s2x.o: src/s2x.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/s2x.s
# Londres 1903 (séquence d'ouverture, intro/) : morceaux binaires à leur place
.PHONY: intro_force
intro_force:
intro/build/blobs.stamp: intro_force
	@$(MAKE) -s -C intro build/blobs.stamp
$(BUILD)/intro_blobs.o: src/intro_blobs.s intro/build/blobs.stamp | $(BUILD)
	$(CA65) -t nes -o $@ src/intro_blobs.s
$(BUILD)/raina.o: src/raina.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/raina.s
$(BUILD)/dign.o: src/dign.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/dign.s
$(BUILD)/spoon.o: src/spoon.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/spoon.s
$(BUILD)/mstart.o: src/mstart.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/mstart.s
$(BUILD)/solo.o: src/solo.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/solo.s

$(BUILD)/musbank.o: src/musbank.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/musbank.s
$(BUILD)/gmeye.o: src/gmeye.s src/gmeye_tab.inc | $(BUILD)
	$(CA65) -t nes -g -I src -o $@ src/gmeye.s
$(BUILD)/parxs.o: src/parxs.s | $(BUILD)
	$(CA65) -t nes -g -I src -o $@ src/parxs.s
$(BUILD)/gmola.o: src/gmola.s | $(BUILD)
	$(CA65) -t nes -g -I src -o $@ src/gmola.s
$(BUILD)/gmz.o: src/gmz.s src/gmfont.inc | $(BUILD)
	$(CA65) -t nes -g -I src -o $@ src/gmz.s
src/gmfont.inc: tools/gen_gmfont.py
	python3 tools/gen_gmfont.py
src/gmshow_chr.h: tools/gen_gmshow.py
	python3 tools/gen_gmshow.py
$(BUILD)/gmshow.s: src/gmshow_chr.h
src/gmtour_chr.h src/gmtourt.c src/gmpar_chr.h src/gmpar_cab.h src/gmnews_chr.h src/gmspin.c: tools/gen_gmfin.py
	python3 tools/gen_gmfin.py
$(BUILD)/gmtour.s: src/gmtour_chr.h
$(BUILD)/gmpar.s: src/gmpar_chr.h
$(BUILD)/parx.s: src/gmpar_cab.h
$(BUILD)/gmnews.s $(BUILD)/gmnews2.s: src/gmnews_chr.h

$(BUILD)/stcrowd.o: src/stcrowd.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/stcrowd.s
$(BUILD)/strow.o: src/strow.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/strow.s
$(BUILD)/padblk.o: src/padblk.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/padblk.s
$(BUILD)/dq.o: src/dq.s src/assets_swap.inc | $(BUILD)
	$(CA65) -t nes -g -o $@ src/dq.s
$(BUILD)/angry.o: src/angry.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/angry.s
src/assets_mantext.inc: tools/gen_mantext.py
	python3 tools/gen_mantext.py

$(BUILD)/succes.o: src/succes.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/succes.s
$(BUILD)/fquote.o: src/fquote.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/fquote.s
$(BUILD)/honor.o: src/honor.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/honor.s
$(BUILD)/best.o: src/best.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/best.s
$(BUILD)/palm3.o: src/palm3.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/palm3.s
$(BUILD)/swap13.o: src/swap13.s src/assets_swap.inc | $(BUILD)
	$(CA65) -t nes -g -I src -o $@ src/swap13.s
$(BUILD)/fete.o: src/fete.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/fete.s
$(BUILD)/netmesh.o: src/netmesh.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/netmesh.s
$(BUILD)/blink.o: src/blink.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/blink.s
$(BUILD)/succes2.o: src/succes2.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/succes2.s
$(BUILD)/susp.o: src/susp.s src/assets_mantext.inc | $(BUILD)
	$(CA65) -t nes -g -I src -o $@ src/susp.s
$(BUILD)/scen.o: src/scen.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/scen.s
$(BUILD)/svread.o: src/svread.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/svread.s
$(BUILD)/unlzw.o: src/unlzw.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/unlzw.s
$(BUILD)/flaga.o: src/flaga.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/flaga.s
$(BUILD)/stedge.o: src/stedge.s src/st_edge.inc | $(BUILD)
	$(CA65) -t nes -g -I src -o $@ src/stedge.s

$(BUILD)/flya.o: src/flya.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/flya.s
$(BUILD)/dqtitle.o: src/dqtitle.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/dqtitle.s
$(BUILD)/dqquote.o: src/dqquote.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/dqquote.s

$(BUILD)/seq.o: src/seq.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/seq.s
$(BUILD)/fastmove.o: src/fastmove.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/fastmove.s

$(BUILD)/dpcm.o: src/dpcm.s | $(BUILD)
	$(CA65) -t nes -g -o $@ src/dpcm.s

$(BUILD)/%.s: src/%.c tools/accents.py src/*.h src/assets_data.c src/assets_court.c src/assets_nude.c src/assets_persp.c src/assets_persp3.c src/assets_courts12.c src/assets_swap.c src/assets_gm.c src/assets_gm2.c src/assets_tz.h src/assets_vs.h | $(BUILD)
	python3 tools/accents.py $< $(BUILD)/$*.acc.c   # (3.72) lettres accentuées des textes : codes de la police
	$(CC65) $(CFLAGS) $(SEGS) -o $@ $(BUILD)/$*.acc.c

$(BUILD)/%.o: $(BUILD)/%.s
	$(CA65) -t nes -g -o $@ $<

$(ROM): $(OBJS) cfg/mmc3.cfg
	$(LD65) -C cfg/mmc3.cfg -o $@ -m $(BUILD)/royal_martinot.map -Ln $(BUILD)/royal_martinot.lbl --dbgfile $(BUILD)/royal_martinot.dbg $(OBJS) nes.lib
	@python3 tools/rom_report.py $(BUILD)/royal_martinot.map $@

# tests unitaires natifs (règles, codes) + tests sur émulateur
test: $(ROM)
	python3 tools/check_texts.py
	python3 tools/contrast.py 25
	gcc -Wall -Wextra -o $(BUILD)/rules_test tests/rules_test.c src/rules.c && $(BUILD)/rules_test
	gcc -Wall -Wextra -O2 -o $(BUILD)/password_test tests/password_test.c src/password.c && $(BUILD)/password_test
	cd tests && npm install --silent --no-audit --no-fund && node run_tests.mjs ../$(ROM)

# contrôle rapide d'une modification localisée : sections dont le nom contient
# l'un des mots de T (ex. make test-only T=bande-annonce,plongeon)
test-only: $(ROM)
	cd tests && node run_tests.mjs ../$(ROM) --only=$(T)

clean:
	rm -rf $(BUILD)

.PHONY: all test test-only clean
