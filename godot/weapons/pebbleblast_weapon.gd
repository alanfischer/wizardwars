class_name PebbleblastWeapon
extends PelletWeapon

## Pebble Blast — shotgun-style hitscan burst. Earth wizard's version of thornblast.


func _init() -> void:
	mana_cost = PEBBLE_MANA
	cooldown = PEBBLE_COOLDOWN
	_kind = Kind.PEBBLES
	_beam_color = Color(0.7, 0.5, 0.2, 1.0)
