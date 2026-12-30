extends "res://src/tests/test_base.gd"
## The fissure, the spot bolt, the clone, the beanstalk and the thornplant, by what each does to whoever and whatever is there, so
## that it holds whichever script has its rules (src/brains/).
##
## Scene-run only (needs autoloads): res://src/tests/run_tests.tscn.

const ARENA := Vector3(3000.0, 3200.0, 0.0)  # clear of map geometry
const TICK := 1.0 / 60.0

var _stage: Stage
var _scene_before: Node


## The scene a spell's things are put in, as main.gd does it offline.
class Stage:
	extends Node3D
	var spawned: Array[Node] = []

	func spawn_dynamic_entity(data: Dictionary) -> Node:
		var script: GDScript = load(data["script_path"])
		var node: Node = ClassDB.instantiate(script.get_instance_base_type())
		node.set_script(script)
		node.setup(data, true)
		add_child(node)
		spawned.append(node)
		return node

	func live(script: String) -> Array:
		return get_children().filter(func(n: Node) -> bool:
			return not n.is_queued_for_deletion() and n.get_script() == load(script))


class Body:
	extends CharacterBody3D
	var peer_id := 7101
	var team := 1
	var health := 100.0
	var max_health := 100.0
	var mana := 100.0
	var is_dead := false
	var grounded := true
	var speed_multiplier := 0.65
	var element := GameConsts.Element.WIND
	var weapons: Array = []
	var plants := PlantBehavior.new()
	var did: Array = []

	func _init() -> void:
		plants.initialize(self)

	func _active_camera() -> Camera3D:
		return null

	func take_damage(amount: float, type: int = 0, _attacker: Node3D = null) -> void:
		did.append([amount, type])


func _setup_test(_test_name: String) -> void:
	_scene_before = _tree().current_scene
	_stage = Stage.new()
	_root().add_child(_stage)
	_tree().current_scene = _stage


func _teardown_test() -> void:
	_tree().current_scene = _scene_before
	_stage.free()
	super()


func _body(offset: Vector3, team: int) -> Body:
	var b := _damageable_at(Body, ARENA + offset, 0.4, true) as Body
	b.team = team
	b.peer_id += team
	return b


## What a hitscan finds of a player: a volume over the body, not its capsule.
func _with_hitbox(b: Body) -> Body:
	var area := Area3D.new()
	area.collision_layer = GameConsts.MASK_HITBOX
	var col := CollisionShape3D.new()
	col.shape = CapsuleShape3D.new()
	col.position.y = 1.0
	area.add_child(col)
	b.add_child(area)
	return b


## Steps till, or seconds at most: how long it took.
func _wait(seconds: float, till := func() -> bool: return false) -> float:
	var t := 0.0
	while t < seconds and not till.call():
		await _tree().physics_frame
		t += TICK
	return t


# --- Fissure ---

func test_a_fissure_goes_off_after_two_seconds() -> void:
	var caster := _body(Vector3.ZERO, 1)
	var foe := _body(Vector3(0.0, 0.0, -4.0), 2)
	var friend := _body(Vector3(1.0, 0.0, -2.0), 1)
	var far := _body(Vector3(0.0, 0.0, -5.5), 2)
	await _settle()
	assert_true(FissureWeapon.new().fire(caster, Vector3.INF, Vector3.FORWARD), "cast")
	assert_eq(caster.speed_multiplier, 0.0, "its caster stops")
	var there: Array = _stage.live("res://src/monsters/fissure.gd")
	assert_eq(there.size(), 1, "one of them")
	assert_vec3_almost_eq(there[0].global_position, ARENA + GameConsts.PLAYER_CENTER + Vector3(0.0, 0.0, -1.5), 0.01, "a step ahead")
	var took: float = await _wait(4.0, func() -> bool: return not foe.did.is_empty())
	assert_almost_eq(took, 2.0, 0.1, "after 2 s")
	assert_eq(foe.did, [[500.0, GameConsts.DamageType.FIRE]], "500, of fire")
	assert_eq(friend.did, [], "but not a friend's")
	assert_eq(caster.did, [], "nor the caster's")
	assert_eq(far.did, [], "nor whoever is 4 m off")
	await _wait(0.8)
	assert_eq(caster.speed_multiplier, 0.0, "2.8 s on its caster still stands")
	await _wait(0.4)
	assert_almost_eq(caster.speed_multiplier, 0.65, 0.001, "and after 3 goes on")
	assert_eq(_stage.live("res://src/monsters/fissure.gd").size(), 0, "it is gone")
	assert_eq(FissureWeapon.new().cooldown, 3.0)
	assert_eq(FissureWeapon.new().mana_cost, 90.0)


