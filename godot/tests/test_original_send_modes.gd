extends "res://godot/tests/test_base.gd"
## Which server→client sends are reliable, and who gets them, follows the 1.2.9 C++: every user
## message (gmsg*, MSG_ONE/MSG_ALL) was reliable; temp entities (SVC_TEMPENTITY on MSG_BROADCAST,
## MSG_PVS, MSG_PAS) and clientdata were not. How a player looks to others was entity state.


class StubVM:
	var registered: Array[AABB] = []
	var unregistered: Array[int] = []
	var visible_to := {}  # observer handle -> bool
	var heard_by := {}  # observer handle -> bool
	var heard_at: Array[Vector3] = []

	func register_entity(aabb: AABB) -> int:
		registered.append(aabb)
		return 7

	func unregister_entity(handle: int) -> void:
		unregistered.append(handle)

	func is_entity_visible_to_observer(_h: int, obs: int) -> bool:
		return visible_to.get(obs, false)

	func is_position_audible_to_observer(pos: Vector3, obs: int) -> bool:
		heard_at.append(pos)
		return heard_by.get(obs, false)


class StatusSink extends Node:
	var calls: Array = []

	func _on_status_visual(peer_id: int, status_type: int, active: bool) -> void:
		calls.append([peer_id, status_type, active])


func _transfer_mode(script: Script, method: String) -> int:
	var cfg: Dictionary = script.get_rpc_config()
	assert_true(cfg.has(method), "%s is no longer an @rpc; this test needs a new target" % method)
	return int(cfg.get(method, {}).get("transfer_mode", -1))


func test_temp_entities_and_clientdata_are_unreliable() -> void:
	var nm: Script = NetworkManager.get_script()
	for method in ["sync_gib_burst", "sync_player_help_call", "sync_view_punch", "sync_entity_event"]:
		assert_eq(_transfer_mode(nm, method), MultiplayerPeer.TRANSFER_MODE_UNRELIABLE, method)
	assert_eq(_transfer_mode(load("res://godot/systems/decal_system.gd"), "place_rpc"),
		MultiplayerPeer.TRANSFER_MODE_UNRELIABLE, "decals were TE_DECAL / TE_GUNSHOTDECAL")


func test_user_messages_stay_reliable() -> void:
	var nm: Script = NetworkManager.get_script()
	for method in ["sync_screen_shake", "sync_screen_fade", "sync_player_damage", "sync_player_death",
			"sync_player_invis", "sync_player_status"]:
		assert_eq(_transfer_mode(nm, method), MultiplayerPeer.TRANSFER_MODE_RELIABLE, method)


func test_pvs_send_reaches_only_peers_that_see_the_box() -> void:
	var vs = load("res://godot/systems/visibility_system.gd").new()
	var stub := StubVM.new()
	vs._vm = stub
	vs._peer_observers = {2: 20, 3: 30}
	stub.visible_to = {20: true, 30: false}
	var box := AABB(Vector3(1, 2, 3), Vector3(2, 2, 2))
	var got: PackedInt32Array = vs.peers_seeing(box, PackedInt32Array([2, 3, 4]))
	assert_eq(Array(got), [2, 4], "the seeing peer, and the one with no observer yet (fail open)")
	assert_eq(stub.registered, [box], "asked about the whole box")
	assert_eq(stub.unregistered, [7], "the probe is released")
	vs.free()


func test_pvs_send_pads_a_point() -> void:
	var vs = load("res://godot/systems/visibility_system.gd").new()
	var stub := StubVM.new()
	vs._vm = stub
	vs.peers_seeing(AABB(Vector3(1, 2, 3), Vector3.ZERO), PackedInt32Array())
	assert_true(stub.registered[0].has_volume(), "a bare point is grown into a box, like an entity")
	vs.free()


func test_pas_send_reaches_only_peers_that_hear_the_point() -> void:
	var vs = load("res://godot/systems/visibility_system.gd").new()
	var stub := StubVM.new()
	vs._vm = stub
	vs._peer_observers = {2: 20, 3: 30}
	stub.heard_by = {20: true, 30: false}
	var pos := Vector3(1, 2, 3)
	var got: PackedInt32Array = vs.peers_hearing(pos, PackedInt32Array([2, 3, 4]))
	assert_eq(Array(got), [2, 4], "the hearing peer, and the one with no observer yet (fail open)")
	assert_eq(stub.heard_at, [pos, pos], "asked about the point, once per observed peer")
	vs.free()


