# Wizard Wars on the GBA: wizards on a map, from the menu (../native/wizardwars), on lite-godot.
#
#   make           build/wizardwars.gba
#   make check     a match on each map played by the autopilot in mGBA, headless: the walk's hashes and
#                  the matches, second by second, must be what the PC makes of them; frames as build/check.png
#   make play      the same matches on the PC alone (build/match.txt)
#   make ladder_points   src/tests/fixtures/ladder_points.csv anew, for the game's own test
#
# Needs what lite-godot's gba/gba.mk lists, ffmpeg, and the git submodules under ../extern: lite-godot,
# pmove-godot and hop-godot-native (git submodule update --init --recursive).

SHELL     := /bin/bash
LITE      ?= ../extern/lite-godot
# The game's own hop-godot is the release its extension was built from; lite-godot needs a later one's
# headers.
HOP_GODOT ?= ../extern/hop-godot-native
PMOVE     ?= ../extern/pmove-godot
GAME      := ../native/wizardwars
# The maps' files, from the game's list of them.
MAPS_IN   := $(shell sed -n 's/^MAP(.*, \(.*\))$$/\1/p' $(GAME)/maps.h)
MAPS       = $(MAPS_IN:%=$(B)/map_%.bin)
HULLS      = $(MAPS_IN:%=$(B)/hulls_%.bin)
# No map's textures, 160 KB and more, would fit in EWRAM.
TEX_RAM   := 0
include $(LITE)/gba/gba.mk
# Health, mana and the score are in a strip below the view, not over it.
CXXFLAGS  += -DHUD_STRIP
# Far off, a little less than lite-godot draws unless told: 2fort across its moat is all this can do at 10 fps.
CXXFLAGS  += -DAFFINE_ERR=4 -DFLAT_SIZE=12 -DSPECK_HALVES=12