# --- Spot Bolt ---

func test_a_spot_bolt_hurts_by_how_long_it_was_charged() -> void:
	var caster := _body(Vector3.ZERO, 1)
	var foe := _with_hitbox(_body(Vector3(0.0, 0.0, -60.0), 2))
	await _settle()
	var w := SpotboltWeapon.new()
	assert_true(w.supports_charging)
	assert_eq([w.cooldown, w.mana_cost], [1.5, 5.0])
	for c: Array in [[0.0, 0.1], [2.0, 0.1 + 0.9 * 2.0 / 11.0], [5.5, 0.55], [11.0, 1.0], [15.0, 1.0]]:
		assert_almost_eq(w.charge_percent_at(c[0]), c[1], 0.0001, "%s s of charge" % c[0])
		w.begin_charge(caster)
		var left: float = c[0]
		while left > 0.0:
			w.update_charge(caster, minf(left, 0.05))
			left -= 0.05
		var share := w.release_charge(caster)
		assert_almost_eq(share, c[1], 0.001, "%s s held" % c[0])
		foe.did.clear()
		w.fire(caster, Vector3.INF, Vector3.FORWARD, share)
		assert_eq(foe.did.size(), 1, "it hits")
		assert_almost_eq(foe.did[0][0], 80.0 * c[1], 0.1, "80 of damage's share")
		assert_eq(foe.did[0][1], GameConsts.DamageType.LIGHTNING)
	foe.did.clear()
	w.fire(caster, Vector3.INF, Vector3.FORWARD, 0.0)
	assert_almost_eq(foe.did[0][0], 8.0, 0.01, "a tenth at least")
	assert_eq(w.release_charge(caster), 0.0, "nothing is charged now")
	assert_eq(_stage.live("res://src/effects/spotbolt_strike.gd").size(), 6, "a strike each")


func test_a_spot_bolt_held_too_long_backfires() -> void:
	var caster := _body(Vector3.ZERO, 1)
	var w := SpotboltWeapon.new()
	w.begin_charge(caster)
	for i in 319:
		w.update_charge(caster, 0.05)
	assert_eq(caster.did, [], "not in 15.95 s")
	for i in 3:
		w.update_charge(caster, 0.05)
	assert_eq(caster.did, [[40.0, GameConsts.DamageType.LIGHTNING]], "40, once, at 16")
	assert_eq(w.release_charge(caster), 0.0, "and it is over")
	assert_eq([w.overcharge_time(), w.backfire_damage(), w.backfire_damage_type()], [16.0, 40.0, GameConsts.DamageType.LIGHTNING])


func test_the_server_keeps_the_same_clock() -> void:
	var p := _wizard(GameConsts.Element.LIGHTNING)
	p.current_weapon_idx = 2
	p.mana = 4.0
	assert_false(p.charge.begin(2), "too little mana")
	p.mana = 5.0
	assert_false(p.charge.begin(1), "not what charges")
	assert_true(p.charge.begin(2))
	for i in 100:
		p.charge.tick(0.055)
	assert_almost_eq(p.weapon_at(2).charge_percent_at(p.charge.time), 0.55, 0.0001, "5.5 s")
	p.current_weapon_idx = 1
	p.charge.tick(0.05)
	assert_eq(p.charge.weapon_idx, -1, "another weapon ends it")
	assert_eq(p.charge.time, 0.0)


# --- Clone ---

