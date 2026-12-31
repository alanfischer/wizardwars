class_name LightningStaffWeapon
extends Staff

func _init() -> void:
	super()
	element = GameConsts.Element.LIGHTNING
	staff_model_path = "models/staves/lightning.mdl"
	hand_model_path = "models/hands/lightning.mdl"
	hand_idle_anim = "staffidle"
	hand_attack_anims.assign(["staffmiss1", "staffmiss2", "staffmiss3"])
	hand_hit_anims.assign(["staffhit1", "staffhit2", "staffhit3"])
	player_attack_prefix = "staff"
