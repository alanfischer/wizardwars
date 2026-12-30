class_name SacrificeWeapon
extends Weapon

## Sacrifice — the sanomancer sacrifices themselves.
## Expands a white torus, heals nearby enemies by 300 (curing
## any poison in the process), flashes their screen white, then halves their health.
## The caster dies. The rules are RiteBrain's, which the native builds share; this is its body.

const RiteBrain = preload("res://src/brains/rite_brain.gd")

var _caster: Node3D
var _foes: Array[Node] = []  # those near


func _init() -> void:
	cooldown = RiteBrain.SACRIFICE_COOLDOWN
	mana_cost = RiteBrain.SACRIFICE_MANA


func precache() -> void:
	SoundSystem.precache("spells/healer_sacrifice.wav")


func fire(attacker: Node3D, _aim_from: Vector3 = Vector3.INF, _aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	_fire_tail(attacker)

	if not NetworkManager.is_authoritative_fire(attacker):
		return true

	_trigger_sacrifice(attacker)
	return true


func _trigger_sacrifice(attacker: Node3D) -> void:
	if not is_instance_valid(attacker):
		return
	if attacker.get("is_dead"):
		return
	_caster = attacker
	var brain := RiteBrain.new()  # one a cast: kept, it and the weapon would hold each other
	brain.body = self
	brain.cast(RiteBrain.Kind.SACRIFICE)
	_foes.clear()
	_caster = null


# --- The brain's body (rite_brain_host.gd) ---

func _origin() -> Vector3:
	return _caster.global_position + GameConsts.PLAYER_CENTER


func show_ring() -> void:
	ExplosionEffect.spawn(_caster.get_tree().current_scene, _origin(), true,
		"",             # no sprite
		Color.WHITE,    # light color
		"",             # no sound (already played on cast)
		1.0,
		Color(1.0, 1.0, 1.0, 0.9)  # white torus ring
	)


func foes_near(radius: float) -> int:
	var origin := _origin()
	for node in SpatialQuery.nodes_near(&"damageable", origin, radius):
		if node == _caster or not node.is_inside_tree() or Teams.nodes_friendly(_caster, node) or node.get("is_dead"):
			continue
		if origin.distance_to(SpatialQuery.collision_center(node)) <= radius:
			_foes.append(node)
	return _foes.size()


## heal() also clears poison/status effects
func bless(i: int, health: float) -> void:
	if _foes[i].has_method("heal"):
		_foes[i].heal(health, _caster, true)


## White screen blind on the target's client (no-op if non-player).
func blind(i: int) -> void:
	NetworkManager.send_screen_fade(Color(1, 1, 1, 1), 4.0, 5.0, true, _foes[i])


func life_of(i: int) -> float:
	var life: Variant = _foes[i].get("health")
	return float(life) if life != null else 0.0


func wound(i: int, damage: float) -> void:
	if _foes[i].has_method("take_damage"):
		_foes[i].take_damage(damage, GameConsts.DamageType.PHYSICAL, _caster)


## die() rather than a huge self-hit: the killing blow's size is what decides whether a
## body is left (GameConsts.damage_gibs), and the sanomancer leaves a corpse.
func perish() -> void:
	if _caster.has_method("die"):
		_caster.die()
