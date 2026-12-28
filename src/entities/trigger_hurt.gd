class_name TriggerHurt
extends EntityBase
# trigger_hurt — area that damages players while inside.
# Negative "dmg" heals instead (CTriggerHurt::HurtTouch), capped at max_health.
# Whom it hurts and when is src/brains/hurt_brain.gd's, which the native builds share; this is its body.

const HurtBrain = preload("res://src/brains/hurt_brain.gd")

const SF_START_OFF := 1

# Half-Life SDK damage type bitflags (from "damagetype" entity key)
const DMG_BURN := 8
const DMG_FREEZE := 16
const DMG_SHOCK := 256

var _dmg: float
var _dmg_type: int  # GameConsts.DamageType
var brain := HurtBrain.new()
var _active: bool:
	get: return brain.on
var _target_key: String
var _area: Area3D
var _inside: Array[Node3D] = []  # whom the brain is being told of, by number


func _init() -> void:
	brain.body = self


func _ready() -> void:
	super()
	_dmg = parse_float(ent, "dmg", 10.0)
	var delay := parse_float(ent, "delay", 0.5)
	brain.delay = delay if delay > 0.0 else 0.5
	_dmg_type = _parse_damage_type(parse_int(ent, "damagetype", 0))
	_target_key = ent.get("target", "")
	brain.team_no = parse_int(ent, "team_no", 0)
	var spawnflags := parse_spawnflags(ent)

	brain.on = not (spawnflags & SF_START_OFF)

	_area = GoldSrcEntity.use_volume_as_trigger(self, GameConsts.MASK_PLAYER)
	# Findable by a point query, and pointing back here: what the volume hurts for is on the
	# entity, not the Area3D, and an entity with no collider looks this up rather than being
	# touched (SpatialQuery.hurt_volume_at).
	_area.collision_layer = GameConsts.MASK_HAZARD
	_area.monitorable = true
	_area.set_meta(&"hurt_volume", self)
	_area.body_entered.connect(_on_body_entered)
	_area.body_exited.connect(_on_body_exited)
	# Ticks only while something it can hurt is inside, like the original's HurtTouch.
	set_physics_process(false)


func _physics_process(delta: float) -> void:
	# Host-only: damage ticks and trigger firing are authoritative.
	# Client receives trigger toggle (_active state) via host broadcast.
	if not _area or _is_network_client():
		set_physics_process(false)
		return
	brain.think(delta)
	_inside.clear()
	if not _active or not brain.occupied:
		set_physics_process(false)


func _on_body_entered(body: Node3D) -> void:
	if not _active or _is_network_client():
		return
	if body is CharacterBody3D and body.has_method("take_damage"):
		set_physics_process(true)
		_inside.assign([body])
		brain.enter(0)
		_inside.clear()


# --- The brain's body (hurt_brain_host.gd) ---

func inside() -> int:
	_inside.assign(_area.get_overlapping_bodies().filter(
		func(b: Node3D) -> bool: return b is CharacterBody3D and b.has_method("take_damage")))
	return _inside.size()


func alive(who: int) -> bool:
	var body := _inside[who]
	return is_instance_valid(body) and body.get("is_alive")


func side(who: int) -> int:
	return _side_of(_inside[who])


func harm(who: int, entering: bool) -> bool:
	return _apply(_inside[who], entering)


func fire() -> void:
	if not _target_key.is_empty():
		TriggerSystem.fire(_target_key, self, TriggerSystem.Type.TOGGLE)


func _side_of(node: Node3D) -> int:
	var team = node.get("team")
	return HurtBrain.NO_SIDE if team == null else int(team)


## Damage (or heal, for negative dmg) one body. Returns false if it was skipped.
## deferred: take_damage can kill (spawning a corpse / changing collision), which mid
## body_entered callback re-enters the physics server and corrupts it (Linux segfault
## under load). Runs on the next idle instead. Healing can't kill, so it goes direct.
func _apply(body: Node3D, deferred := false) -> bool:
	if _dmg < 0.0:
		if not body.has_method("heal"):
			return false
		body.heal(-_dmg)
	elif deferred:
		body.call_deferred("take_damage", _dmg, _dmg_type)
	else:
		body.take_damage(_dmg, _dmg_type)
	return true


## Damage something that reported itself inside this volume — the path for entities an Area3D
## cannot see (a projectile is a bare Node3D). Same damage, type and team rule as a touch; the
## caller reports itself on ENTERING, so this hurts once per crossing rather than per tick.
func hurt(node: Node3D) -> bool:
	if _is_network_client() or not brain.hurts(_side_of(node)):
		return false
	return _apply(node)


func _on_body_exited(body: Node3D) -> void:
	if body is CharacterBody3D and _area.get_overlapping_bodies().is_empty():
		brain.empty()


func trigger(_activator: Node, _type: TriggerSystem.Type) -> void:
	brain.toggle()
	if _active:
		set_physics_process(true)


# Map Half-Life damagetype bitflags to GameConsts.DamageType.
# HL uses bitflags so a trigger can in theory combine types; in practice WW maps
# set a single flag. Test fire first since fire status is the primary intent.
func _parse_damage_type(flags: int) -> int:
	if flags & DMG_BURN:
		return GameConsts.DamageType.FIRE
	if flags & DMG_FREEZE:
		return GameConsts.DamageType.ICE
	if flags & DMG_SHOCK:
		return GameConsts.DamageType.LIGHTNING
	return GameConsts.DamageType.PHYSICAL
