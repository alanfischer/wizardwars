class_name PebbleblastWeapon
extends PelletWeapon

## Pebble Blast — shotgun-style hitscan burst. Earth wizard's version of thornblast.

const COOLDOWN := PelletsBrain.PEBBLE_COOLDOWN
const MANA_COST := PelletsBrain.PEBBLE_MANA


func _init() -> void:
	mana_cost = MANA_COST
	cooldown = COOLDOWN
	_kind = PelletsBrain.Kind.PEBBLES
	_beam_color = Color(0.7, 0.5, 0.2, 1.0)
