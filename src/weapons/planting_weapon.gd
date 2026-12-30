@abstract
extends Weapon

## What the phytomancer's two plant spells have in common in Godot. When a press plants, grows, tends, warns or takes down is
## src/shared/planter.gd's, which extends this, and its two spells'.

# Where the caster aims, during a call.
var _aim_from := Vector3.INF
var _aim_dir := Vector3.ZERO


func _ask(what: Callable, caster: Node3D, aim_from := Vector3.INF, aim_dir := Vector3.ZERO) -> Variant:
	_aim_from = aim_from
	_aim_dir = aim_dir
	return super(what, caster)


## A new one of script's at pos, on platform if it isn't null.
func _spawn(script: String, pos: Vector3, platform: Node3D, data: Dictionary) -> Node3D:
	var made: Node3D = NetworkManager.spawn_projectile(script, data.merged({
		"position": pos,
		"yaw": randf_range(-PI, PI),  # server-random, carried in spawn data for consistency
		"owner_peer_id": int(_caster.get("peer_id")),
		"team": int(_caster.get("team")),
	}), _caster)
	if made and is_instance_valid(platform):
		made.reparent(platform, true)
	return made


func now() -> float:
	return Time.get_ticks_msec() / 1000.0


func warn() -> void:
	SoundSystem.play_3d("misc/talk.wav", _caster.global_position)
