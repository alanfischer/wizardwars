extends "hold_brain_host.gd"
## A spell that lasts for as long as it is held, the rays, Levitate and Invisibility: it is paid for once, as it begins, and then
## drinks a little mana all the while, till there is none. One copy for every build: Godot runs this (src/player.gd), and the
## native builds its C++ (native/wizardwars/hold_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.

const COOLDOWN := 0.1  # of Levitate and Invisibility: at once, all but

const LEVITATE_MANA := 5.0
const LEVITATE_DRAIN := 2.0  # a second
const LEVITATE_GRAVITY := 0.1  # of the whole
const LEVITATE_LIFT := 5.0  # metres a second up, as it begins

const INVISIBILITY_MANA := 8.0
const INVISIBILITY_DRAIN := 2.5

var paid := false


## What casting costs now. drain: what the spell drinks a second, 0 for one that isn't held.
func price(mana_cost: float, drain: float) -> float:
	return 0.0 if paid and drain > 0.0 else mana_cost


## It was cast.
func cast(drain: float) -> void:
	if drain > 0.0:
		paid = true


func let_go() -> void:
	paid = false


func think(dt: float, drain: float) -> void:
	if not paid:
		return
	drink(drain, dt)
	if mana_left() <= 0.0:
		paid = false
		ran_dry()
