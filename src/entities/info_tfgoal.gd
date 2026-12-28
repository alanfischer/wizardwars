class_name InfoTFGoal
extends TFGoalBase
# info_tfgoal / i_t_g — TFC info goal entity.
# Ported from tf_info_goal.cpp (TFInfoGoal).
# Can be a brush volume (invisible trigger) or a point entity with mdl (visible, touchable).

var _candidate: Node  # who the brain is asked to let set it off
var _area: Area3D
## CTFCGoal::PlaceGoal only sets a touch on a goal with a model (brush or mdl). ww_2fort's
## "your grail has returned" goals have neither: they fire from the flag's return, and are
## not meant to be walked into.
var _touchable := true


func _ready() -> void:
	super()
	_register_for_sync()
	_parse_tf_properties(get_meta("entity", {}))

	var has_brush := is_brush_entity()

	if has_brush:
		# Brush entity: hide meshes and use Volume Area3D for player detection
		_area = GoldSrcEntity.use_volume_as_trigger(self, GameConsts.MASK_PLAYER)
	else:
		# Point entity: load mdl model and create touch area from model bbox
		var mdl_path: String = ent.get("mdl", "")
		_touchable = not mdl_path.is_empty()
		if not mdl_path.is_empty():
			var model := AssetLoader.load_model(mdl_path)
			if model:
				add_child(model)
				EntityRender.hold_sequence(model, 0)
			else:
				push_warning("info_tfgoal %d: failed to load %s" % [goal_no, mdl_path])

		_area = Area3D.new()
		_area.name = "GoalArea"
		_area.collision_layer = 0
		_area.collision_mask = GameConsts.MASK_PLAYER
		_area.monitoring = true
		_area.monitorable = false
		var sphere := SphereShape3D.new()
		sphere.radius = 1.0  # ~40 GoldSrc units
		var col := CollisionShape3D.new()
		col.shape = sphere
		_area.add_child(col)
		add_child(_area)

	_area.body_entered.connect(_on_body_entered)

	brain.by_touch = _touchable and (goal_activation & GA_PLAYER_TOUCH) != 0
	brain.delay = delay_time
	brain.wait = stay_active
	brain.rest = active_time

	# Apply initial state — match C++ EF_NODRAW behavior
	if goal_state == GoalState.REMOVED:
		_area.set_deferred("monitoring", false)
		set_entity_visible(false)

	Log.info("%d: group=%d team=%d g_a=%d g_e=%d state=%d brush=%s" % [
		goal_no, group_no, req_team, goal_activation, goal_effects, goal_state, has_brush], "tfgoal")


func _physics_process(delta: float) -> void:
	brain.think(delta)


func _on_body_entered(body: Node3D) -> void:
	Log.info("%d: body_entered: %s" % [goal_no, body.name], "tfgoal")
	if not body is CharacterBody3D:
		return
	if body.get("is_dead"):
		return
	# Client: host is authoritative for goal interactions
	if _is_network_client():
		return
	if not brain.touchable():
		Log.info("%d: blocked: state=%d (0 is inactive), g_a=%d (1 is PLAYER_TOUCH)" % [goal_no, goal_state, goal_activation], "tfgoal")
		return
	# Deferred: goal_activate mutates the scene (state, entities), which mid body_entered
	# callback re-enters the physics server and corrupts it (Linux segfault under load) —
	# same reason item_tfgoal defers its grab.
	call_deferred("goal_activate", body)


# --- State transitions ---

func goal_activate(player: Node) -> void:
	_candidate = player
	if not brain.activate():
		Log.info("%d: not activated (state=%d)" % [goal_no, goal_state], "tfgoal")
		return
	_sync_notify()
	Log.debug("%d: activated by %s" % [goal_no, str(player.name) if player else "null"], "tfgoal")


func goal_inactivate(_player: Node) -> void:
	brain.put_back()
	_sync_notify()


func goal_remove(_player: Node) -> void:
	brain.remove()
	_sync_notify()


func goal_restore(_player: Node) -> void:
	brain.put_back()
	_sync_notify()


# --- The brain's body (goal_brain_host.gd) ---

func allowed() -> bool:
	if not _meets_criteria(_candidate):
		return false
	_activator = _candidate
	return true


func give() -> void:
	if not is_instance_valid(_activator):
		_activator = null
	process_goals(_activator)


func set_open(on: bool) -> void:
	_area.set_deferred("monitoring", on)


func set_shown(on: bool) -> void:
	set_entity_visible(on)


# --- TriggerSystem interface ---

func trigger(activator_node: Node, _type: TriggerSystem.Type) -> void:
	# External triggers can activate goals in any state (including REMOVED).
	# Only player-touch activation (body_entered) respects goal_state.
	goal_activate(activator_node)