func test_a_clone_goes_one_way_and_its_caster_the_other() -> void:
	var w := CloneWeapon.new()
	var caster := _body(Vector3.ZERO, 1)
	for c: Array in [[Vector3(0.0, 0.0, -4.9), true, false], [Vector3(3.0, -9.0, -3.9), true, false], [Vector3(0.0, 0.0, -5.0), true, true],
			[Vector3(0.0, 0.0, -8.0), false, false], [Vector3(3.1, 0.0, -4.0), true, true]]:
		caster.velocity = c[0]
		caster.grounded = c[1]
		assert_eq(w.can_fire(caster), c[2], "%s, on the ground: %s" % [c[0], c[1]])
	for mirrored: bool in [false, true]:
		caster.velocity = Vector3(0.0, 1.0, -8.0)
		assert_true(w.fire(caster, Vector3.INF, Vector3.FORWARD, 0.0, mirrored))
		var side := 8.0 * sqrt(0.5) * (1.0 if mirrored else -1.0)
		assert_vec3_almost_eq(caster.velocity, Vector3(side, 1.0, -8.0 * sqrt(0.5)), 0.001, "an eighth of a turn, as fast")
		var clone: Node3D = _stage.spawned.back()
		var from := clone.global_position
		await _wait(0.5)
		var went := clone.global_position - from
		assert_almost_eq(went.length(), 4.0, 0.3, "at the same speed")
		assert_vec3_almost_eq(went.normalized(), Vector3(-side, 0.0, -8.0 * sqrt(0.5)) / 8.0, 0.01, "and the other way")
	var last: Node3D = _stage.spawned.back()
	var took: float = await _wait(4.0, func() -> bool: return not is_instance_valid(last) or last.is_queued_for_deletion())
	assert_almost_eq(took, 2.5, 0.15, "gone after 3 s")
	assert_eq([w.cooldown, w.mana_cost], [3.0, 15.0])


# --- Beanstalk ---

func _stalks() -> Array:
	return _stage.live("res://src/monsters/beanstalk.gd")


func test_a_beanstalk_grows_while_it_is_held() -> void:
	_floor_at(ARENA - Vector3(0.0, 0.5, 0.0), Vector3(40.0, 1.0, 40.0))
	var caster := _body(Vector3.ZERO, 1)
	await _settle()
	var w := BeanstalkWeapon.new()
	assert_eq([w.cooldown, w.mana_cost], [0.5, 5.0])
	for i in 3:
		assert_true(w.can_fire(caster), "a press, and held")
		assert_true(w.fire(caster, Vector3.INF, Vector3(0.0, -1.0, -1.0).normalized()))
		assert_eq(caster.speed_multiplier, 0.0, "its caster stands")
		await _settle()
	var made := _stalks()
	assert_eq(made.size(), 3)
	for i in 3:
		assert_vec3_almost_eq(made[i].global_position, ARENA + Vector3(0.0, 1.125 * i, -2.0), 0.02, "one on another")
	w.stop_firing(caster)
	assert_almost_eq(caster.speed_multiplier, 0.65, 0.001, "let go, they go on")
	assert_true(caster.plants.has_beanstalk)

	assert_false(w.can_fire(caster), "another press only warns")
	assert_eq(_stalks().size(), 3)
	await _wait(1.0)
	assert_true(w.can_fire(caster), "and one more takes the old one down")
	assert_eq(_stalks().size(), 0)
	assert_false(caster.plants.has_beanstalk)
	assert_true(w.fire(caster, Vector3.INF, Vector3.FORWARD), "and begins anew")
	assert_eq(_stalks().size(), 1)
	w.stop_firing(caster)
	assert_false(w.can_fire(caster), "a warning")
	await _wait(2.2)
	assert_false(w.can_fire(caster), "which is forgotten in 2 s: another")
	assert_eq(_stalks().size(), 1)


func test_a_beanstalk_stops_at_a_ceiling_and_needs_a_floor() -> void:
	var caster := _body(Vector3.ZERO, 1)
	await _settle()
	var w := BeanstalkWeapon.new()
	assert_true(w.fire(caster, Vector3.INF, Vector3.FORWARD))
	assert_eq(_stalks().size(), 0, "no ground, no stalk")
	assert_almost_eq(caster.speed_multiplier, 0.65, 0.001, "nor does its caster stop")
	_floor_at(ARENA - Vector3(0.0, 0.5, 0.0), Vector3(40.0, 1.0, 40.0))
	_wall_at(ARENA + Vector3(0.0, 4.0, 0.0), Vector3(40.0, 1.0, 40.0))
	await _settle()
	for i in 6:
		w.fire(caster, Vector3.INF, Vector3.FORWARD)
		await _settle()
	assert_eq(_stalks().size(), 3, "3.375 m of it under one of 3.5")


