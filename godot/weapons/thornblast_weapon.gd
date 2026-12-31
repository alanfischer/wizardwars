class_name ThornblastWeapon
extends PelletWeapon

## Thorn Blast — shotgun-style hitscan burst. Based on ww_thornblast.cpp.


func _init() -> void:
	cooldown = THORN_COOLDOWN
	mana_cost = THORN_MANA
	_kind = Kind.THORNS
	_beam_color = Color(0.4, 0.8, 0.1, 1.0)
