extends "res://src/tests/test_base.gd"
## The rays, lightning and the bursts do through their brains (src/brains/ray_brain.gd, burst_brain.gd) what each spell is meant
## to: how hard, as what kind of harm, and what comes back to the caster.


class Body:
	extends CharacterBody3D
	var peer_id := 1
	var team := 1
	var health := 100.0
	var taken: Array = []  # [damage, type]
	var healed: Array = []  # [amount, whether over the most]

	func _init(on_team := 1) -> void:
		team = on_team
		peer_id = on_team
		collision_layer = GameConsts.MASK_PLAYER
		var shape := CollisionShape3D.new()
		shape.shape = BoxShape3D.new()
		add_child(shape)

	## What Combat.get_aim asks of whoever casts.
	func _active_camera() -> Camera3D:
		return null

	func take_damage(amount: float, type: int = 0, _attacker: Node3D = null) -> void:
		taken.append([amount, type])

	func heal(amount: float, _healer: Node3D = null, over := false) -> void:
		healed.append([amount, over])


func _pulse(ray: RayWeapon, target_team: int, head: bool) -> Array:
	var caster := Body.new(1)
	var target := Body.new(target_team)
	ray._apply_ray_hit(caster, target, head)
	var did := [target.taken, target.healed, caster.healed]
	caster.free()
	target.free()
	return did


func test_the_freeze_ray_hurts_as_ice() -> void:
	assert_eq(_pulse(FreezeRayWeapon.new(), 2, false), [[[5.0, GameConsts.DamageType.ICE]], [], []], "5, of ice")
	assert_eq(_pulse(FreezeRayWeapon.new(), 2, true), [[[10.0, GameConsts.DamageType.ICE]], [], []], "twice that in the head")


func test_the_life_ray_hurts_a_foe_and_mends_a_friend() -> void:
	assert_eq(_pulse(LifeRayWeapon.new(), 2, false), [[[10.0, GameConsts.DamageType.PHYSICAL]], [], []], "10 to a foe")
	assert_eq(_pulse(LifeRayWeapon.new(), 1, false), [[], [[5.0, true]], []], "5 back to a friend, past their most")


func test_the_death_ray_feeds_its_caster() -> void:
	assert_eq(_pulse(DeathRayWeapon.new(), 2, false), [[[10.0, GameConsts.DamageType.DEATH]], [], [[5.0, true]]], "half of the 10")
	assert_eq(_pulse(DeathRayWeapon.new(), 2, true), [[[20.0, GameConsts.DamageType.DEATH]], [], [[10.0, true]]], "and of the 20")
	assert_eq(_pulse(DeathRayWeapon.new(), 1, false), [[], [], []], "nothing from a friend")


func test_what_each_costs() -> void:
	var costs := []
	for w: Weapon in [FreezeRayWeapon.new(), LifeRayWeapon.new(), DeathRayWeapon.new(), LightningboltWeapon.new(),
			FlamelickWeapon.new(), UpdraftWeapon.new(), ForceBlastWeapon.new()]:
		costs.append([w.cooldown, w.mana_cost, w.mana_drain, w.auto_repeat])
	assert_eq(costs, [[0.25, 4.0, 1.0, true], [0.25, 2.0, 1.0, true], [0.25, 2.0, 1.0, true], [0.25, 2.0, 0.0, true],
			[0.5, 5.0, 0.0, true], [0.8, 5.0, 0.0, true], [1.5, 5.0, 0.0, false]], "cooldown, mana, drain, whether it repeats")


## A caster at the origin of a scratch corner of the world, and a foe 3 m before it, both in the "damageable" group.
func _facing() -> Array:
	var root: Node = Engine.get_main_loop().root
	var pair := []
	for i in 2:
		var b := Body.new(i + 1)
		root.add_child(b)
		b.global_position = Vector3(4000.0, 4000.0, -3.0 * i)
		b.add_to_group("damageable")
		pair.append(b)
	return pair


func _cast(w: Weapon) -> Array:
	var pair := _facing()
	await Engine.get_main_loop().physics_frame
	await Engine.get_main_loop().physics_frame
	w.fire(pair[0], pair[0].global_position, Vector3.FORWARD)
	var did := [pair[1].taken, pair[1].velocity, pair[0].taken]
	for b: Node in pair:
		b.free()
	return did


func test_a_flame_lick_burns_whom_it_meets() -> void:
	var did: Array = await _cast(FlamelickWeapon.new())
	assert_eq(did[0], [[15.0, GameConsts.DamageType.FIRE]], "15, of fire, once")


func test_an_updraft_goes_off_at_whom_it_meets() -> void:
	var did: Array = await _cast(UpdraftWeapon.new())
	assert_eq(did[0], [[5.0, GameConsts.DamageType.PHYSICAL]], "5, once: not through them to whatever is behind")
	assert_gt((did[1] as Vector3).y, 5.0, "and up they go")
	assert_eq(did[2], did[0], "its caster too, so near: it is how they launch themselves")


func test_lightning_strikes_whom_it_meets() -> void:
	var w := LightningboltWeapon.new()
	var foe := Body.new(2)
	w._met = foe
	w.strike(10.0)
	assert_eq(foe.taken, [[10.0, GameConsts.DamageType.LIGHTNING]], "as lightning")
	foe.free()


func test_a_force_blast_shoves_a_foe_away() -> void:
	var did: Array = await _cast(ForceBlastWeapon.new())
	assert_eq(did[0], [[5.0, GameConsts.DamageType.PHYSICAL]], "5")
	assert_gt(-(did[1] as Vector3).z, 30.0, "and away, at most of 50 m/s so near")
	assert_eq(did[2], [], "the caster unhurt")
