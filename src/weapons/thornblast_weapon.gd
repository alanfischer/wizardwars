class_name ThornblastWeapon
extends PelletWeapon

## Thorn Blast — shotgun-style hitscan burst. Based on ww_thornblast.cpp.

const COOLDOWN := PelletsBrain.THORN_COOLDOWN
const MANA_COST := PelletsBrain.THORN_MANA


func _init() -> void:
	cooldown = COOLDOWN
	mana_cost = MANA_COST
	_kind = PelletsBrain.Kind.THORNS
	_beam_color = Color(0.4, 0.8, 0.1, 1.0)
