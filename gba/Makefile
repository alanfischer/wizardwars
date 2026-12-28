# Wizard Wars on the GBA: a duel of two Fire Wizards on one map (../native/wizardwars), on lite-godot.
#
#   make           build/wizardwars.gba
#   make check     the duel played by the autopilot in mGBA, headless: the walk's hash and the duel,
#                  second by second, must be what the PC makes of them; frames as build/check.png
#   make play      the same duel on the PC alone (build/duel.txt)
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
MAPS      := build/map.bin
include $(LITE)/gba/gba.mk

MAP       ?= ww_wstland4
MAP_BSP   := ../maps/$(MAP).bsp
WADS      := ../ww_wad.wad ../ww_base.wad
WAYPOINTS := $(wildcard ../maps/waypoints/$(MAP).gen_wpt)
# The sprite sheets (../native/tools/render_sprites.gd), and their animations in anims.h's order.
ANIMS     := idle,run,staff,cast,die
SPRITES   := $(GAME)/sprites
SHEETS    := red heldstaff heldfire
# The sounds, by the names duel.h plays them by.
SOUNDS    := fireball_cast=spells/fireball_cast explode=ambience/explode3 staff_hit=spells/staff_hitbod1 staff_miss=spells/staff_miss1
SOUND_N   := $(foreach s,$(SOUNDS),$(word 1,$(subst =, ,$(s))))

all: $(B)/wizardwars.gba

$(B)/map.bin: $(NT)/convert.py $(NT)/axes.py $(NT)/ground.py $(NT)/sky.py $(MAP_BSP) $(WADS) $(WAYPOINTS) | $(B)
	$(PYTHON) $(NT)/convert.py $(MAP_BSP) $(WADS) --sky ../sky --panorama $(if $(WAYPOINTS),--waypoints $(WAYPOINTS)) -o $@
$(B)/map_hulls.bin: $(NT)/convert_hulls.py $(NT)/axes.py $(MAP_BSP) | $(B)
	$(PYTHON) $< $(MAP_BSP) -o $@

$(B)/sheet_%.bin: $(SPRITES)/%.png $(SPRITES)/%.json $(NT)/sprites.py | $(B)
	$(PYTHON) $(NT)/sprites.py $< --anims $(ANIMS) -o $@
define sound_rule
$(B)/snd_$(word 1,$(subst =, ,$(1))).bin: ../sounds/$(word 2,$(subst =, ,$(1))).wav $(NG)/sound.py | $(B)
	$(PYTHON) $(NG)/sound.py $$< -o $$@
endef
$(foreach s,$(SOUNDS),$(eval $(call sound_rule,$(s))))

$(B)/resources.res: $(NT)/resources.py $(foreach s,$(SHEETS),$(B)/sheet_$(s).bin) $(foreach s,$(SOUND_N),$(B)/snd_$(s).bin)
	$(PYTHON) $(NT)/resources.py $(foreach s,$(SHEETS),$(s)=$(B)/sheet_$(s).bin) $(foreach s,$(SOUND_N),$(s)=$(B)/snd_$(s).bin) -o $@

$(B)/gamedata.o: src/gamedata.S $(B)/map.bin $(B)/map_hulls.bin $(B)/resources.res
	$(CC) $(ARCH) -DMAP_BLOB='"$(B)/map.bin"' -DMAP_HULLS='"$(B)/map_hulls.bin"' -DRESOURCE_PACK='"$(B)/resources.res"' -c $< -o $@

$(eval $(call gba_rom,wizardwars,WIZARDWARS,,WWAR))
$(eval $(call gba_rom,check,WIZWARSCHK,-DGBA_CHECK))

# The duel on the PC: the same game and engine, with the autopilot at the keys.
$(B)/duel: ../native/tests/duel.cpp $(GAME)/game.cpp $(NE)/loop.cpp $(NE)/walk.cpp $(NE)/render.cpp $(NE)/ground.cpp \
           $(NE)/hud.cpp $(NE)/sprites.cpp $(GAME)/*.h $(NE)/*.h $(B)/tables.h
	$(HOSTCXX) -O2 -g -std=c++20 -Wall -Wextra -Wno-unused-parameter $(AXES) -I$(GAME) -I$(NE) -I$(B) -I$(HOP)/include \
		-I$(HOP_GODOT)/src -I$(PMOVE)/src $(filter %.cpp,$^) -o $@
play: $(B)/duel $(B)/map.bin $(B)/map_hulls.bin $(B)/resources.res
	$(B)/duel $(B)/map.bin $(B)/map_hulls.bin $(B)/resources.res > $(B)/duel.txt

check: $(B)/check.gba $(B)/mgba_run $(B)/walk_hash play
	rm -rf $(B)/check && mkdir -p $(B)/check
	$(B)/mgba_run $(B)/check.gba $(B)/check > $(B)/check.txt
	@$(B)/walk_hash map $(B)/map.bin $(B)/map_hulls.bin > $(B)/walk_hash.txt
	@diff <(grep '^WALK_HASH' $(B)/check.txt) $(B)/walk_hash.txt > /dev/null && \
		echo "the walk's hash: the GBA and the PC agree" || { echo "WALK_HASH DIFFERS"; exit 1; }
	@diff <(grep '^CLIMB' $(B)/check.txt) <(grep '^CLIMB' $(B)/duel.txt) && grep -q '^CLIMB' $(B)/duel.txt && \
		echo "the ladders: the GBA and the PC climb them the same" || { echo "THE CLIMBS DIFFER"; exit 1; }
	@diff <(grep '^DUEL' $(B)/check.txt) <(grep '^DUEL' $(B)/duel.txt) && [ -s $(B)/duel.txt ] && \
		echo "the duel: the GBA and the PC play the same one" || { echo "THE DUEL DIFFERS"; exit 1; }
	@grep '^FRAME\|^EWRAM' $(B)/check.txt
	$(PYTHON) $(NT)/contact_sheet.py $(B)/check.png 8 $(B)/check/duel*.ppm

# What the native ladders say round each of ww_wstland4's, for the game's test_ladder_points.gd.
$(B)/ladder_points: ../native/tests/ladder_points.cpp $(NE)/walk.cpp $(NE)/*.h $(GAME)/player_config.h $(B)/tables.h
	$(HOSTCXX) -O2 -std=c++20 -Wall -Wextra -Wno-unused-parameter $(AXES) -DWALK_BODIES=64 -I$(GAME) -I$(NE) -I$(B) -I$(HOP)/include \
		-I$(HOP_GODOT)/src -I$(PMOVE)/src $(filter %.cpp,$^) -o $@
ladder_points: $(B)/ladder_points $(B)/map.bin $(B)/map_hulls.bin
	$(B)/ladder_points $(B)/map.bin $(B)/map_hulls.bin > ../src/tests/fixtures/ladder_points.csv

.PHONY: check play ladder_points
