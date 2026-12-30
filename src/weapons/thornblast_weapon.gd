class_name ThornblastWeapon
extends PelletWeapon

## Thorn Blast — shotgun-style hitscan burst. Based on ww_thornblast.cpp.


func _init() -> void:
	cooldown = PelletsBrain.THORN_COOLDOWN
	mana_cost = PelletsBrain.THORN_MANA
	_kind = PelletsBrain.Kind.THORNS
	_beam_color = Color(0.4, 0.8, 0.1, 1.0)
