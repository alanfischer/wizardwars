class_name BeanstalkWeapon
extends "res://src/weapons/planting_weapon.gd"

## A stalk to climb, a segment at a time for as long as the trigger is held.

var _last_segment: Beanstalk
var _stalk_root: Beanstalk  # bottom-most segment (for owner tracking)
var _platform: Node3D  # moving brush the stalk rides, if any


func _init() -> void:
	cooldown = PlanterBrain.STALK_COOLDOWN
	mana_cost = PlanterBrain.STALK_MANA


func precache() -> void:
	AssetLoader.precache_model("models/beanstalk.mdl")
	SoundSystem.precache("spells/beanstalk_grow.wav")
	SoundSystem.precache("misc/talk.wav")


func can_fire(attacker: Node3D, _aim: Vector3 = Vector3.ZERO) -> bool:
	return _ask(_planter.stalk_ready, attacker)


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	if NetworkManager.is_authoritative_fire(attacker):
		_ask(_planter.cast_stalk, attacker, aim_from, aim_dir)
	elif not _planter.building:
		_freeze_player(attacker)
		_planter.building = true
	_fire_tail(attacker)
	return true


func stop_firing(attacker: Node3D, _secondary: bool = false) -> void:
	_ask(_planter.let_go, attacker)


func cleanup(attacker: Node3D) -> void:
	_ask(_planter.let_go, attacker)


func _freeze_player(attacker: Node3D) -> void:
	if "speed_multiplier" in attacker:
		attacker.set_meta("beanstalk_saved_speed", attacker.speed_multiplier)
		attacker.speed_multiplier = 0.0


func _unfreeze_player(attacker: Node3D) -> void:
	if "speed_multiplier" in attacker:
		var saved: float = attacker.get_meta("beanstalk_saved_speed", 1.0)
		attacker.speed_multiplier = saved
		if attacker.has_meta("beanstalk_saved_speed"):
			attacker.remove_meta("beanstalk_saved_speed")


# --- The planter's body (planter_brain_host.gd) ---

func stands() -> bool:
	var plants := PlantBehavior.of(_attacker)
	return plants != null and plants.has_beanstalk


func take_down() -> void:
	if NetworkManager.is_authoritative_fire(_attacker):
		PlantBehavior.of(_attacker).beanstalk._kill_chain(false)


func plant() -> bool:
	var ground := PlantBehavior.ground_before(_attacker, _aim_from, _aim_dir)
	if ground.is_empty():
		return false
	_platform = GoldSrcEntity.get_mover_root(ground.get("collider"))
	_last_segment = _segment_at(ground.position, true)
	if not _last_segment:
		return false
	_stalk_root = _last_segment
	var plants := PlantBehavior.of(_attacker)
	if plants:
		plants.set_beanstalk(_stalk_root)
	return true


func stand_still(still: bool) -> void:
	if still:
		_freeze_player(_attacker)
	else:
		_unfreeze_player(_attacker)
		_last_segment = null
		_platform = null


func top_stands() -> bool:
	return is_instance_valid(_last_segment)


func roof_within(height: float) -> bool:
	var query := PhysicsRayQueryParameters3D.create(_next_pos(), _next_pos() + Vector3(0, height, 0), GameConsts.MASK_WORLD)
	# exclude own segments so the check doesn't block on itself
	var excludes: Array[RID] = []
	var seg := _stalk_root
	while seg and is_instance_valid(seg):
		if seg._collision_body:
			excludes.append(seg._collision_body.get_rid())
		seg = seg.next_segment
	query.exclude = excludes
	return not _attacker.get_world_3d().direct_space_state.intersect_ray(query).is_empty()


func grow() -> void:
	var stalk := _segment_at(_next_pos(), false)
	if not stalk:
		return
	_last_segment.next_segment = stalk
	stalk.prev_segment = _last_segment
	_last_segment = stalk


func _next_pos() -> Vector3:
	return _last_segment.global_position + Vector3(0, PlanterBrain.SEGMENT, 0)


func _segment_at(pos: Vector3, is_first: bool) -> Beanstalk:
	return _spawn("res://src/monsters/beanstalk.gd", pos, _platform, {"is_first": is_first})
