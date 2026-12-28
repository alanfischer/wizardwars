# Wizard Wars on the GBA: a duel of two Fire Wizards on a map from the menu (../native/wizardwars), on lite-godot.
#
#   make           build/wizardwars.gba
#   make check     a duel on each map played by the autopilot in mGBA, headless: the walk's hashes and
#                  the duels, second by second, must be what the PC makes of them; frames as build/check.png
#   make play      the same duels on the PC alone (build/duel.txt)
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
# The maps, in the order of game.h's map_names; src/gamedata.S names each one's files.
MAPS_IN   := ww_wstland4 ww_chasm
MAPS       = $(MAPS_IN:%=$(B)/map_%.bin)
HULLS      = $(MAPS_IN:%=$(B)/hulls_%.bin)
# Neither map's textures, 164 and 180 KB, would fit in EWRAM.
TEX_RAM   := 0
include $(LITE)/gba/gba.mk

WADS      := ../ww_wad.wad ../ww_base.wad
# ww_chasm's sun is on a lightstyle its scripts dim as the storm comes: this is a round's start.
CONVERT_ww_chasm := --style 42=f
# The sprite sheets (../native/tools/render_sprites.gd), and their animations in anims.h's order.
ANIMS     := idle,run,staff,cast,die
SPRITES   := $(GAME)/sprites
SHEETS    := red heldstaff heldfire
# The sounds, by the names duel.h plays them by.
SOUNDS    := fireball_cast=spells/fireball_cast explode=ambience/explode3 staff_hit=spells/staff_hitbod1 staff_miss=spells/staff_miss1 pickup=items/smallmedkit2 \
             door1=doors/doormove1 door2=doors/doormove2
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

$(B)/gamedata.o: src/gamedata.S $(MAPS) $(HULLS) $(B)/resources.res
	$(CC) $(ARCH) -Wa,-I$(B) -c $< -o $@

$(eval $(call gba_rom,wizardwars,WIZARDWARS,,WWAR))
$(eval $(call gba_rom,check,WIZWARSCHK,-DGBA_CHECK))

# The duel on the PC: the same game and engine, with the autopilot at the keys.
$(B)/duel: ../native/tests/duel.cpp $(GAME)/game.cpp $(NE)/loop.cpp $(NE)/walk.cpp $(NE)/render.cpp $(NE)/ground.cpp \
           $(NE)/hud.cpp $(NE)/sprites.cpp $(GAME)/*.h $(NE)/*.h $(B)/tables.h
	$(HOSTCXX) -O2 -g -std=c++20 -Wall -Wextra -Wno-unused-parameter $(AXES) -I$(GAME) -I$(NE) -I$(B) -I$(HOP)/include \
		-I$(HOP_GODOT)/src -I$(PMOVE)/src $(filter %.cpp,$^) -o $@
MAP_FILES := $(foreach m,$(MAPS_IN),$(B)/map_$(m).bin $(B)/hulls_$(m).bin)
play: $(B)/duel $(MAP_FILES) $(B)/resources.res
	$(B)/duel $(B)/resources.res $(MAP_FILES) > $(B)/duel.txt

# The maps' brush entities, drawn in the right order (brush_rays.cpp).
$(B)/brush_rays: $(NP)/brush_rays.cpp $(NE)/render.cpp $(NE)/ground.cpp $(NE)/hud.cpp $(NE)/*.h $(B)/tables.h
	$(HOSTCXX) -O2 -std=c++20 -Wall -Wextra -Wno-unused-parameter -DRENDER_DEPTH -DRENDER_WIDE -I$(NE) -I$(B) $(filter %.cpp,$^) -o $@
rays: $(MAPS_IN:%=$(B)/%.rays)
$(B)/%.rays: $(B)/brush_rays $(B)/map_%.bin
	$^ > $@ || { cat $@; rm $@; exit 1; }
	@cat $@

check: $(B)/check.gba $(B)/mgba_run play rays
	rm -rf $(B)/check && mkdir -p $(B)/check
	$(B)/mgba_run $(B)/check.gba $(B)/check > $(B)/check.txt
	@diff <(grep '^WALK_HASH' $(B)/check.txt) <(grep '^WALK_HASH' $(B)/duel.txt) > /dev/null && \
		echo "the walk's hashes: the GBA and the PC agree" || { echo "WALK_HASH DIFFERS"; exit 1; }
	@diff <(grep '^CLIMB' $(B)/check.txt) <(grep '^CLIMB' $(B)/duel.txt) && grep -q '^CLIMB' $(B)/duel.txt && \
		echo "the ladders: the GBA and the PC climb them the same" || { echo "THE CLIMBS DIFFER"; exit 1; }
	@diff <(grep '^DOOR' $(B)/check.txt) <(grep '^DOOR' $(B)/duel.txt) && grep -q '^DOOR' $(B)/duel.txt && \
		! grep '^DOOR' $(B)/duel.txt | grep -v 'THE OTHER 0 SHUT TURNS BACK' && \
		echo "the doors: they open to their team alone, turn back from whoever is in the way, and shut, on the GBA as on the PC" || { echo "THE DOORS DIFFER"; exit 1; }
	@diff <(grep '^DUEL' $(B)/check.txt) <(grep '^DUEL' $(B)/duel.txt) && [ -s $(B)/duel.txt ] && \
		echo "the duels: the GBA and the PC play the same ones" || { echo "THE DUELS DIFFER"; exit 1; }
	@grep -q '^BRUSHES left out: 0$$' $(B)/check.txt || { echo "BRUSH ENTITIES WERE LEFT OUT"; exit 1; }
	@grep '^FRAME\|^EWRAM\|^[A-Z]*$$' $(B)/check.txt
	$(PYTHON) $(NT)/contact_sheet.py $(B)/check.png 8 $(B)/check/duel*.ppm

# What the native ladders say round each of ww_wstland4's, for the game's test_ladder_points.gd.
$(B)/ladder_points: ../native/tests/ladder_points.cpp $(NE)/walk.cpp $(NE)/*.h $(GAME)/player_config.h $(B)/tables.h
	$(HOSTCXX) -O2 -std=c++20 -Wall -Wextra -Wno-unused-parameter $(AXES) -DWALK_BODIES=64 -I$(GAME) -I$(NE) -I$(B) -I$(HOP)/include \
		-I$(HOP_GODOT)/src -I$(PMOVE)/src $(filter %.cpp,$^) -o $@
ladder_points: $(B)/ladder_points $(B)/map_ww_wstland4.bin $(B)/hulls_ww_wstland4.bin
	$(B)/ladder_points $(B)/map_ww_wstland4.bin $(B)/hulls_ww_wstland4.bin > ../src/tests/fixtures/ladder_points.csv

.PHONY: check play rays ladder_points
