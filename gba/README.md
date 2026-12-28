# Wizard Wars on the Game Boy Advance

A first slice: you and a bot, both Fire Wizards, with the staff and the fireball, on `ww_wstland4`. It
runs on [lite-godot](https://github.com/alanfischer/lite-godot), and has only been run in an emulator
(mGBA) so far.

```sh
git submodule update --init --recursive extern/lite-godot extern/pmove-godot extern/hop-godot-native
make -C gba          # gba/build/wizardwars.gba
make -C gba check    # plays a minute of it in mGBA, and on the PC, which must agree tick for tick
```

`extern/lite-godot/gba/gba.mk` lists what it needs installed.

| Key | |
|---|---|
| D-pad | walk, turn |
| L, R | strafe |
| A | jump |
| B | swing or cast (held, the staff swings again and again) |
| Select + left or right | the other spell |
| Select + up or down | look up or down |
| Select + L or R | the view: half the rows (the fastest), more, the whole screen |
| Start | fly, for looking round the map |

## One copy of the rules

The rules are GDScript in `src/brains/`, and the game itself runs on them:

| Script | In the game | On the GBA |
|---|---|---|
| `trigger_brain.gd`: when a held button fires, cooldowns | `FireControl` extends it | both wizards' |
| `fireball_brain.gd`: a fireball's numbers, flight and burst | `Fireball` is its body | `duel.h`'s `ball` |
| `staff_brain.gd`: a staff's blow | every `Staff` | `duel.h`'s `wizard` |
| `duel_bot_brain.gd`: this build's simple bot | not used | `duel.h`'s `rival` |

`gdsub.py` turns each into C++ (`native/wizardwars/*_gen.h`). After changing one:

```sh
python3 extern/lite-godot/tools/gdsub.py src/brains/fireball_brain.gd native/wizardwars/fireball_gen.h \
    --namespace fireball --forward
native/tests/run.sh    # GODOT=path if godot isn't on the path
```

What a brain can't know (what a ray meets, who is near a blast, what mana is left) its body answers: a
node in Godot, `native/wizardwars/duel.h` here.

## Ladders

Walk into one to climb it, looking level or up; back off to climb down; A jumps off. What climbing does is
pmove-godot's, in GDScript for the game and C++ here, held together by `tests/ladder_cases.csv` there.
Where the ladders are is each build's own to find, through hop: `func_ladder.gd`'s `Area3D`s in the game,
lite-godot's `ladders.h` here. `make -C gba ladder_points` writes what `ladders.h` says all round each of
`ww_wstland4`'s, and the game's `test_ladder_points.gd` asks the game the same.

## The sky

The map's own skybox, `night`, made into one picture all the way round by lite-godot's converter
(`convert.py --panorama`). It is exact at the middle of a level view; looking well up, the stars at the
sides are a little out of place.

## What is not here yet

- The other seven classes, the Fire Wizard's other spells, satchels, items and goals.
- Doors and the map's other moving pieces: they are neither drawn nor solid. And the bot climbs no
  ladders.
- The game's own bots, which find their way by waypoints. This bot only goes at whoever it sees, so
  both wizards start in sight of each other instead of in their bases, and a bot that has been out
  of the fight for 8 seconds is put back in it.

The sprites are the game's own models, rendered by `native/tools/render_sprites.gd`.
