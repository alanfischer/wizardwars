extends Weapon

## What the phytomancer's two plant spells have in common. When a press plants, grows, tends, warns or takes down is PlanterBrain's,
## which the native builds share; a spell is its body (planter_brain_host.gd), but only during a call, or the two would keep each
## other alive.

const PlanterBrain = preload("res://src/brains/planter_brain.gd")

var _planter := PlanterBrain.new()
var _attacker: Node3D  # during a call, and where they aim
var _aim_from := Vector3.INF
var _aim_dir := Vector3.ZERO


## What the planter says for this caster.
func _ask(what: Callable, attacker: Node3D, aim_from := Vector3.INF, aim_dir := Vector3.ZERO) -> Variant:
	_attacker = attacker
	_aim_from = aim_from
	_aim_dir = aim_dir
	_planter.body = self
	var said: Variant = what.call()
	_planter.body = null
	_attacker = null
	return said


## A new one of script's at pos, on platform if it isn't null.
func _spawn(script: String, pos: Vector3, platform: Node3D, data: Dictionary) -> Node3D:
	var made: Node3D = NetworkManager.spawn_projectile(script, data.merged({
		"position": pos,
		"yaw": randf_range(-PI, PI),  # server-random, carried in spawn data for consistency
		"owner_peer_id": int(_attacker.get("peer_id")),
		"team": int(_attacker.get("team")),
	}), _attacker)
	if made and is_instance_valid(platform):
		made.reparent(platform, true)
	return made


# --- The planter's body ---

func now() -> float:
	return Time.get_ticks_msec() / 1000.0


func warn() -> void:
	SoundSystem.play_3d("misc/talk.wav", _attacker.global_position)
