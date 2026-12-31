extends "res://godot/tests/test_base.gd"
## Projectile._trace_step is the swept-move core all seven flying projectiles share
## (fireball, magic missile, ice shard, spore, dragon fire, skull, bird). It sweeps one
## tick of motion against world geometry, reports the hit, and leaves the segment
## travelled in _step_from/_step_to for the caller's proximity check and final move.
##
## Scene-run only (needs autoloads): res://godot/tests/run_tests.tscn.

const ProjectileScript = preload("res://godot/projectiles/projectile.gd")

const ORIGIN := Vector3(0.0, 90.0, 0.0)  # clear of map geometry


func _projectile(dir: Vector3, speed: float) -> Projectile:
	var p: Projectile = ProjectileScript.new()
	p.name = "TraceProbe"
	_root().add_child(p)
	p.global_position = ORIGIN
	p.direction = dir.normalized()
	p.speed = speed
	_spawned.append(p)
	return p


func _wall(pos: Vector3) -> StaticBody3D:
	var wall := StaticBody3D.new()
	wall.collision_layer = GameConsts.MASK_WORLD
	var cs := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = Vector3(4, 4, 0.5)
	cs.shape = box
	wall.add_child(cs)
	_root().add_child(wall)
	wall.global_position = pos
	_spawned.append(wall)
	return wall


func test_a_clear_path_reports_no_hit_and_spans_one_tick_of_motion() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	await _settle()

	var hit := p._trace_step(0.1)
	assert_true(hit.is_empty(), "nothing in the way")
	assert_vec3_almost_eq(p._step_from, ORIGIN, 0.0001, "the segment starts where the projectile is")
	assert_vec3_almost_eq(p._step_to, ORIGIN + Vector3(0, 0, -1.0), 0.0001,
		"and ends one tick of travel further on (10 m/s over 0.1 s)")


func test_the_trace_does_not_move_the_projectile_itself() -> void:
	# Callers finish the move with `global_position = _step_to` — but only after their
	# own hit checks have had a chance to redirect it.
	var p := _projectile(Vector3.FORWARD, 10.0)
	await _settle()

	p._trace_step(0.1)
	assert_vec3_almost_eq(p.global_position, ORIGIN, 0.0001, "still at the start of the tick")


func test_a_wall_in_the_path_is_reported_with_its_impact_point() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	_wall(ORIGIN + Vector3(0, 0, -0.5))
	await _settle()

	var hit := p._trace_step(0.1)
	assert_false(hit.is_empty(), "the wall is struck")
	var impact: Vector3 = hit.position
	assert_lt(impact.distance_to(ORIGIN), 1.0, "impact lands between the start and the far end")
	assert_gt(impact.z, p._step_to.z, "and short of where an unobstructed tick would have ended")


func test_a_wall_beyond_this_tick_is_not_struck_yet() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	_wall(ORIGIN + Vector3(0, 0, -5.0))  # 5 m out, tick covers 1 m
	await _settle()

	assert_true(p._trace_step(0.1).is_empty(), "out of reach this tick")


func test_exclude_rid_keeps_a_projectile_from_striking_its_own_shooter() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	var shooter := _wall(ORIGIN + Vector3(0, 0, -0.5))
	await _settle()

	assert_false(p._trace_step(0.1).is_empty(), "struck while unexcluded")
	p.exclude_rid = shooter.get_rid()
	assert_true(p._trace_step(0.1).is_empty(), "excluded body is passed straight through")


func test_a_stationary_projectile_traces_a_degenerate_segment() -> void:
	var p := _projectile(Vector3.FORWARD, 0.0)
	await _settle()

	assert_true(p._trace_step(0.1).is_empty(), "no motion, nothing to hit")
	assert_vec3_almost_eq(p._step_to, p._step_from, 0.0001, "and the segment has no length")


func test_the_segment_follows_the_projectile_as_it_travels() -> void:
	# Homing projectiles rewrite `direction` every tick before tracing; each trace has to
	# start from where the projectile actually is now, not where it spawned.
	var p := _projectile(Vector3.FORWARD, 10.0)
	await _settle()

	p._trace_step(0.1)
	p.global_position = p._step_to
	p.direction = Vector3.RIGHT
	p._trace_step(0.1)

	assert_vec3_almost_eq(p._step_from, ORIGIN + Vector3(0, 0, -1.0), 0.0001,
		"second tick starts where the first one ended")
	assert_vec3_almost_eq(p._step_to, ORIGIN + Vector3(1.0, 0, -1.0), 0.0001,
		"and runs along the new direction")


