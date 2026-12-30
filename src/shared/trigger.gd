@abstract
extends RefCounted
## The trigger: when a weapon fires, from the buttons held and the time that passed.

enum Shot {
	FIRED,
	REFUSED,  ## nothing happened
	DENIED,   ## short of mana: a repeating hold ends until a fresh press
	WARNED,   ## a warning press (confirm-before-destroy): the next press goes straight through
}

var fire_down := false  # the buttons, as think() last had them
var alt_down := false
var cooldown_ms := 0
var auto_firing := false
var charging := false
## The server makes a secondary wait out the cooldown as well, so a client can't spam a secondary
## with authoritative effects (clone). The shooter's view doesn't: a zoom toggle mid-cooldown works.
var secondary_waits := false


## ms on, with these buttons held.
func think(fire: bool, alt: bool, ms: int) -> void:
	var fire_was := fire_down
	var alt_was := alt_down
	fire_down = fire
	alt_down = alt
	cooldown_ms -= ms
	if cooldown_ms < 0:
		cooldown_ms = 0
	if not armed():
		return
	if fire and not fire_was:
		if charges():
			charging = cooldown_ms == 0 and charge_up()
		else:
			auto_firing = repeats()
			try_shot(false, 0.0, false)
	elif fire and auto_firing:
		try_shot(false, 0.0, false)
	elif fire_was and not fire:
		if auto_firing:
			let_go()
		elif charging:
			charging = false
			var charge := charge_down()
			if charge >= 0.0:
				try_shot(false, charge, true)
	if alt and not alt_was:
		try_shot(true, 0.0, false)


## Ends what the trigger was doing. A button still down has to come up and go down again.
func reset() -> void:
	cooldown_ms = 0
	auto_firing = false
	charging = false


## As reset(), for a shooter whose commands stop (death): a button down in the first command after
## counts as a fresh press, on both ends.
func clear() -> void:
	reset()
	fire_down = false
	alt_down = false


## A repeating weapon's hold ends: out of mana, a warning, or the button let go.
func let_go() -> void:
	if auto_firing:
		auto_firing = false
		hold_over()


func try_shot(secondary: bool, charge: float, released: bool) -> void:
	if cooldown_ms > 0 and not released and (secondary_waits or not secondary):
		return
	match pull(secondary, charge):
		Shot.FIRED:
			cooldown_ms = rest_ms()
		Shot.DENIED:
			let_go()
		Shot.WARNED:
			cooldown_ms = 0
			let_go()


# --- Each build's own ---

## Whether there is a weapon to fire.
@abstract func armed() -> bool

## Whether the weapon charges while held, and fires on its release.
@abstract func charges() -> bool

## Whether it fires again and again while held.
@abstract func repeats() -> bool

## How long after a shot the next can come.
@abstract func rest_ms() -> int

## One shot: a trigger.gd Shot.
@abstract func pull(secondary: bool, charge: float) -> int

## Starts charging; false if it can't.
@abstract func charge_up() -> bool

## The charge to fire with; below 0 if there was none.
@abstract func charge_down() -> float

## A repeating weapon's hold is over.
@abstract func hold_over() -> void
