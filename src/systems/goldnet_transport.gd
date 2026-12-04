class_name GoldnetTransport
extends RefCounted

## WW's network transport: the installed GoldNetMultiplayer, and GoldNetPeer under it. Names neither
## as a type, so a game folder missing libgoldnet still parses and plays offline. Without the
## library every call here is a no-op and host/join fail with ERR_UNAVAILABLE.

var _mp: MultiplayerAPI


func _init(mp: MultiplayerAPI) -> void:
	_mp = mp


## Every goldnet-specific wire in one place, so none can be left half-done. Call BEFORE
## set_multiplayer.
static func install(mp: MultiplayerAPI) -> GoldnetTransport:
	mp.set_relevance_events(true)
	mp.set_manual_send(true)  # snapshots go out per server tick (NetworkManager.snapshot_due), not on a timer
	mp.entity_relevance_lost.connect(NetworkManager._on_entity_relevance_lost)
	mp.server_time_received.connect(NetworkManager._on_goldnet_server_time)
	mp.update_rate_granted.connect(NetworkManager._on_update_rate_granted)
	return GoldnetTransport.new(mp)


## False when libgoldnet isn't loaded: the game can play offline, and nothing else.
func available() -> bool:
	return _mp != null


func mark_dirty(node: Node) -> void:
	if _mp:
		_mp.mark_dirty(node)


func set_snapshot_rate(hz: float) -> void:
	if _mp:
		_mp.snapshot_rate = hz


func send_snapshots() -> void:
	if _mp:
		_mp.send_snapshots()


## Client: the most bytes per second the server may send us (GoldSrc rate), or let goldnet pick it.
func set_rate(bytes_per_sec: int, auto: bool) -> void:
	if _mp:
		_mp.rate = bytes_per_sec
		_mp.auto_rate = auto


## Client: the snapshots per second we ask to be served at (GoldSrc cl_updaterate); 0 = all of them.
func set_update_rate(hz: int) -> void:
	if _mp:
		_mp.update_rate = hz


## Input packets per second (GoldSrc cl_cmdrate); 0 = one per command.
func set_command_rate(hz: float, auto: bool) -> void:
	if _mp:
		_mp.command_rate = hz
		_mp.auto_command_rate = auto


## The link's measures (goldnet's get_peer_stats; a client passes 1).
func link_stats(peer := 1) -> Dictionary:
	return _mp.get_peer_stats(peer) if _mp else {}


## goldnet's wire version; 0 = no goldnet.
func protocol_version() -> int:
	return _mp.get_protocol_version() if _mp else 0


## The error from the last create_*_peer call that returned null.
var peer_error := OK


## The peer host() listens with: GoldNetPeer, raw UDP with goldnet's own handshake. Null on failure
## (peer_error).
func create_server_peer(port: int, max_clients: int) -> MultiplayerPeer:
	var peer := _new_peer()
	if peer == null:
		return null
	peer_error = int(peer.call(&"create_server", port, max_clients)) as Error
	return peer if peer_error == OK else null


## The peer join() connects with. Null on failure (peer_error).
func create_client_peer(address: String, port: int) -> MultiplayerPeer:
	var peer := _new_peer()
	if peer == null:
		return null
	peer_error = int(peer.call(&"create_client", address, port)) as Error
	return peer if peer_error == OK else null


func _new_peer() -> MultiplayerPeer:
	if _mp == null or not ClassDB.class_exists(&"GoldNetPeer"):
		peer_error = ERR_UNAVAILABLE
		return null
	return ClassDB.instantiate(&"GoldNetPeer")


## Drops a client, with a reason that rides the disconnect itself.
func kick(peer: MultiplayerPeer, peer_id: int, reason: String) -> void:
	if peer != null and peer.has_method(&"kick"):
		peer.call(&"kick", peer_id, reason)


## Why a client's connection failed or ended, in words; empty if it didn't say.
func close_reason(peer: MultiplayerPeer) -> String:
	if peer == null or not peer.has_method(&"get_close_reason"):
		return ""
	return str(peer.call(&"get_close_reason"))


var _totals_peer := 0
var _last_totals := {}


## [sent bytes, received bytes, sent packets, received packets] on the socket since the last call,
## UDP/IP headers not counted.
func pop_bandwidth(peer: MultiplayerPeer) -> Array:
	if peer == null or not peer.has_method(&"get_totals"):
		return [0, 0, 0, 0]
	var totals: Dictionary = peer.call(&"get_totals")
	if peer.get_instance_id() != _totals_peer:
		_totals_peer = peer.get_instance_id()
		_last_totals = {}
	var out := []
	for key: String in ["bytes_sent", "bytes_received", "packets_sent", "packets_received"]:
		out.append(int(totals[key]) - int(_last_totals.get(key, 0)))
	_last_totals = totals
	return out
