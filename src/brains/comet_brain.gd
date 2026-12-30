extends "comet_brain_host.gd"
## What a comet is, a spawn guard's (trigger_comet), the archmage's or a combo's: its numbers, when it bursts and what that does. One
## copy for every build: Godot runs this (src/projectiles/comet.gd), and the native builds its C++
## (native/wizardwars/comet_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

const SKY := 25.6  # how far over whom it is after it starts: 1024 of GoldSrc's units
const SPEED := 16.0
const LIFETIME := 8.0  # in case it never gets there
const CLOSE := 1.25  # this near them it bursts
const DAMAGE := 200.0
const RADIUS := 5.0

# The archmage's spell.
const COOLDOWN := 3.0
const MANA := 45.0
const REACH := 102.4  # 4096 GS * 0.025
const FACING := 0.25  # they have to be this well before the caster: the cosine of how far to a side

var flying := true
var age := 0.0


func think(dt: float) -> void:
	if not flying:
		return
	age += dt
	if age >= LIFETIME or hunted_dead() or distance() < CLOSE or fly(dt):
		burst()


func burst() -> void:
	if not flying:
		return
	flying = false
	show_burst()
	hurt_near(DAMAGE, RADIUS)
	gone()


## The spell: whom it is for, of all there are, or -1. The one most nearly in the middle of the caster's view, not the nearest.
func pick() -> int:
	var best := -1
	var most := FACING
	for i in range(foes()):
		if how_far(i) <= REACH and facing(i) > most and in_sight(i):
			most = facing(i)
			best = i
	return best
