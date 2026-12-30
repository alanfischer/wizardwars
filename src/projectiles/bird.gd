class_name Bird
extends "res://src/projectiles/seeker.gd"

## Homing bird for the earth wizard — faster than skull, weaker homing, direct-hit only (no AoE).
##
## A bird that spends itself on a body, or runs out of life, climbs away and fades out. A bird
## that runs into world geometry dies there and leaves a body that falls.
## Its numbers and what becomes of it are SeekerBrain's, which the native builds share; this is its body.

const SPEED := SeekerBrain.BIRD_SPEED
const PROJECTILE_HP := 20.0
const MODEL := "models/npc/bird.mdl"
const MODEL_YAW := PI * 0.5    # the .mdl faces +X; see reference on GoldSrc model facing
## What is left of a bird that took a big enough hit — see _shot_down. A bird's worth of
## debris, which is barely any: five pieces inside half a metre. It bursts with the same flesh
## and the same squelch every other body does (GibEffect.FLESH_BURST_SOUND), there being no
## bird death sound in the assets.
const GIB_EXTENT := Vector3(0.4, 0.4, 0.4)
const GIB_COUNT := 5


func setup(data: Dictionary, is_host := true) -> void:
	_setup_seeker(SeekerBrain.Kind.BIRD, PROJECTILE_HP, _shot_down, data, is_host)


func _ready() -> void:
	_orient_to_direction()

	_model = AssetLoader.load_model(MODEL)
	if _model:
		_model.rotation.y = MODEL_YAW
		add_child(_model)
		var anim_player: AnimationPlayer = _model.find_child("AnimationPlayer")
		if anim_player:
			var anims := anim_player.get_animation_list()
			if anims.size() > 0:
				var anim_res := anim_player.get_animation(anims[0])
				anim_res.loop_mode = Animation.LOOP_LINEAR
				anim_player.play(anims[0])

	if _is_host:
		_register_entity({
			"script_path": "res://src/projectiles/bird.gd",
			"position": position,
			"direction": direction,
			"team": team,
		})


func _physics_process(delta: float) -> void:
	if _is_host:
		_forget_freed_owner()
		if _process_pending_death(delta):
			return
		_brain.think(delta)
	else:
		# Where it is and when it is gone are the host's; a copy only fades when its time is up.
		_age += delta
		if _age >= SeekerBrain.BIRD_LIFE:
			_brain.leave()
	_orient_to_direction()


# --- The brain's body (seeker_brain_host.gd) ---

func strike(damage: float) -> void:
	_victim.take_damage(damage, GameConsts.DamageType.PHYSICAL, owner_node)


## The bird is done — it spent its hit, or it ran out of life with nothing to chase — so it
## climbs away, fading as it goes. On its way out it is scenery: it touches nothing and
## nothing touches it, it just thins out until there is nothing left.
func show_leaving(seconds: float) -> void:
	_homing.target = null
	speed = _brain.speed()
	remove_from_group("damageable")
	var tween := create_tween()
	tween.tween_method(func(alpha): AssetLoader.set_model_alpha(_model, alpha), 1.0, 0.0, seconds)


func climb(degrees: float, dt: float) -> void:
	direction = HomingBehavior.turned(direction, Vector3.UP, degrees * dt)
	global_position += direction * speed * dt


## Flew into a wall, which is the end of the bird: it dies where it struck and what is left of
## it drops off the surface and falls. The flight pose goes with it, so the corpse can build a
## ragdoll on the bird's own rig and fold up on the way down (TumblingCorpse.spawn).
func drop(_off_a_wall: bool) -> void:
	var pose := RagdollBuilder.capture_pose(RagdollBuilder.find_skeleton(_model)) if _model \
		else PackedFloat32Array()
	# A corpse is built upright, so the heading the bird was flying has to be handed over on
	# top of the model's own facing correction — the flight pitch is about to be the fall's.
	var yaw := atan2(-direction.x, -direction.z) + MODEL_YAW
	TumblingCorpse.spawn_deflected(MODEL, global_position, direction, SPEED, _struck, yaw, pose)
	_perform_die()


func gone() -> void:
	_perform_die()


func take_damage(amount: float, _type: int = 0, attacker: Node3D = null) -> void:
	if _brain.leaving:
		return
	_health.take_damage(amount, _type, attacker)


## Shot out of the air. Hooked on the health behaviour rather than on `_die` so it answers for
## the damage death alone: a bird that flies into a wall leaves a body (_drop) and one that
## simply runs out of life climbs away, and neither of those is this.
##
## What it leaves follows the rule every other death follows — a blow over
## GameConsts.GIB_DAMAGE bursts it. Under that it still just stops, because there is nothing
## left of a bird to fall: the corpse it would drop is the one _drop already builds, and a bird
## picked off mid-flight is more often than not nowhere near a surface to fall against.
func _shot_down() -> void:
	if GameConsts.damage_gibs(_health.last_damage):
		_burst()
	_die()


## Split out so a test can watch it: a burst is headless-guarded and leaves nothing behind to
## look at afterwards, the whole point of it being a one-shot.
func _burst() -> void:
	GibEffect.burst(global_position, GibEffect.MAT_FLESH, GIB_EXTENT, GIB_COUNT,
		GibEffect.FLESH_BURST_SOUND, get_tree().current_scene)
