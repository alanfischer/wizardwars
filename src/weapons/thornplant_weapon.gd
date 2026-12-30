class_name ThornplantWeapon
extends "res://src/weapons/planting_weapon.gd"

## A thornplant, or if theirs is near and they look at it, more made of that.

var _plant: Thornplant  # theirs, during a call, or null
var _last_actual_cost := PlanterBrain.THORN_MANA  # what the most recent fire() actually spent


func _init() -> void:
	cooldown = PlanterBrain.THORN_COOLDOWN
	mana_cost = PlanterBrain.THORN_MANA


func precache() -> void:
	for model_path in ["models/npc/thornbush1.mdl", "models/npc/thornbush2.mdl", "models/npc/thornbush3.mdl",
			"models/bushgibs.mdl", "models/npc/spore.mdl"]:
		AssetLoader.precache_model(model_path)
	for sound_path in ["spells/beanstalk_grow.wav", "monster/thornplant/thornplant_shoot.wav",
			"monster/thornplant/sporehit.wav", "misc/talk.wav"]:
		SoundSystem.precache(sound_path)


## The caster's own, or null.
static func _plant_of(attacker: Node3D) -> Thornplant:
	var plants := PlantBehavior.of(attacker)
	return plants.thornplant if plants != null and plants.has_thornplant else null


## Lowered only when the cast would just heal an injured plant, which can proceed
## with whatever mana is on hand rather than the full level-up cost.
func min_mana_to_fire(attacker: Node3D, aim_dir: Vector3 = Vector3.ZERO) -> float:
	var own := _plant_of(attacker)
	if own == null:
		# LocalPlayer never carries persistent-entity state itself online — set_thornplant()
		# only runs on the authoritative puppet. Fall back to it so the client-side mana
		# gate isn't blind to a plant it actually owns.
		own = _plant_of(NetworkManager.get_player(attacker.get("peer_id") if "peer_id" in attacker else 0))
	return _ask_of(own, _planter.thorn_price, attacker, Vector3.INF, aim_dir)


func actual_mana_cost(_caster: Node3D) -> float:
	return _last_actual_cost


func can_fire(attacker: Node3D, aim_dir: Vector3 = Vector3.ZERO) -> bool:
	return _ask_of(_plant_of(attacker), _planter.thorn_ready, attacker, Vector3.INF, aim_dir)


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	_last_actual_cost = mana_cost
	if NetworkManager.is_authoritative_fire(attacker):
		_last_actual_cost = _ask_of(_plant_of(attacker), _planter.cast_thorn, attacker, aim_from, aim_dir)
	_fire_tail(attacker)
	return true


## What the planter says for this caster, with that plant.
func _ask_of(own: Thornplant, what: Callable, attacker: Node3D, aim_from: Vector3, aim_dir: Vector3) -> Variant:
	_plant = own
	var said: Variant = _ask(what, attacker, aim_from, aim_dir)
	_plant = null
	return said


# --- The planter's body (planter_brain_host.gd) ---

func stands() -> bool:
	return is_instance_valid(_plant)


## destroy_plant()'s owner callback clears the player's plant ref.
func take_down() -> void:
	_plant.destroy_plant()


func plant() -> bool:
	var ground := PlantBehavior.ground_before(_attacker, _aim_from, _aim_dir)
	if ground.is_empty():
		return false
	var made: Thornplant = _spawn("res://src/monsters/thornplant.gd", ground.position, GoldSrcEntity.get_mover_root(ground.get("collider")), {
		"sync_state": true,  # ongoing anim/attack/level state rides sync_entity_state
		"level": 0,
	})
	var plants := PlantBehavior.of(_attacker)
	if plants:
		plants.set_thornplant(made)
	return true


func how_far() -> float:
	return _attacker.global_position.distance_to(_plant.global_position)


func facing() -> float:
	var aim := Combat.get_aim(_attacker, _aim_from, _aim_dir)
	return aim.aim_dir.normalized().dot((_plant.global_position - _attacker.global_position).normalized())


func wants_nothing() -> bool:
	return _plant.wants_nothing()


func mendable() -> bool:
	return not _plant.is_growing() and _plant.missing() > 0.0


func tend(cost: float) -> float:
	return _plant.upgrade(cost, _attacker.get("mana") if "mana" in _attacker else 0.0)
