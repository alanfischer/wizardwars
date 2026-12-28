extends FuncDoorBase
# What func_button (slides) and func_rot_button (turns) have in common: CBaseButton. A door that always comes
# back, pressed by +use, or by being touched or shot if the map says so.
#
# Spawnflags are the button's, not the door's: 256 is SF_BUTTON_TOUCH_ONLY, the inverse of the door's
# SF_USE_ONLY. Without it a button is +use / damage only, never touch.
const SF_TOUCH_ONLY := 256

var _shootable := false  # "health" key: any damage presses the button (CBaseButton::TakeDamage)


func _parse_common_properties(p_ent: Dictionary) -> void:
	super(p_ent)
	wait_time = parse_float(ent, "wait", 1.0)  # doors default to 3
	brain.always_returns = true
	_shootable = parse_float(ent, "health", 0.0) > 0.0


## The last of _ready(), once the body is built.
func _finish(aabb: AABB) -> void:
	if spawn_flags & SF_TOUCH_ONLY:
		_setup_touch_area(aabb)
	EntityRender.apply_render_properties(self, ent)


## CBaseButton::ObjectCaps — a button is +usable unless it has a "health" key,
## in which case it is shot, not pressed. (Touch-only buttons stay +usable too.)
func is_player_usable() -> bool:
	return not _shootable


## Pressed: the wait, and coming back out after it, are the brain's.
func at_top() -> void:
	set_texture_frame(1)  # CBaseButton::TriggerAndWait: use alternate textures
	_fire_target()


## CBaseButton::ButtonUse drops a trigger that lands mid-move, whoever can work it.
func _is_scripted_mover() -> bool:
	return false


func fall() -> void:
	set_texture_frame(0)  # CBaseButton::ButtonReturn
	super()


## A button with a "health" key is pressed by any hit, whatever the amount —
## the health pool is never depleted, so shooting it repeatedly keeps working.
func take_damage(_amount: float, _type: int = GameConsts.DamageType.PHYSICAL,
		attacker: Node3D = null) -> void:
	if not _shootable or _is_network_client():
		return
	if not _check_team(attacker):
		return
	# Deferred for the same reason the touch path is: moving an AnimatableBody3D
	# from inside a physics query re-enters the physics server mid-step.
	call_deferred("_door_activate", attacker)


## CBaseButton has no Blocked handler, so a blocked button just stalls against
## whatever is in the way and finishes its move once that clears.
func _handle_blocked(_blocker: CharacterBody3D) -> void:
	_hold_for_blocker()
