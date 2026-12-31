extends "res://godot/tests/test_base.gd"
## What flies after someone, rolls, or changes the wizard: the skull, the bird, the stone, the comet's choice of whom, Sacrifice,
## Grimfeast, a held spell's mana and the bear. By what each does to whoever is there, so that it holds wherever its
## rules are.
##
## Scene-run only (needs autoloads): res://godot/tests/run_tests.tscn.

const ARENA := Vector3(3000.0, 3000.0, 0.0)  # clear of map geometry
const TICK := 1.0 / 60.0
const ServerRequests = preload("res://godot/systems/server_requests.gd")


class Body:
	extends CharacterBody3D
	var peer_id := 7001
	var team := 1
	var health := 100.0
	var max_health := 100.0
	var is_dead := false
	var did: Array = []

	func _active_camera() -> Camera3D:
		return null

	func take_damage(amount: float, _type: int = 0, _attacker: Node3D = null) -> void:
		health -= amount
		did.append(["hurt", amount])

	func heal(amount: float, _healer: Node3D = null, over := false) -> void:
		health = minf(health + amount, max_health * (1.5 if over else 1.0))
		did.append(["heal", amount])

	func die() -> void:
		is_dead = true


func _body(offset: Vector3, team: int) -> Body:
	var b := _damageable_at(Body, ARENA + offset) as Body
	b.team = team
	b.peer_id += team
	_keep(b)
	return b


func _fly(node: Node3D, seconds: float, until: Callable) -> float:
	var t := 0.0
	while t < seconds and is_instance_valid(node) and not node.is_queued_for_deletion() and not until.call():
		await _tree().physics_frame
		t += TICK
	return t


func _seeker(script: String, caster: Body, dir: Vector3) -> Projectile:
	var p: Projectile = load(script).new()
	p.setup({"position": caster.global_position, "direction": dir, "team": caster.team})
	p.owner_node = caster
	p.exclude_rid = caster.get_rid()
	_root().add_child(p)
	return _keep(p)


func test_a_skull_turns_to_a_foe_and_goes_off() -> void:
	var caster := _body(Vector3.ZERO, 1)
	var foe := _body(Vector3(5.0, 0.0, -5.0), 2)
	await _tree().physics_frame
	var skull := _seeker("res://godot/projectiles/skull.gd", caster, Vector3.FORWARD)
	var took: float = await _fly(skull, 3.0, func() -> bool: return not foe.did.is_empty())
	assert_eq(foe.did, [["hurt", 15.0]], "15, once")
	assert_eq(caster.did, [], "and its caster, far off, nothing")
	assert_gt(took, 0.5, "in the time 7 m take at 10 m/s")
	assert_lt(took, 1.0, "or a little more")


func test_a_skull_with_nobody_to_go_for_is_soon_spent() -> void:
	var skull := _seeker("res://godot/projectiles/skull.gd", _body(Vector3.ZERO, 1), Vector3.UP)
	var took: float = await _fly(skull, 3.0, func() -> bool: return false)
	assert_almost_eq(took, 1.0, 0.1, "after a second")


func test_a_bird_strikes_and_climbs_away() -> void:
	var foe := _body(Vector3(0.0, 0.0, -6.0), 2)
	await _tree().physics_frame
	var bird := _seeker("res://godot/projectiles/bird.gd", _body(Vector3.ZERO, 1), Vector3.FORWARD)
	await _fly(bird, 3.0, func() -> bool: return not foe.did.is_empty())
	assert_eq(foe.did, [["hurt", 20.0]], "20")
	var from := bird.global_position
	assert_false(bird.is_in_group("damageable"), "nothing touches it now")
	var top := [from.y]
	var took: float = await _fly(bird, 3.0, func() -> bool:
		top[0] = bird.global_position.y
		return false)
	assert_almost_eq(took, 1.6, 0.15, "and it is gone in 1.6 s")
	assert_gt(top[0] - from.y, 15.0, "up")
	assert_eq(foe.did.size(), 1, "having struck once")


func test_a_bird_with_nobody_to_go_for_leaves() -> void:
	var bird := _seeker("res://godot/projectiles/bird.gd", _body(Vector3.ZERO, 1), Vector3.FORWARD)
	var took: float = await _fly(bird, 5.0, func() -> bool: return not bird.is_in_group("damageable"))
	assert_almost_eq(took, 2.0, 0.1, "after 2 s")
	took = await _fly(bird, 5.0, func() -> bool: return false)
	assert_almost_eq(took, 1.6, 0.15, "and then is gone in 1.6")


func test_a_stone_hurts_by_its_speed_and_is_over_in_time() -> void:
	var foe := _body(Vector3(0.0, 0.0, -3.0), 2)
	await _tree().physics_frame
	var stone: Node3D = load("res://godot/projectiles/rolling_stone.gd").new()
	stone.setup({"position": ARENA, "direction": Vector3.FORWARD})
	stone.owner_node = _body(Vector3(0.0, 0.0, 9.0), 1)
	_root().add_child(stone)
	_keep(stone)
	await _fly(stone, 1.0, func() -> bool: return not foe.did.is_empty())
	assert_eq(foe.did.size(), 1, "once")
	if not foe.did.is_empty():
		assert_gt(foe.did[0][1], 20.0, "hard")
		assert_lt(foe.did[0][1], 95.0, "but not harder than its speed has it")
	var other: Node3D = load("res://godot/projectiles/rolling_stone.gd").new()
	other.setup({"position": ARENA + Vector3(0.0, 90.0, 0.0), "direction": Vector3.UP})
	_root().add_child(other)
	_keep(other)
	var took: float = await _fly(other, 5.0, func() -> bool: return false)
	assert_almost_eq(took, 2.6, 0.15, "2 s, and 0.6 to fade")


