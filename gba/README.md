# Wizard Wars on the Game Boy Advance

You, as any of the nine wizards, on `ww_wstland4`, `ww_chasm`, `ww_2fort` or `ww_checkmate`, alone or against a
bot that is any of them too. The menu chooses all three. It runs on [lite-godot](https://github.com/alanfischer/lite-godot), and has only been run in an emulator
(mGBA) so far.

```sh
git submodule update --init --recursive extern/lite-godot extern/pmove-godot extern/hop-godot-native
make -C gba          # gba/build/wizardwars.gba
make -C gba -j8 check    # plays each map in mGBA, all at once, and on the PC, which must agree tick for tick
```

`extern/lite-godot/gba/gba.mk` lists what it needs installed.

| Key | |
|---|---|
| D-pad | walk, turn |
| L, R | strafe |
| A | jump |
| B | swing or cast (held, the staff swings again and again) |
| Select + left or right | the next spell, or the one before |
| Select + up or down | look up or down |
| Select + B | use what you look at: a button |
| Select, then L or R | the view: half the rows (the fastest), more, the whole screen |
| Start | fly, for looking round the map |
| Select + Start | back to the menu |

In the menu, left and right choose the map, up and down who you are, L and R who you are against (nobody, at first), and A plays.

## The wizards

| Wizard | Spells here, besides the staff |
|---|---|
| Archmage | Missile, Comet |
| Sanomancer (life) | Dual Missile, Life Ray, Force Blast, Sacrifice |
| Necromancer (death) | Poison Missile, Death Ray, Skull, Grimfeast |
| Pyromancer (fire) | Missile, Flame Lick, Fireball, Fissure |
| Cryomancer (ice) | Mind Missile, Ice Poke, Freeze Ray, Invisibility |
| Fulgomancer (lightning) | Lightning Bolt, Spot Bolt |
| Phytomancer (nature) | Missile, Thornblast, Beanstalk, Thornplant |
| Geomancer (earth) | Rolling Stone, Pebbleblast, Bird, Bear Form |
| Aeromancer (wind) | Mind Missile, Updraft, Levitate, Clone |

Their speed, health and spells are the game's own: `native/tools/wizards.py` makes `wizards_gen.h` of its scripts, and
`native/tests/run.sh` checks that it is up to date. They have all their spells (`spells.h`).

Looking up and down is slow on a pad, so your shots and your staff aim themselves: face the other wizard, within ten degrees or so,
and they go as high or as low as they must, and a few degrees to the side. The game itself does not do this. A shot sixty degrees
or more from them, as a fireball at your own feet is, goes where you look.

Fire burns for five seconds, or till you are in water. Poison lasts till you are healed, or have 1 health left. Ice takes the
grip from your feet. The screen says which you have, over your health, and the bot has a light on it: orange, green or pale blue.

A stone falls as it goes, so it is thrown as high as it takes to come down on them, and a comet is called down on whoever you face.

The rays, Levitate and Invisibility are paid for once and then drink mana for as long as B is held; the screen says HIDDEN while nobody
sees you. The game's own bots see you all the same, but this one loses you, unless you are within two metres. A bear has a bite and
the way back; it drinks mana too, and out of it is a wizard again. Grimfeast wants a body, and whoever dies of more than 30 harm at once
leaves none, as in the game.

Hold B to charge a Spot Bolt: the dot where it will strike goes from yellow to red. It is whole after 11 seconds, crackles from 12, and
goes off in your hand at 16. There is no zoom. Hold B for a Beanstalk too, which grows a piece at a time while you stand still, up to 24
of them; walk at it and look up to climb it. A Thornplant takes ten seconds to grow. Cast at it again from near by to make more of it, or
to mend it. The screen says what health your plants have (a stalk's, that of its weakest piece). Casting either spell again elsewhere asks
first: do it twice within two seconds, and the old one goes. A Fissure holds you still for three seconds. For a Clone you must be running;
the bot goes after the wrong one of you half the time, till it fades or you hurt the bot. The bot itself plants nothing, opens no
fissures, sends no clones, and doesn't charge a Spot Bolt.

A body here is one box, so there is no hitting a head for twice the harm, as the game's beams do.

## One copy of the rules

The rules are GDScript in `src/brains/`, and the game itself runs on them:

| Script | In the game | On the GBA |
|---|---|---|
| `trigger_brain.gd`: when a held button fires, cooldowns | `FireControl` extends it | both wizards' |
| `fireball_brain.gd`: a fireball's numbers, flight and burst | `Fireball` is its body | `duel.h`'s `ball` |
| `bolt_brain.gd`: the missiles' and ice shards' numbers, flight and hit | `Bolt` is its body | `duel.h`'s `dart` |
| `pellets_brain.gd`: a Thornblast's or a Pebbleblast's pellets | `PelletWeapon` is its body | `duel.h`'s `wizard` |
| `ray_brain.gd`: the three rays' and the lightning bolt's numbers, and what they do to whom they meet | `RayWeapon` and `LightningboltWeapon` are its bodies | `duel.h`'s `arena::pulse` |
| `burst_brain.gd`: Flame Lick, Updraft and Force Blast | each one's weapon is its body | `duel.h`'s `arena::burst_of` |
| `status_brain.gd`: burning, poison and frost | `StatusLogic` has one for each target | `duel.h`'s `wizard` |
| `staff_brain.gd`: a staff's blow | every `Staff` | `duel.h`'s `wizard` |
| `duel_bot_brain.gd`: this build's simple bot | not used | `duel.h`'s `rival` |
| `door_brain.gd`: when a door opens, waits, shuts and turns back | `FuncDoorBase` is its body | `doors.h` |
| `goal_brain.gd`: whom a pickup or goal is for, and when it is back | `InfoTFGoal` is its body | `goals.h`'s `goal` |
| `item_brain.gd`: who can take a flag, and how it is dropped and goes home | `ItemTFGoal` is its body | `goals.h`'s `item` |
| `goal_rules_brain.gd`: what a goal or flag asks for, and what it does to the others, the scores and the wizards | `TFGoalBase` is its body | `goals.h`'s `deed` |
| `train_brain.gd`: where a train goes next, when it waits, and what setting it off does | `FuncTrain` is its body | `trains.h` |
| `hurt_brain.gd`: whom a `trigger_hurt` hurts, and when | `TriggerHurt` is its body | `hurts.h` |
| `touch_brain.gd`: when a volume fires what it is for, and again | `TriggerMultiple` is its body | `chains.h`'s `volume` |
| `relay_brain.gd`: what fires others, at once or in turn | `MultiManager` and `TriggerRelay` are its bodies | `chains.h`'s `relay` |
| `potatoc_brain.gd`: the language of the maps' scripts | `PotatoC` is its body | `scripts.h` |
| `spawns_brain.gd`: which spawn points a round begins with, and which one you get | `SpawnSystem` is its body | `spawns.h` |
| `comet_brain.gd`: a comet, a spawn guard's or the archmage's, and whom that is for | `Comet` and `CometWeapon` are its bodies | `duel.h`'s `meteor` and `arena::call_comet` |
| `homing_brain.gd`: how what seeks someone finds them and keeps to them | `HomingBehavior` is its body | `duel.h`'s `hunter` |
| `seeker_brain.gd`: a skull and a bird | `Skull` and `Bird` are its bodies | `duel.h`'s `hunter` |
| `stone_brain.gd`: a rolling stone's numbers, and what it does to what it hits | `RollingStone` is its body | `duel.h`'s `boulder` |
| `hold_brain.gd`: a spell that lasts while it is held, and its mana | `Player` is its body | `duel.h`'s `wizard` |
| `bear_brain.gd`: the geomancer as a bear | `Player` is its body | `duel.h`'s `wizard` |
| `fissure_brain.gd`: a fissure | `Fissure` is its body | `duel.h`'s `rift` |
| `charge_brain.gd`: a Spot Bolt's charge, and what it is worth | `ChargeBehavior` has one | `duel.h`'s `wizard` |
| `clone_brain.gd`: when a clone can be cast, where it and its caster go, and how long it lasts | `CloneWeapon` and `WizardClone` are its bodies | `duel.h`'s `likeness` |
| `planter_brain.gd`: when a press plants a stalk or a thornplant, grows it, tends it or takes it down | `BeanstalkWeapon` and `ThornplantWeapon` are its bodies | `duel.h`'s `stalk` and `thorns` |
| `thornplant_brain.gd`: a thornplant, at each of its sizes | `Thornplant` is its body | `duel.h`'s `thorns` |
| `vitals_brain.gd`: the health of what has some | `HealthBehavior` is one | `duel.h`'s `stalk` and `thorns` |
| `rite_brain.gd`: Sacrifice and Grimfeast | each one's weapon is its body | `duel.h`'s `arena::rite_of` |

`gdsub.py` turns each into C++ (`native/wizardwars/*_gen.h`). After changing one:

```sh
python3 extern/lite-godot/tools/gdsub.py src/brains/fireball_brain.gd native/wizardwars/fireball_gen.h \
    --namespace fireball --forward
native/tests/run.sh    # GODOT=path if godot isn't on the path
```

What a brain can't know (what a ray meets, who is near a blast, who is in a door's way, what mana is left) its body answers: a
node in Godot, `native/wizardwars/` here.

## Maps

`native/wizardwars/maps.h` lists them. In mGBA, in the half-rows view, over the check's duel and then its chains and flags:

| Map | Faces | A frame, on average |
|---|---|---|
| `ww_wstland4` | 2,381 | 46 ms, 22 fps |
| `ww_chasm` | 9,679 | 55 ms, 18 fps |
| `ww_2fort` | 7,044 | 66 ms, 15 fps |
| `ww_checkmate` | 3,148 | 45 ms, 22 fps |

`ww_chasm`'s sun is on a lightstyle that the map's script dims as the storm comes; the converter is told
what it is at the start of a round (`--style 42=f`), and there it stays.

A map's pickups that give health or mana work (`goals.h`): `ww_chasm`'s crystals and `ww_wstland4`'s
backpacks, each for the team it is for. The crystals are the map's own, and stay when they are taken, as in
the game; the backpacks, which are models, are drawn as a light. Its `trigger_hurt`s work too: a fall into
the chasm is deadly.

Its brush entities are drawn, stand in the way and can move, all of them alike (lite-godot's `brushes.h`).
What moves them is the game's: `doors.h` slides a `func_door` or a button as `door_brain.gd` says, and the
map's own chains show and hide its walls.
`make check` walks a wizard of each team at every door, and holds what is drawn against rays (`make rays`).

## Lifts and trains

What slides takes whoever stands on it along and pushes whoever is in its way (lite-godot's `pushers.h`, with pmove-godot's
`carry`, which is written in GDScript for the game and in C++ here, and held together by `tests/carry_cases.csv` there). If someone can't be moved, a door turns back
and a train waits, and both hurt them, as their brains say. The lifts of these maps are doors that go up: `ww_2fort`'s takes you
from the sewers to the top. `ww_checkmate`'s chess pieces are trains, `func_train`s that go from one `path_corner` to the next.
Between two ticks they are drawn part of the way, as you are. `make check` rides both, and gets in a chess piece's way.

A flag that lies on a lift stays where it is, and trains make no sound: no map here gives one any.

## Chains and scripts

`chains.h` is what sets off what, by `target` and `targetname`: volumes you walk into, relays, `multi_manager`s, the
maps' PotatoC scripts, and through them doors, walls, goals, `trigger_hurt`s, spawn points, comets, sounds and words.
Nothing of a map is written into the game. So on `ww_chasm` the map's own script starts the round, sends everyone to
their base and takes the walls away after 30 seconds; a point is taken by walking to it, which scores, puts up your
flag and opens the spawn points by it; the guard of the other team's base drops a comet on you; and the pit costs a
point and sends you back. On `ww_wstland4` the buttons set the soldiers talking.

`make check` has the autopilot do each of those, and stops if one didn't happen. It also stops if a map had more of
anything than there is room for, or if the stack came within 400 bytes of full: scripts set each other off.

## Flags

On a map with something to carry off (`item_tfgoal`: grails, in this game), all but `ww_chasm` here, you take red's grail
back to your own base to score, by the map's own goals. Die with it
and it lies there till its pause is over, then goes home. The scores are over your health; the map's words are
the game's (`native/tools/messages.py` makes `messages_gen.h` of `goal_messages.gd`). `make check` has the autopilot
take it, die with it, wait for it to go home, and bring it back.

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

- Satchels, and the spells two wizards make together.
- A skull or a bird can't be shot down, nor a skull set alight by a friend; and what is left of one that hits a wall doesn't fall.
- Goals on a timer, and the announcer.
- Of what chains set off: glows, beams and fades of the screen.
- What turns (doors, buttons, `func_tracktrain` and `func_platrot`), and buttons that are shot: they stand still. `func_plat`, which no
  map of the game has.
- A bot that climbs ladders or takes lifts.
- The game's own bots, which find their way by waypoints. This bot only goes at whoever it sees, so
  it starts in sight of you, or in its base if nowhere is, and a bot that has been out of the fight for 8
  seconds is put back in it. It doesn't go for the flags or the points. You start at your team's spawn points.

The maps' weather, and light that changes, are left out on purpose.

The sprites are the game's own models, rendered by `native/tools/render_sprites.gd`.