func test_a_beanstalk_is_as_strong_as_its_weakest_part() -> void:
	_floor_at(ARENA - Vector3(0.0, 0.5, 0.0), Vector3(40.0, 1.0, 40.0))
	var caster := _body(Vector3.ZERO, 1)
	await _settle()
	var w := BeanstalkWeapon.new()
	for i in 3:
		w.fire(caster, Vector3.INF, Vector3.FORWARD)
		await _settle()
	w.stop_firing(caster)
	var made := _stalks()
	made[0].take_damage(50.0)
	made[1].take_damage(79.0)
	assert_almost_eq(made[2].chain_health().x, 1.0, 0.01)
	await _wait(2.05)
	assert_almost_eq(made[2].chain_health().x, 11.0, 0.01, "5 a second come back")
	assert_eq(_stalks().size(), 3)
	made[1].take_damage(11.0)
	assert_eq(_stalks().size(), 0, "any of it gone is all of it")
	assert_false(caster.plants.has_beanstalk)


# --- Thornplant ---

const SOON := 30.0


func _plant_of(caster: Body) -> Thornplant:
	return caster.plants.thornplant


## Its growing over, at once.
func _grown(plant: Thornplant) -> void:
	plant._anim_player.advance(SOON)


func test_a_thornplant_is_planted_tended_and_moved() -> void:
	_floor_at(ARENA - Vector3(0.0, 0.5, 0.0), Vector3(40.0, 1.0, 40.0))
	var caster := _body(Vector3.ZERO, 1)
	await _settle()
	var w := ThornplantWeapon.new()
	assert_eq([w.cooldown, w.mana_cost], [1.0, 75.0])
	assert_eq(w.min_mana_to_fire(caster), 75.0)
	assert_true(w.can_fire(caster, Vector3.FORWARD))
	assert_true(w.fire(caster, Vector3.INF, Vector3.FORWARD))
	assert_eq(w.actual_mana_cost(caster), 75.0)
	var plant := _plant_of(caster)
	assert_vec3_almost_eq(plant.global_position, ARENA + Vector3(0.0, 0.0, -2.0), 0.02, "2 m ahead, on the ground")
	assert_eq([plant.level, plant.health], [0, 100.0])
	assert_true(plant.is_growing())
	assert_false(w.can_fire(caster, Vector3.FORWARD), "it is left alone while it grows")
	_grown(plant)
	assert_false(plant.is_growing())

	assert_true(w.can_fire(caster, Vector3.FORWARD), "then it can be made more of")
	assert_eq(w.min_mana_to_fire(caster, Vector3.FORWARD), 75.0)
	assert_true(w.fire(caster, Vector3.INF, Vector3.FORWARD))
	assert_eq(w.actual_mana_cost(caster), 75.0)
	assert_eq([plant.level, plant.health, plant.is_growing()], [1, 200.0, true])
	_grown(plant)
	plant.take_damage(120.0)
	caster.mana = 30.0
	assert_eq(w.min_mana_to_fire(caster, Vector3.FORWARD), 1.0, "hurt, a little mana mends it a little")
	assert_eq(w.min_mana_to_fire(caster, Vector3.BACK), 75.0, "if they look at it")
	assert_true(w.fire(caster, Vector3.INF, Vector3.FORWARD))
	assert_eq([w.actual_mana_cost(caster), plant.health, plant.level], [30.0, 110.0, 1])
	caster.mana = 100.0
	w.fire(caster, Vector3.INF, Vector3.FORWARD)
	assert_eq([plant.level, plant.health], [2, 300.0])
	_grown(plant)
	assert_false(w.can_fire(caster, Vector3.FORWARD), "there is no more to make of it")
	plant.take_damage(20.0)
	assert_true(w.can_fire(caster, Vector3.FORWARD), "but to mend")
	w.fire(caster, Vector3.INF, Vector3.FORWARD)
	assert_eq([w.actual_mana_cost(caster), plant.health], [20.0, 300.0])

	assert_false(w.can_fire(caster, Vector3.BACK), "looking away: a warning")
	assert_true(is_instance_valid(plant) and not plant.is_queued_for_deletion())
	assert_true(w.can_fire(caster, Vector3.BACK), "and then it goes")
	assert_true(plant.is_queued_for_deletion())
	assert_false(caster.plants.has_thornplant)
	w.fire(caster, Vector3.INF, Vector3.BACK)
	assert_vec3_almost_eq(_plant_of(caster).global_position, ARENA + Vector3(0.0, 0.0, 2.0), 0.02, "for one elsewhere")
	caster.global_position += Vector3(0.0, 0.0, -1.5)
	_grown(_plant_of(caster))
	assert_false(w.can_fire(caster, Vector3.BACK), "3.5 m off is too far to tend it")


