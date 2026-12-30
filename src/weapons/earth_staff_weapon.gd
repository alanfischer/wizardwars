class_name EarthStaffWeapon
extends Staff

func _init() -> void:
	super()
	element = GameConsts.Element.EARTH
	staff_model_path = "models/staves/earth.mdl"
	hand_model_path = "models/hands/earth.mdl"
	hand_idle_anim = "staffidle"
	hand_attack_anims.assign(["staffmiss1", "staffmiss2", "staffmiss3"])
	hand_hit_anims.assign(["staffhit1", "staffhit2", "staffhit3"])
	player_attack_prefix = "staff"
