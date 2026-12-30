class_name FuncTrain
extends "res://src/shared/train.gd"
# func_train — brush that rides a chain of path_corner entities (GoldSrc CFuncTrain).
# Each corner names the next one and supplies the wait on arrival, the speed of the
# leg leaving it, and an optional "message" target fired when the train gets there.
# Untargeted trains run from map load; named ones start on their first trigger and
# toggle stop/go after that.

## What it does along them is src/shared/train.gd's.

var _pivot: Vector3          # brush centre in local space — a corner positions THIS point
var _corners: Array[EntityBase] = []  # those it has been told of, by number
var _spent_messages := {}    # corners whose SF_CORNER_FIRE_ONCE message is used up


func _ready() -> void:
	super()
	_parse_common_properties(get_meta("entity", {}))
	speed = parse_float(ent, "speed", 100.0) * GameConsts.SCALE_FACTOR
	crush = parse_float(ent, "dmg", 2.0)

	var aabb := _compute_brush_aabb()
	_pivot = aabb.get_center()
	_build_body(aabb)

	if spawn_flags & SF_TRAIN_PASSABLE:
		_anim_body.collision_layer = 0
		_anim_body.collision_mask = 0

	# GoldSrc leaves the retrigger bit clear here, so a named train would need firing
	# twice before it moves; every WW map that names one expects a single fire.
	holding = (spawn_flags & SF_TRAIN_WAIT_RETRIGGER) != 0 \
			or (named and not (spawn_flags & SF_TRAIN_START_ON))

	state = State.AT_BOTTOM
	EntityRender.apply_render_properties(self, ent)
	# Corners register their targetnames in their own _ready, so resolve ours after.
	_activate.call_deferred()


## Snap onto the first corner (both server and client — it's pure map data), then
## start rolling if nothing has to trigger us first.
func _activate() -> void:
	var first := _corner_named(target_key)
	if first == NOWHERE:
		Log.debug("func_train '%s': first corner '%s' not found" % [name, target_key])
		return
	begin(first)
	if not _is_network_client():
		start()


func trigger(_activator: Node, type: TriggerSystem.Type) -> void:
	if not _is_network_client():
		set_off(type)


# --- What src/shared/train.gd asks for ---

func after(at: int) -> int:
	return _corner_named(_corners[at].ent.get("target", "")) if at >= 0 else NOWHERE


func speed_from(at: int) -> float:
	return parse_float(_corners[at].ent, "speed", 0.0) * GameConsts.SCALE_FACTOR


func wait_at(at: int) -> float:
	return parse_float(_corners[at].ent, "wait", 0.0)


func holds_at(at: int) -> bool:
	return (parse_spawnflags(_corners[at].ent) & SF_CORNER_WAIT_RETRIGGER) != 0


func teleports_to(at: int) -> bool:
	return (parse_spawnflags(_corners[at].ent) & SF_CORNER_TELEPORT) != 0


func put(at: int) -> void:
	position = _base_position + _dest_offset(_corners[at])


func slide_to(at: int, pace: float) -> void:
	state = State.GOING_UP  # "moving" — drives the base class's blocked/push pass
	move_speed = pace
	_play_door_sound(_move_sound)
	_linear_move(_dest_offset(_corners[at]), _arrived)


func halt() -> void:
	if _tween:
		_tween.kill()
	state = State.AT_BOTTOM


func settle() -> void:
	_play_door_sound(_stop_sound, false)


## Fires the corner's message.
func reached(corner_: int) -> void:
	var at := _corners[corner_]
	var msg: String = at.ent.get("message", "")
	if msg.is_empty() or _spent_messages.has(at):
		return
	if parse_spawnflags(at.ent) & SF_CORNER_FIRE_ONCE:
		_spent_messages[at] = true
	TriggerSystem.fire(msg, self, TriggerSystem.Type.TOGGLE)


func _arrived() -> void:
	state = State.AT_BOTTOM
	arrive(true)


## The number for the corner of that name.
func _corner_named(corner_name: String) -> int:
	if corner_name.is_empty():
		return NOWHERE
	for node in TriggerSystem.get_nodes(corner_name):
		if node is EntityBase and node is Node3D:
			if not _corners.has(node):
				_corners.append(node)
			return _corners.find(node)
	return NOWHERE


## Destination as an offset from _base_position (what _linear_move takes). GoldSrc puts
## the brush's bbox centre on the corner (origin - (mins+maxs)*0.5); for an ORIGIN-brush
## train the importer already placed the node at its pivot, so _pivot comes out ~zero.
func _dest_offset(stop: Node3D) -> Vector3:
	var parent := get_parent_node_3d()
	var local := parent.to_local(stop.global_position) if parent else stop.global_position
	return local - _pivot - _base_position


# --- Blocking ---

## Trains crush; they don't reverse like a door.
func _handle_blocked(blocker: CharacterBody3D) -> void:
	_push_frames = 0
	_in_the_way = blocker
	blocked()
	_in_the_way = null


# --- Late-join sync ---

func _get_sync_state() -> Dictionary:
	var s := super._get_sync_state()
	# A train is rarely at its spawn spot, and it parks between legs (AT_BOTTOM),
	# so always ship the position rather than only while moving.
	s["entity_pos"] = position
	return s
