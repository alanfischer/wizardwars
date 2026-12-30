extends "planter_brain_host.gd"
## The phytomancer's two plants, as they are planted: the beanstalk, which grows for as long as the trigger is held, and the
## thornplant, which can be tended. There is one of each at most: with one standing, a press only warns, and another soon after takes
## it down for the next. One copy for every build: Godot runs this (src/weapons/beanstalk_weapon.gd, thornplant_weapon.gd), and the
## native builds its C++ (native/wizardwars/planter_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

const BEFORE := 2.0  # 80 GS * 0.025: they are planted this far ahead,
const GROUND := 1.125  # where there is ground no further than this above or below the caster's feet
const CONFIRM := 2.0  # the second press comes within this

const STALK_COOLDOWN := 0.5  # a segment each
const STALK_MANA := 5.0
const STALK_HEALTH := 80.0  # a segment's: one gone is all of it
const STALK_MENDS := 5.0
const STALK_MENDS_EVERY := 1.0
const SEGMENT := 1.125  # 45 GS * 0.025
const TRUNK := 0.4  # as wide as it is, and as it can be climbed
const REACH := 0.8

const THORN_COOLDOWN := 1.0
const THORN_MANA := 75.0
const TENDS_FROM := 3.0  # this near it, and more or less looking at it
const TENDS_FACING := 0.5
const MENDS_FROM := 1.0  # to mend a hurt one a little mana does a little

var building := false  # a stalk, and the caster stands still for it
var warned_at := -1.0


## Whether the press casts anything. Holding on always does.
func stalk_ready() -> bool:
	return building or not stands() or again()


func cast_stalk() -> void:
	if not building:
		if plant():
			building = true
			stand_still(true)
	elif not top_stands():
		let_go()
	elif not roof_within(SEGMENT):
		grow()


## The trigger, or the caster.
func let_go() -> void:
	if building:
		building = false
		stand_still(false)


func thorn_ready() -> bool:
	if not stands():
		return true
	if not tends():
		return again()
	if wants_nothing():
		warn()
		return false
	return true


## The mana it takes to cast at all, though it may then cost less.
func thorn_price() -> float:
	return MENDS_FROM if stands() and tends() and mendable() else THORN_MANA


## Returns what it cost.
func cast_thorn() -> float:
	if stands() and tends():
		warned_at = -1.0
		return tend(THORN_MANA)
	if plant():
		warned_at = -1.0
	return THORN_MANA


## Whether the caster is at their plant.
func tends() -> bool:
	return how_far() <= TENDS_FROM and facing() >= TENDS_FACING


func again() -> bool:
	if warned_at > 0.0 and now() - warned_at < CONFIRM:
		warned_at = -1.0
		take_down()
		return true
	warned_at = now()
	warn()
	return false