## Minimal damageable stand-in, the shape _player_contact scans the group for.
class DummyTarget extends CharacterBody3D:
	var is_dead := false
	var team := 0


func _target_at(pos: Vector3, team := 0) -> DummyTarget:
	var t := _damageable_at(DummyTarget, pos, 0.5) as DummyTarget
	t.team = team
	return t


func test_a_body_partway_along_the_tick_is_caught() -> void:
	# The point this whole unification turns on: the five projectiles that used to test a
	# single position would sail past anything they merely passed THROUGH within a tick.
	var p := _projectile(Vector3.FORWARD, 100.0)  # 10 m in one 0.1 s tick
	var midway := _target_at(ORIGIN + Vector3(0, 0, -5.0))
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to), midway,
		"caught halfway along the segment, not just at either end")
	assert_gt(p._step_from.distance_to(ORIGIN + Vector3(0, 0, -5.0)), 1.0,
		"and it was far too distant for a point check at the tick's start")


func test_the_owner_is_never_its_own_victim() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	var shooter := _target_at(ORIGIN + Vector3(0, 0, -0.5))
	p.owner_node = shooter
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to), null, "the owner is skipped")


func test_exclude_node_is_skipped_too() -> void:
	# A thornplant's spores must not detonate on the thornplant that fired them.
	var p := _projectile(Vector3.FORWARD, 10.0)
	var parent := _target_at(ORIGIN + Vector3(0, 0, -0.5))
	p.exclude_node = parent
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to), null, "the excluded node is skipped")


func test_a_dead_body_is_not_a_contact() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	var corpse := _target_at(ORIGIN + Vector3(0, 0, -0.5))
	corpse.is_dead = true
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to), null,
		"a dead body doesn't soak a projectile meant for someone behind it")


func test_a_teammate_stops_the_projectile() -> void:
	# Deliberate: contact ignores team. Friendly fire is rejected by the target
	# (player.take_damage / dragon.take_damage), so a teammate's body still blocks.
	var p := _projectile(Vector3.FORWARD, 10.0)
	p.team = GameConsts.Team.BLUE
	var ally := _target_at(ORIGIN + Vector3(0, 0, -0.5), GameConsts.Team.BLUE)
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to), ally,
		"an ally in the way is still a contact")


func test_radius_bounds_the_contact() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	_target_at(ORIGIN + Vector3(2.0, 0, -0.5))  # well off to the side of the path
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to, 0.5), null, "outside the narrow radius")
	assert_ne(p._player_contact(p._step_from, p._step_to, 3.0), null, "inside a generous one")


func test_a_damageable_projectile_is_not_its_own_contact() -> void:
	# Skull and bird carry HealthBehavior so they can be shot down, which puts them in the
	# very group _player_contact scans. Without a self-check they detonate on tick one,
	# at the caster's feet. Regression: this was masked by a team filter until contact
	# stopped looking at teams.
	# Aimed UP: a shape-less projectile's collision_center is its position + PLAYER_CENTER
	# (0.9 up), so travelling upward walks the segment straight into its own centre.
	var p := _projectile(Vector3.UP, 10.0)
	p.add_to_group("damageable")
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to, 0.8), null,
		"a projectile never contacts itself, whatever direction it flies")


func test_a_damageable_projectile_still_contacts_others() -> void:
	var p := _projectile(Vector3.FORWARD, 10.0)
	p.add_to_group("damageable")
	var enemy := _target_at(ORIGIN + Vector3(0, 0, -0.5))
	await _settle()

	p._trace_step(0.1)
	assert_eq(p._player_contact(p._step_from, p._step_to, 0.8), enemy,
		"self-exclusion doesn't blind it to everyone else")


# --- Whoever is nearer: a body or the wall behind it ---

## A projectile that keeps what its flight told it.
class FlightProbe extends Projectile:
	var met: Object
	var met_body := false

	func _on_world_hit(result: Dictionary) -> void:
		met = result.collider

	func _on_actor_hit(victim) -> void:
		met = victim
		met_body = true


