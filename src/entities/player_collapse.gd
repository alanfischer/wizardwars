extends EntityBase
# player_collapse — point entity (Wizard Wars only, no GoldSrc original). Whoever fires it — a
# trigger_multiple the player walks into, which stays armed for every life where a trigger_once
# would be spent on the first — stops dead, turns round, and falls to the floor as the screen
# goes black (LocalPlayer.start_collapse plays that on their own view).
# Once it is over the host kills the body, so the respawn that follows is the ordinary one and
# is what brings the world back. No `class_name` (see README "class_name and preload").

## LocalPlayer's turn + fall + fade, and a beat of black before the body goes.
const TOTAL := 1.6 + 1.0 + 1.4 + 1.0

var _collapsing: Dictionary = {}  # body instance id -> true while its collapse plays


func trigger(activator: Node, _type: TriggerSystem.Type) -> void:
	if _is_network_client():
		return
	if not GoldSrcEntity.is_player_body(activator) or not activator.is_alive:
		return
	var id := activator.get_instance_id()
	if _collapsing.has(id):
		return
	_collapsing[id] = true
	# From here nothing kills them but the collapse: no hit takes them under 1 HP. A respawn
	# (Player.reset_for_spawn) clears it again.
	activator.health_floor = maxf(activator.health_floor, 1.0)
	NetworkManager.send_player_collapse(activator)
	get_tree().create_timer(TOTAL).timeout.connect(_finish.bind(activator, id))


func _finish(body: Node, id: int) -> void:
	_collapsing.erase(id)
	if not is_instance_valid(body) or not body.is_alive:
		return
	# Down to a blow too small to burst the body (GameConsts.GIB_DAMAGE): it falls, it doesn't gib.
	body.health_floor = 0.0
	body.health = minf(body.health, 1.0)
	body.take_damage(1.0, GameConsts.DamageType.PHYSICAL, null)
