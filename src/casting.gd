@abstract
extends "shot.gd"
## Casting: what a spell asks of a wizard's mana, and takes. One that lasts for as long as it is held, the rays, Levitate and
## Invisibility, is paid for once, as it begins, and then drinks a little all the while, till there is none. Seconds.

const COOLDOWN := 0.1  # of Levitate and Invisibility: at once, all but

const LEVITATE_MANA := 5.0
const LEVITATE_DRAIN := 2.0  # a second
const LEVITATE_GRAVITY := 0.1  # of the whole
const LEVITATE_LIFT := 5.0  # metres a second up, as it begins

const INVISIBILITY_MANA := 8.0
const INVISIBILITY_DRAIN := 2.5

var paid := false


## Casts what the wizard holds, if they have the mana for it and it can be cast.
func cast() -> int:
	if not affords():
		return Shot.DENIED
	if not ready():
		return Shot.WARNED
	var drinks := drain()  # the cast may leave them holding something else
	if not perform():
		return Shot.REFUSED
	var cost := price(spent(), drinks)
	if cost > 0.0:
		spend(cost)
	if drinks > 0.0:
		paid = true
	return Shot.FIRED


func affords() -> bool:
	return mana_left() >= price(asks(), drain())


## What is left to pay of a cost. drinks: what the spell drinks a second, 0 for one that isn't held.
func price(cost: float, drinks: float) -> float:
	return 0.0 if paid and drinks > 0.0 else cost


func let_go() -> void:
	paid = false


func think(dt: float, drinks: float) -> void:
	if not paid:
		return
	drink(drinks, dt)
	if mana_left() <= 0.0:
		paid = false
		ran_dry()


# --- Each build's own ---

@abstract func mana_left() -> float

## The mana it takes to cast what they hold.
@abstract func asks() -> float

## What it drinks a second, 0 if it isn't held. Always 0 for a bot, who pays for each pulse instead.
@abstract func drain() -> float

## Whether it can be cast now. If not it has said so.
@abstract func ready() -> bool

## Does it; false if nothing came of it.
@abstract func perform() -> bool

## What that cast cost, once performed: what it asks, or less.
@abstract func spent() -> float

@abstract func spend(amount: float) -> void

## Takes dt seconds' worth, at so much a second, of what there is.
@abstract func drink(rate: float, dt: float) -> void

## There is none left: the spell is over, till the trigger is pressed anew.
@abstract func ran_dry() -> void