func test_pas_send_without_a_map_reaches_everyone() -> void:
	var vs = load("res://godot/systems/visibility_system.gd").new()
	var peers := PackedInt32Array([2, 3])
	assert_eq(vs.peers_hearing(Vector3.ZERO, peers), peers, "no PVS, no PAS: fail open")
	vs.free()


func test_own_ear_is_held_to_the_pas() -> void:
	var vs = load("res://godot/systems/visibility_system.gd").new()
	assert_true(vs.is_audible_locally(Vector3.ZERO), "no map: heard")
	var stub := StubVM.new()
	vs._vm = stub
	vs._local_observer = 5
	assert_true(vs.is_audible_locally(Vector3.ZERO), "no camera yet: heard")
	vs._local_position_valid = true
	assert_false(vs.is_audible_locally(Vector3.ZERO), "outside the camera's PAS: not heard")
	stub.heard_by = {5: true}
	assert_true(vs.is_audible_locally(Vector3.ZERO), "inside it: heard")
	vs._vm = null
	vs.free()


## CHAN_STATIC went to every client, reliably; every other channel went to the PAS, unreliably.
func test_static_channel_sounds_reach_everyone_reliably() -> void:
	var ss: Script = SoundSystem.get_script()
	assert_eq(_transfer_mode(ss, "_sync_sound_3d_static"), MultiplayerPeer.TRANSFER_MODE_RELIABLE, "CHAN_STATIC")
	assert_eq(_transfer_mode(ss, "_sync_sound_3d"), MultiplayerPeer.TRANSFER_MODE_UNRELIABLE_ORDERED, "the rest")


## Doors moved and stopped on CHAN_STATIC; plats and trains moved on it but stopped on
## CHAN_WEAPON / CHAN_VOICE (CFuncPlat::HitTop and HitBottom, CFuncTrain::Wait).
func test_mover_sounds_pick_the_original_channel() -> void:
	var rotating: Script = FuncPlatRot
	assert_eq(rotating.get_base_script(), FuncPlat, "a func_platrot sounds as a func_plat does")
	for f in ["func_plat", "func_train"]:
		var src := FileAccess.get_file_as_string("res://godot/entities/%s.gd" % f)
		assert_false(src.contains("_play_door_sound(_stop_sound)"), "%s stops to the PAS" % f)
		assert_true(src.contains("_play_door_sound(_stop_sound, false)"), "%s stops to the PAS" % f)
		assert_false(src.contains("_play_door_sound(_move_sound, false)"), "%s moves on CHAN_STATIC" % f)
	var base := FileAccess.get_file_as_string("res://godot/entities/func_door_base.gd")
	assert_false(base.contains("_play_door_sound(_stop_sound, false)"), "a door stops on CHAN_STATIC")


func test_shake_picks_like_util_screenshake() -> void:
	var origin := Vector3.ZERO
	assert_true(NetworkManager.shakes(Vector3(5, 0, 0), true, origin, 10.0), "inside the radius")
	assert_false(NetworkManager.shakes(Vector3(10, 0, 0), true, origin, 10.0), "at the radius is out")
	assert_false(NetworkManager.shakes(Vector3(1, 0, 0), false, origin, 10.0), "not on the ground")
	assert_true(NetworkManager.shakes(Vector3(500, 0, 0), true, origin, 0.0), "radius 0 is everyone")


func test_render_flags_drive_invisibility_and_status_sprites() -> void:
	var p: RemotePlayer = load("res://godot/remote_player.tscn").instantiate()
	var net_sync := p.get_node(^"NetSync")
	p.remove_child(net_sync)
	net_sync.free()
	p.peer_id = 5
	_root().add_child(p)
	_spawned.append(p)
	var sink := StatusSink.new()
	_keep(sink)
	NetworkManager.register_sync_handler(sink)

	var burning := NetworkManager.PLAYER_FLAG_BURNING
	p.apply_render_flags(NetworkManager.PLAYER_FLAG_INVISIBLE | burning)
	assert_true(p.is_invisible, "invisible from the flag")
	assert_eq(sink.calls, [[5, GameConsts.StatusType.BURNING, true]], "the burning sprite went up")

	sink.calls.clear()
	p.apply_render_flags(NetworkManager.PLAYER_FLAG_INVISIBLE | burning | NetworkManager.PLAYER_FLAG_CROUCHED)
	assert_eq(sink.calls, [], "an unrelated bit changes nothing")

	p.apply_render_flags(0)
	assert_false(p.is_invisible, "visible again")
	assert_eq(sink.calls, [[5, GameConsts.StatusType.BURNING, false]], "and the sprite came down")

	NetworkManager.unregister_sync_handler(sink)