func test_a_comet_is_for_whom_the_caster_looks_at_most() -> void:
	var caster := _body(Vector3.ZERO, 1)
	var near := _body(Vector3(3.0, 0.0, -4.0), 2)
	var far := _body(Vector3(1.0, 0.0, -30.0), 2)
	_body(Vector3(0.0, 0.0, -10.0), 1)
	_body(Vector3(0.0, 0.0, -120.0), 2)
	_body(Vector3(0.0, 0.0, 8.0), 2)
	await _tree().physics_frame
	var w := CometWeapon.new()
	assert_eq(w._find_target(caster, ARENA, Vector3.FORWARD), far, "not the nearest, a friend, or one too far")
	assert_eq(w._find_target(caster, ARENA, Vector3(3.0, 0.0, -4.0).normalized()), near, "this one, looking there")
	assert_eq(w._find_target(caster, ARENA, Vector3.UP), null, "and nobody overhead")


func test_a_sacrifice_halves_the_foes_near() -> void:
	var caster := _body(Vector3(0.0, 0.0, 0.0), 1)
	var foe := _body(Vector3(0.0, GameConsts.PLAYER_CENTER.y, -2.0), 2)
	var far := _body(Vector3(0.0, GameConsts.PLAYER_CENTER.y, -5.0), 2)
	foe.health = 40.0
	SacrificeWeapon.new().fire(caster)
	assert_eq(foe.did, [["heal", 300.0], ["hurt", 75.0]], "healed past their most, and left with half of that")
	assert_eq(far.did, [], "5 m off, nothing")
	assert_true(caster.is_dead, "and the caster dies")


func test_a_grimfeast_wants_a_body_near() -> void:
	var caster := _body(Vector3.ZERO, 1)
	caster.health = 10.0
	GrimfeastWeapon.new().fire(caster)
	assert_eq(caster.did, [], "none, nothing")
	var root := _keep(Node3D.new())
	_root().add_child(root)
	TumblingCorpse.spawn_wizard_remains(root, ARENA + Vector3(1.0, 0.0, 0.0), 0.0, GameConsts.Element.FIRE,
		Vector3.ZERO, PackedFloat32Array(), 10.0)
	GrimfeastWeapon.new().fire(caster)
	assert_eq(caster.did, [["heal", 100.0]], "all of it back")
	await _tree().physics_frame
	await _tree().physics_frame
	GrimfeastWeapon.new().fire(caster)
	assert_eq(caster.did.size(), 1, "and that body is eaten")


## The body puppet every player has on the host, holding one spell alone.
func _wizard_with(w: Weapon) -> RemotePlayer:
	var p: RemotePlayer = load("res://godot/remote_player.tscn").instantiate()
	_root().add_child(p)
	_keep(p)
	p.weapons = [w] as Array[Weapon]
	p.current_weapon_idx = 0
	p.mana = 100.0
	p.max_mana = 100.0
	return p


func test_a_held_spell_is_paid_for_once_and_then_drinks() -> void:
	var p := _wizard_with(LevitateWeapon.new())
	for i in 5:
		assert_eq(ServerRequests.attack(p, Vector3.INF, Vector3.FORWARD, 0.0, false, 0), FireControl.Shot.FIRED, "cast %d" % i)
	assert_almost_eq(p.mana, 95.0, 0.001, "5, for all of them")
	p.tick_mana_drain(1.5)
	assert_almost_eq(p.mana, 92.0, 0.001, "and 2 a second")
	p.mana = 1.0
	p.tick_mana_drain(1.0)
	assert_eq(p.mana, 0.0, "till there is none")
	assert_eq(ServerRequests.attack(p, Vector3.INF, Vector3.FORWARD, 0.0, false, 0), FireControl.Shot.DENIED, "and then it is over")


func test_a_bear_keeps_its_share_of_health() -> void:
	var p: RemotePlayer = load("res://godot/remote_player.tscn").instantiate()
	_root().add_child(p)
	_keep(p)
	p.set_element(GameConsts.Element.EARTH)
	p.health = 40.0
	p.mana = 12.0
	p.toggle_bear_form()
	assert_eq([p.is_bear, p.health, p.max_health, p.speed_multiplier, p.weapons.size()], [true, 80.0, 200.0, 0.5, 2], "40 of 100 is 80 of 200")
	p.toggle_bear_form()
	assert_eq([p.is_bear, p.health, p.max_health, p.speed_multiplier, p.weapons.size()], [false, 40.0, 100.0, 0.65, 5], "and back")


func test_what_each_costs() -> void:
	var costs := []
	for w: Weapon in [CometWeapon.new(), SkullWeapon.new(), BirdWeapon.new(), RollingStoneWeapon.new(), LevitateWeapon.new(),
			InvisibilityWeapon.new(), SacrificeWeapon.new(), GrimfeastWeapon.new(), BearSpellWeapon.new(), BearBiteWeapon.new()]:
		costs.append([w.cooldown, w.mana_cost, w.mana_drain])
	assert_eq(costs, [[3.0, 45.0, 0.0], [1.3, 5.0, 0.0], [1.5, 5.0, 0.0], [1.0, 5.0, 0.0], [0.1, 5.0, 2.0], [0.1, 8.0, 2.5],
			[5.0, 10.0, 0.0], [3.0, 25.0, 0.0], [0.5, 0.0, 0.0], [1.0, 0.0, 0.0]], "cooldown, mana, drain")