func _flight(from: Vector3, speed: float) -> FlightProbe:
	var p := FlightProbe.new()
	_root().add_child(p)
	p.global_position = from
	p.direction = Vector3.FORWARD
	p.speed = speed
	_spawned.append(p)
	return p


func test_a_body_before_a_wall_is_hit_and_not_the_wall() -> void:
	# One 60 Hz tick of a magic missile is 0.83 m: the wall behind someone with their back to it is often in the
	# same tick as they are. Flown from every part of a tick, so that no one phase of it decides.
	_wall(ORIGIN + Vector3(0, 0, -5.0))
	var target := _target_at(ORIGIN + Vector3(0, 0, -4.2))
	await _settle()

	for level: float in [0.0, 0.3, 0.45, 0.7]:  # how far over their middle it passes
		for phase in 10:
			var p := _flight(ORIGIN + Vector3(0.0, level, 0.083 * phase), 50.0)
			p.contact_radius = 0.5
			for tick in 12:
				if p.met == null:
					p._sweep_and_advance(1.0 / 60.0)
			assert_eq(p.met, target, "%.2f m over their middle, phase %d" % [level, phase])


func test_a_wall_before_a_body_is_hit_and_not_the_body() -> void:
	var wall := _wall(ORIGIN + Vector3(0, 0, -2.0))
	_target_at(ORIGIN + Vector3(0, 0, -2.8))
	await _settle()

	var p := _flight(ORIGIN, 50.0)
	p._sweep_and_advance(0.1)
	assert_eq(p.met, wall, "whoever is behind it is covered")


func test_the_nearer_of_two_bodies_is_hit() -> void:
	var far := _target_at(ORIGIN + Vector3(0.1, 0, -4.0))
	var near := _target_at(ORIGIN + Vector3(0, 0, -2.0))
	await _settle()

	var p := _flight(ORIGIN, 50.0)
	p._sweep_and_advance(0.1)
	assert_eq(p.met, near, "not whichever joined the group first")
	assert_ne(p.met, far, "nor the one behind")


func test_the_dead_the_owner_and_bystanders_do_not_stop_a_flight() -> void:
	var corpse := _target_at(ORIGIN + Vector3(0, 0, -1.5))
	corpse.is_dead = true
	var shooter := _target_at(ORIGIN + Vector3(0, 0, -2.5))
	var spectator := _target_at(ORIGIN + Vector3(0, 0, -3.5))
	spectator.remove_from_group("damageable")
	var target := _target_at(ORIGIN + Vector3(0, 0, -4.5))
	_wall(ORIGIN + Vector3(0, 0, -5.3))
	await _settle()

	var p := _flight(ORIGIN, 60.0)
	p.owner_node = shooter
	p._sweep_and_advance(0.1)
	assert_eq(p.met, target, "it goes through all three to the one behind them")
	assert_true(p.met_body, "and tells it as a body's hit")


func test_a_shot_at_point_blank_starts_before_whoever_it_is_for() -> void:
	# It starts 1.2 m from the eye, which is beyond the middle of someone toe to toe.
	var shooter := _target_at(ORIGIN)
	var target := _target_at(ORIGIN + Vector3(0, 0, -0.85))
	await _settle()

	for level: float in [0.0, 0.5, 0.75]:
		var aim := {"from": ORIGIN + Vector3(0, level, 0), "aim_dir": Vector3.FORWARD, "camera": null}
		var p := _flight(Combat.get_spawn_pos(aim, shooter), 50.0)
		p.owner_node = shooter
		p.contact_radius = 0.5
		p._sweep_and_advance(1.0 / 60.0)
		assert_eq(p.met, target, "aimed %.1f m over their middle" % level)


func test_a_shot_does_not_start_beyond_a_wall() -> void:
	var shooter := _target_at(ORIGIN)
	var wall := _wall(ORIGIN + Vector3(0, 0, -0.8))
	await _settle()

	var p := _flight(Combat.get_spawn_pos({"from": ORIGIN, "aim_dir": Vector3.FORWARD, "camera": null}, shooter), 50.0)
	p._sweep_and_advance(1.0 / 60.0)
	assert_eq(p.met, wall, "the wall it was cast against")
