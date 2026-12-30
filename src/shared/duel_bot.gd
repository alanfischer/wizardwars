@abstract
extends RefCounted
## A simple bot for the native builds: a wizard who duels one foe, a spell from a distance and the staff up close, or the staff
## alone if its class has no spell. The game's own bots (src/bot/bot.gd) know the maps and every spell; this one only goes
## at whoever it sees. In GDScript all the same, so that it can be tested against its C++ (native/wizardwars/duel_bot_gen.h,
## made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

enum Hold { STAFF, SPELL }

const SWING_FROM := 1.4  # inside the staff's reach
const TOO_NEAR := 5.0  # nearer, the burst of a spell that has one would catch the caster too: run in with the staff
const FAR := 14.0  # further, or further than its spell is good for, it closes in as it casts
const SIDESTEP := 1.25  # seconds one way before it may turn
const REACTION := 0.75  # seconds in sight before it first casts
const PATIENCE := 2.5  # seconds of running in with the staff before it casts even so: it can't get there
const NOTICES := 2.0  # as near as this it sees even who has made themselves invisible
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
	if (foe_hidden() and foe_distance() > NOTICES) or not foe_seen():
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
	elif not can_cast() or (bursts() and gap < TOO_NEAR and near_for < PATIENCE):
		hold(Hold.STAFF, false)
		go(1, 0)
	else:
		hold(Hold.SPELL, faced() and seen_for >= REACTION)
		go(1 if gap > FAR or gap > spell_range() else -1 if gap < TOO_NEAR else 0, side)


# --- Each build's own ---

## Whether its foe is alive and in plain view.
@abstract func foe_seen() -> bool

## Whether the foe has made themselves invisible.
@abstract func foe_hidden() -> bool

## How far off the foe is, metres.
@abstract func foe_distance() -> float

## Whether it has a spell, and the mana for it.
@abstract func can_cast() -> bool

## Whether that spell bursts, and hurts its caster too.
@abstract func bursts() -> bool

## From how far that spell is good, metres (Weapon.bot_range).
@abstract func spell_range() -> float

## Turns toward the foe, or where it last saw them.
@abstract func face(dt: float) -> void

## Whether it faces them.
@abstract func faced() -> bool

## Walks: ahead 1, 0 or -1, and across 1 to its right, 0 or -1.
@abstract func go(ahead: int, across: int) -> void

## Holds its staff (0) or its spell (1), the trigger down or not.
@abstract func hold(weapon: int, down: bool) -> void

## A number from 0 to n - 1.
@abstract func roll(n: int) -> int