WADS      := ../ww_wad.wad ../ww_base.wad
# ww_chasm's sun is on a lightstyle its scripts dim as the storm comes: this is a round's start.
CONVERT_ww_chasm := --style 42=f
# The moat, seen across the map, took a sixth of the frame.
CONVERT_ww_2fort := --solid-water 74 44 46
# The sprite sheets (../native/tools/render_sprites.gd), and their animations in anims.h's order.
ANIMS     := idle,run,staff,cast,die
SPRITES   := $(GAME)/sprites
SHEETS    := $(filter-out blue,$(notdir $(basename $(wildcard $(SPRITES)/*.png))))
# The sounds, by the names the game plays them by; those the maps' chains play, by their files'.
HG        := 1 2 3 4 5
SOUNDS    := $(foreach s,fireball_cast magicmissile mindmissile icepoke thornblast rayspell_aqua rayspell_life rayspell_death \
             lightningzap flamelick_cast flamelick_hit updraft_cast updraft_hit forceblast flyingskull birdspell stone_cast stone_bounce levitate bearmorph \
             fissure_cast fissure_boom spotbolt beanstalk_grow,$(s)=spells/$(s)) \
             comet_cast=spells/combos/comet_cast comet_miss=spells/combos/comet_miss sacrifice=spells/healer_sacrifice grimfeast=spells/necro_grimfeast \
             bite_hit=spells/bearbite_hitbod1 bite_wall=spells/bearbite_hitwall bite_miss=spells/bearbite_miss bolt_hit=weapons/xbow_hitbod1 explode=ambience/explode3 thunder=ambience/thunder talk=misc/talk thornshoot=monster/thornplant/thornplant_shoot sporehit=monster/thornplant/sporehit staff_hit=spells/staff_hitbod1 staff_miss=spells/staff_miss1 pickup=items/smallmedkit2 \
             door1=doors/doormove1 door2=doors/doormove2 \
             $(foreach s,vox/doop $(HG:%=hgrunt/c2a2_hg_chat%a),$(notdir $(s))=$(s))
SOUND_N   := $(foreach s,$(SOUNDS),$(word 1,$(subst =, ,$(s))))

all: $(B)/wizardwars.gba

$(B)/map_%.bin: ../maps/%.bsp ../maps/waypoints/%.gen_wpt $(NT)/convert.py $(NT)/axes.py $(NT)/ground.py $(NT)/sky.py $(WADS) Makefile | $(B)
	$(PYTHON) $(NT)/convert.py $< $(WADS) --sky ../sky --panorama --waypoints ../maps/waypoints/$*.gen_wpt $(CONVERT_$*) -o $@
$(B)/hulls_%.bin: ../maps/%.bsp $(NT)/convert_hulls.py $(NT)/axes.py | $(B)
	$(PYTHON) $(NT)/convert_hulls.py $< -o $@

$(B)/sheet_%.bin: $(SPRITES)/%.png $(SPRITES)/%.json $(NT)/sprites.py | $(B)
	$(PYTHON) $(NT)/sprites.py $< --anims $(ANIMS) -o $@
define sound_rule
$(B)/snd_$(word 1,$(subst =, ,$(1))).bin: ../sounds/$(word 2,$(subst =, ,$(1))).wav $(NG)/sound.py | $(B)
	$(PYTHON) $(NG)/sound.py $$< -o $$@
endef
$(foreach s,$(SOUNDS),$(eval $(call sound_rule,$(s))))

$(B)/resources.res: $(NT)/resources.py $(foreach s,$(SHEETS),$(B)/sheet_$(s).bin) $(foreach s,$(SOUND_N),$(B)/snd_$(s).bin)
	$(PYTHON) $(NT)/resources.py $(foreach s,$(SHEETS),$(s)=$(B)/sheet_$(s).bin) $(foreach s,$(SOUND_N),$(s)=$(B)/snd_$(s).bin) -o $@

$(B)/gamedata.o: src/gamedata.S $(GAME)/maps.h $(MAPS) $(HULLS) $(B)/resources.res
	$(CC) $(ARCH) -I$(GAME) -Wa,-I$(B) -c $< -o $@

$(eval $(call gba_rom,wizardwars,WIZARDWARS,,WWAR))
$(eval $(call gba_rom,check,WIZWARSCHK,-DGBA_CHECK))

# The match on the PC: the same game and engine, with the autopilot at the keys.
$(B)/match: ../native/tests/match.cpp $(GAME)/game.cpp $(NE)/loop.cpp $(NE)/walk.cpp $(NE)/render.cpp $(NE)/ground.cpp \
           $(NE)/hud.cpp $(NE)/sprites.cpp $(GAME)/*.h $(NE)/*.h $(B)/tables.h
	$(HOSTCXX) -O2 -g -std=c++20 -Wall -Wextra -Wno-unused-parameter $(AXES) -I$(GAME) -I$(NE) -I$(B) -I$(HOP)/include \
		-I$(HOP_GODOT)/src -I$(PMOVE)/src $(filter %.cpp,$^) -o $@
MAP_FILES := $(foreach m,$(MAPS_IN),$(B)/map_$(m).bin $(B)/hulls_$(m).bin)
# A leg of the check for each map, by its place in MAPS_IN, and one of every wizard's spells: they are apart, so make -j runs
# them at once.
LEGS      := $(shell seq 0 $(words $(MAPS_IN)))
$(LEGS:%=$(B)/match_%.txt): $(B)/match_%.txt: $(B)/match $(MAP_FILES) $(B)/resources.res
	$(B)/match $* $(B)/resources.res $(MAP_FILES) > $@.part
	mv $@.part $@
$(LEGS:%=$(B)/check_%.txt): $(B)/check_%.txt: $(B)/check.gba $(B)/mgba_run
	mkdir -p $(B)/check/$*
	$(B)/mgba_run --keys $* $(B)/check.gba $(B)/check/$* > $@.part
	@grep -q '^CHECK DONE$$' $@.part || { echo "LEG $* DID NOT GET TO ITS END"; exit 1; }
	mv $@.part $@
play: $(LEGS:%=$(B)/match_%.txt)
	cat $^ > $(B)/match.txt

# The maps' brush entities, drawn in the right order (brush_rays.cpp).
$(B)/brush_rays: $(NP)/brush_rays.cpp $(NE)/render.cpp $(NE)/ground.cpp $(NE)/hud.cpp $(NE)/*.h $(B)/tables.h
	$(HOSTCXX) -O2 -std=c++20 -Wall -Wextra -Wno-unused-parameter -DRENDER_DEPTH -DRENDER_WIDE -I$(NE) -I$(B) $(filter %.cpp,$^) -o $@
rays: $(MAPS_IN:%=$(B)/%.rays)
$(B)/%.rays: $(B)/brush_rays $(B)/map_%.bin
	$^ > $@ || { cat $@; rm $@; exit 1; }
	@cat $@

# Each map's trigger_hurts, moved (moved_hurts.cpp).
$(B)/moved_hurts: ../native/tests/moved_hurts.cpp $(NE)/walk.cpp $(GAME)/*.h $(NE)/*.h $(B)/tables.h
	$(HOSTCXX) -O2 -std=c++20 -Wall -Wextra -Wno-unused-parameter $(AXES) -I$(GAME) -I$(NE) -I$(B) -I$(HOP)/include \
		-I$(HOP_GODOT)/src -I$(PMOVE)/src $(filter %.cpp,$^) -o $@
hurts: $(MAPS_IN:%=$(B)/%.hurts)
$(B)/%.hurts: $(B)/moved_hurts $(B)/map_%.bin
	$^ > $@ || { cat $@; rm $@; exit 1; }
	@cat $@

check: $(LEGS:%=$(B)/check_%.txt) play rays hurts
	cat $(LEGS:%=$(B)/check_%.txt) > $(B)/check.txt
	@diff <(grep '^WALK_HASH' $(B)/check.txt) <(grep '^WALK_HASH' $(B)/match.txt) > /dev/null && \
		echo "the walk's hashes: the GBA and the PC agree" || { echo "WALK_HASH DIFFERS"; exit 1; }
	@diff <(grep '^CLIMB' $(B)/check.txt) <(grep '^CLIMB' $(B)/match.txt) && grep -q '^CLIMB' $(B)/match.txt && \
		echo "the ladders: the GBA and the PC climb them the same" || { echo "THE CLIMBS DIFFER"; exit 1; }
	@diff <(grep '^DOOR' $(B)/check.txt) <(grep '^DOOR' $(B)/match.txt) && grep -q '^DOOR' $(B)/match.txt && \
		! grep '^DOOR' $(B)/match.txt | grep -v 'THE OTHER 0 SHUT TURNS BACK' && \
		echo "the doors: they open to their team alone, turn back from whoever is in the way, and shut, on the GBA as on the PC" || { echo "THE DOORS DIFFER"; exit 1; }
	@diff <(grep '^MATCH' $(B)/check.txt) <(grep '^MATCH' $(B)/match.txt) && [ -s $(B)/match.txt ] && \
		echo "the matches: the GBA and the PC play the same ones" || { echo "THE MATCHES DIFFER"; exit 1; }
	@for w in BRUSHES GOALS CHAINS; do \
		[ $$(grep -c "^$$w left out: 0$$" $(B)/check.txt) = $(words $(LEGS)) ] || { echo "SOME OF THE MAPS' $$w WERE LEFT OUT"; exit 1; }; done
	@awk '/^STACK free/ { n++; if ($$3 < 400) low = 1 } END { exit low || n != $(words $(LEGS)) }' $(B)/check.txt || { echo "THE STACK IS ALL BUT FULL"; exit 1; }
	@grep '^FRAME\|^EWRAM\|^[0-9A-Z]\+$$' $(B)/check.txt
	$(PYTHON) $(NT)/contact_sheet.py $(B)/check.png 8 $$(find $(LEGS:%=$(B)/check/%) -name 'match*.ppm' -newer $(B)/check.gba | sort)

# What the native ladders say round each of ww_wstland4's, for the game's test_ladder_points.gd.
$(B)/ladder_points: ../native/tests/ladder_points.cpp $(NE)/walk.cpp $(NE)/*.h $(GAME)/player_config.h $(B)/tables.h
	$(HOSTCXX) -O2 -std=c++20 -Wall -Wextra -Wno-unused-parameter $(AXES) -DWALK_BODIES=64 -I$(GAME) -I$(NE) -I$(B) -I$(HOP)/include \
		-I$(HOP_GODOT)/src -I$(PMOVE)/src $(filter %.cpp,$^) -o $@
ladder_points: $(B)/ladder_points $(B)/map_ww_wstland4.bin $(B)/hulls_ww_wstland4.bin
	$(B)/ladder_points $(B)/map_ww_wstland4.bin $(B)/hulls_ww_wstland4.bin > ../src/tests/fixtures/ladder_points.csv

.PHONY: check play rays hurts ladder_points
