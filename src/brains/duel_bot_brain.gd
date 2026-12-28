extends "duel_bot_brain_host.gd"
## A simple bot for the native builds: a Fire Wizard who duels one foe, fireballs from a distance and
## the staff up close. The game's own bots (src/bot/bot_brain.gd) know the maps and nine classes; this
## one only goes at whoever it sees. In GDScript all the same, so that it can be tested against its
## C++ (native/wizardwars/duel_bot_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

enum Hold { STAFF, FIREBALL }

const SWING_FROM := 1.4  # inside the staff's reach
const TOO_NEAR := 5.0  # nearer, a fireball's burst would catch the caster too: run in with the staff
const FAR := 14.0  # further, it closes in as it casts
const SIDESTEP := 1.25  # seconds one way before it may turn
const REACTION := 0.75  # seconds in sight before it first casts
const PATIENCE := 2.5  # seconds of running in with the staff before it casts even so: it can't get there
const LOST := 1.5  # seconds out of sight before it feels its way round what is between

var side := 1
var step_left := 0.0
var seen_for := 0.0
var lost_for := 0.0
var near_for := 0.0  # near, but not yet in the staff's reach


func think(dt: float) -> void:
	face(dt)
	step_left -= dt
	if step_left <= 0.0:
		step_left = SIDESTEP
		side = 1 if roll(2) == 0 else -1
	if not foe_seen():
		seen_for = 0.0
		lost_for += dt
		hold(Hold.STAFF, false)
		go(1, side if lost_for >= LOST else 0)
		return
	seen_for += dt
	lost_for = 0.0
	var gap := foe_distance()
	near_for = near_for + dt if gap > SWING_FROM and gap < TOO_NEAR else 0.0
	if gap <= SWING_FROM:
		hold(Hold.STAFF, faced())
		go(0, 0)
	elif not can_cast() or (gap < TOO_NEAR and near_for < PATIENCE):
		hold(Hold.STAFF, false)
		go(1, 0)
	else:
		hold(Hold.FIREBALL, faced() and seen_for >= REACTION)
		go(1 if gap > FAR else -1 if gap < TOO_NEAR else 0, side)
