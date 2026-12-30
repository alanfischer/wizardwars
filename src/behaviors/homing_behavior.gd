class_name HomingBehavior
extends RefCounted

## Search-and-chase targeting for homing projectiles. Set the config fields after
## initialize(), then call steer() once per host physics frame before moving.
##
## Only re-acquires while unlocked — a live target is chased until it dies or leaves
## the tree, so nothing switches targets mid-flight. The rules are HomingBrain's, which the native
## builds share; this is its body while it steers.

const HomingBrain = preload("res://src/brains/homing_brain.gd")

## Current lock, null while hunting.
var target: Node3D = null
var team := 0
var search_radius: float:
	get: return _brain.sees
	set(v): _brain.sees = v
var turn_speed: float:    # degrees per second
	get: return _brain.turns
	set(v): _brain.turns = v
var think_interval: float:  # seconds between searches while unlocked
	get: return _brain.looks_every
	set(v): _brain.looks_every = v

var _host: Projectile
var _on_acquire: Callable
var _brain := HomingBrain.new()
var _dir := Vector3.FORWARD  # the flight being steered


## on_acquire fires when a search lands a new lock — projectiles use it to extend
## their lifetime, and each does that on its own terms.
func initialize(host: Projectile, p_team: int, on_acquire: Callable = Callable()) -> void:
	_host = host
	team = p_team
	_on_acquire = on_acquire


## Turns `dir` toward the locked target by at most turn_speed * delta, searching for a
## new one first if unlocked. Returns the steered direction, unchanged when there is
## nothing to chase. Host-only; call before applying this tick's movement.
func steer(dir: Vector3, delta: float) -> Vector3:
	_dir = dir
	_brain.body = self  # for the while: kept, it and this would hold each other
	_brain.steer(delta)
	_brain.body = null
	if not _brain.hunting:
		target = null
	return _dir


# --- The brain's body (homing_brain_host.gd) ---

func prey_lives() -> bool:
	return is_instance_valid(target) and target.is_inside_tree() and not target.get("is_dead")


func find(sees: float) -> bool:
	# owner_node/exclude_rid are assigned by spawn_projectile AFTER setup(), so read them
	# live rather than snapshotting them at initialize() time.
	target = Combat.find_homing_target(_host, _host.owner_node, team, sees, _host.exclude_rid)
	return target != null


func found() -> void:
	if _on_acquire.is_valid():
		_on_acquire.call()


func turn(degrees: float, dt: float) -> void:
	_dir = turned(_dir, (SpatialQuery.collision_center(target) - _host.global_position).normalized(), degrees * dt)


## dir, turned toward `to` by so many degrees at most.
static func turned(dir: Vector3, to: Vector3, degrees: float) -> Vector3:
	var angle := dir.angle_to(to)
	if angle <= 0.001:
		return to
	return dir.slerp(to, clampf(deg_to_rad(degrees) / angle, 0.0, 1.0)).normalized()