func test_every_status_sprite_has_a_flag() -> void:
	assert_eq(NetworkManager.PLAYER_STATUS_FLAGS.keys().size(), StatusSystem.STATUS_SPRITES.keys().size(),
		"a status with a sprite but no snapshot bit would never show on anyone else")
	for st in StatusSystem.STATUS_SPRITES:
		assert_true(NetworkManager.PLAYER_STATUS_FLAGS.has(st), "status %d has a flag" % st)


func test_a_thornplant_level_is_state() -> void:
	var plant: Thornplant = load("res://godot/monsters/thornplant.gd").new()
	assert_true(plant.net_sync_properties().has(":net_level"),
		"the original swapped the model on the entity; a late viewer must see the grown plant")
	plant.setup({"level": 0}, false)
	_root().add_child(plant)
	_spawned.append(plant)
	var before: Node3D = plant._model
	plant.net_level = 2
	assert_eq([plant.whole(), plant.growing], [300.0, true], "a client takes the grown stats from the snapshot")
	if before != null:
		assert_ne(plant._model, before, "and rebuilds the model in place")


func test_a_death_rides_the_unreliable_event() -> void:
	var src := FileAccess.get_file_as_string("res://godot/behaviors/entity_behavior.gd")
	var body := src.split("func die_at(")[1].split("\nfunc ")[0]
	assert_true(body.contains("publish_event("), "temp entities and sounds were never reliable")
	assert_false(body.contains("publish(state)"), "not the reliable, parked push")


## A sound reaches its PAS through SoundSystem, as GoldSrc sounds did, entity or not.
## Played from an entity event instead, it would go silent for a client that never had the entity.
func test_event_handlers_leave_sound_to_the_broadcast() -> void:
	for f in ["skeleton", "dragon", "wombat", "thornplant", "giant_plant", "lightning_cloud", "sheep", "spirit_wiz"]:
		var src := FileAccess.get_file_as_string("res://godot/monsters/%s.gd" % f)
		for handler in ["func _apply_sync_state(", "func _death_effect(", "func _show_zap(", "func _play_attack_visual("]:
			if not src.contains(handler):
				continue
			var body := src.split(handler)[1].split("\nfunc ")[0]
			assert_false(body.contains("SoundSystem.play_3d"), "%s %s plays no sound of its own" % [f, handler])


## Against the real VisibilityManager on ww_ravine: a spawn, the space under its floor (outside its
## PAS), and a spot it cannot see but can hear.
func test_pas_on_a_real_map() -> void:
	var vs = load("res://godot/systems/visibility_system.gd").new()
	vs._vm = ClassDB.instantiate(&"VisibilityManager")
	assert_true(vs._vm.setup("res://maps/ww_ravine.bsp", GameConsts.SCALE_FACTOR) > 0, "map loads")
	vs._local_observer = vs._vm.add_observer(0, Vector3.ZERO)
	var spawn := Vector3(-26.4, 49.6, 36.4)
	var below := Vector3(-28.0, 45.0, 36.0)
	var around := Vector3(-24.0, 45.0, 28.0)
	vs.set_peer_position(2, spawn)
	var peers := PackedInt32Array([2])
	assert_eq(Array(vs.peers_hearing(spawn, peers)), [2], "a sound at the listener")
	assert_eq(Array(vs.peers_hearing(below, peers)), [], "through the floor")
	assert_eq(Array(vs.peers_hearing(around, peers)), [2], "around a corner")
	assert_eq(Array(vs.peers_seeing(AABB(around, Vector3.ZERO), peers)), [], "which the PVS would drop")
	vs.set_local_position(spawn)
	assert_false(vs.is_audible_locally(below), "the local ear too")
	vs.teardown()
	vs.free()