func test_a_thornplant_shoots_and_pricks() -> void:
	_floor_at(ARENA - Vector3(0.0, 0.5, 0.0), Vector3(90.0, 1.0, 90.0))
	var caster := _body(Vector3(30.0, 0.0, 30.0), 1)
	var plant: Thornplant = load("res://src/monsters/thornplant.gd").new()
	plant.setup({"position": ARENA, "team": 1})
	plant.owner_node = caster
	_root().add_child(plant)
	_keep(plant)
	var far := _body(Vector3(0.0, 0.0, -14.5), 2)
	var friend := _body(Vector3(3.0, 0.0, 0.0), 1)
	await _wait(0.5)
	assert_eq(far.did, [], "not while it grows")
	var grows: float = plant._anim_player.get_animation("thornplant2_grow").length / 1.5
	assert_almost_eq(await _wait(20.0, func() -> bool: return not plant.is_growing()), grows - 0.5, 0.2, "for as long as it looks")
	await _wait(1.0)
	assert_eq(far.did, [], "nor so far off")
	assert_eq(friend.did, [], "nor at a friend")
	far.global_position.z += 3.0
	far.did.clear()
	await _wait(3.0)
	var every: float = plant._anim_player.get_animation("thornplant2_attack").length / 1.5
	assert_almost_eq(far.did.size(), 3.0 / every, 1.1, "as often as it can")
	for hurt: Array in far.did:
		assert_eq(hurt, [13.0, GameConsts.DamageType.PHYSICAL])
	assert_eq(far.velocity, Vector3.ZERO, "a small one doesn't push")
	far.global_position.z -= 30.0
	var near := _body(Vector3(0.0, 0.0, -0.9), 2)
	await _wait(2.5)
	var pricks := near.did.filter(func(d: Array) -> bool: return d[0] == 10.0).size()
	assert_true(pricks == 2 or pricks == 3, "once a second it hurts to touch: %d" % pricks)


func test_a_grown_thornplant_pushes_and_spits() -> void:
	_floor_at(ARENA - Vector3(0.0, 0.5, 0.0), Vector3(90.0, 1.0, 90.0))
	var plant: Thornplant = load("res://src/monsters/thornplant.gd").new()
	plant.setup({"position": ARENA, "team": 1, "level": 2})
	plant.owner_node = _body(Vector3(30.0, 0.0, 30.0), 1)
	_root().add_child(plant)
	_keep(plant)
	var foe := _body(Vector3(0.0, 0.0, -21.0), 2)
	await _settle()
	assert_eq([plant.health, plant.max_health], [300.0, 300.0])
	_grown(plant)
	await _wait(0.6, func() -> bool: return not foe.did.is_empty())
	assert_eq(foe.did, [[20.0, GameConsts.DamageType.PHYSICAL]])
	assert_almost_eq(foe.velocity.length(), 7.0, 0.05, "7 m/s, away and up")
	assert_gt(foe.velocity.y, 1.0)
	assert_lt(foe.velocity.z, -5.0)
	assert_eq(_stage.live("res://src/projectiles/spore_projectile.gd").size(), 1, "and a spore after it")
	var took: float = await _wait(2.0, func() -> bool: return foe.did.any(func(d: Array) -> bool: return d[1] == GameConsts.DamageType.DEATH))
	assert_almost_eq(took, 1.0, 0.15, "at 20 m/s")
	assert_true(foe.did.has([12.0, GameConsts.DamageType.DEATH]), "12, and poison")


func test_a_thornplant_mends_itself_slowly() -> void:
	var plant: Thornplant = load("res://src/monsters/thornplant.gd").new()
	plant.setup({"position": ARENA, "team": 1})
	_root().add_child(plant)
	_keep(plant)
	plant.take_damage(50.0)
	await _wait(4.05)
	assert_almost_eq(plant.health, 59.0, 0.01, "3 in 2 s, the first at once")
	plant.take_damage(59.0)
	assert_true(plant.is_dead)
