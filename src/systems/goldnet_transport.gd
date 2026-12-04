class_name GoldnetTransport
extends StockTransport

## goldnet's answers, wrapping the installed GoldNetMultiplayer. Never names it as a type —
## libgoldnet is optional, and an unresolved type would fail to parse instead of falling back.

var _mp: MultiplayerAPI


func _init(mp: MultiplayerAPI) -> void:
	_mp = mp
	is_goldnet = true
	relevance_events = true


## Every goldnet-specific wire in one place, so none can be left half-done. Call BEFORE
## set_multiplayer: a binary too old to answer one leaves the tree on stock.
static func install(mp: MultiplayerAPI) -> GoldnetTransport:
	mp.set_relevance_events(true)
	mp.set_manual_send(true)  # snapshots go out per server tick (NetworkManager.snapshot_due), not on a timer
	mp.entity_relevance_lost.connect(NetworkManager._on_entity_relevance_lost)
	mp.server_time_received.connect(NetworkManager._on_goldnet_server_time)
	mp.update_rate_granted.connect(NetworkManager._on_update_rate_granted)
	return GoldnetTransport.new(mp)


func mark_dirty(node: Node) -> void:
	_mp.mark_dirty(node)


func set_snapshot_rate(hz: float) -> void:
	_mp.snapshot_rate = hz


func send_snapshots() -> void:
	_mp.send_snapshots()


func set_rate(bytes_per_sec: int, auto: bool) -> void:
	_mp.rate = bytes_per_sec
	_mp.auto_rate = auto


func set_update_rate(hz: int) -> void:
	_mp.update_rate = hz


func set_command_rate(hz: float, auto: bool) -> void:
	_mp.command_rate = hz
	_mp.auto_command_rate = auto


func link_stats(peer := 1) -> Dictionary:
	return _mp.get_peer_stats(peer)


func protocol_version() -> int:
	return _mp.get_protocol_version()


## GoldNetPeer: raw UDP with goldnet's own handshake, which checks the wire version and says why it
## refused. Named only through ClassDB, like the API.
func create_server_peer(port: int, max_clients: int) -> MultiplayerPeer:
	var peer: MultiplayerPeer = ClassDB.instantiate(&"GoldNetPeer")
	peer_error = int(peer.call(&"create_server", port, max_clients))
	return peer if peer_error == OK else null


func create_client_peer(address: String, port: int) -> MultiplayerPeer:
	var peer: MultiplayerPeer = ClassDB.instantiate(&"GoldNetPeer")
	peer_error = int(peer.call(&"create_client", address, port))
	return peer if peer_error == OK else null


## The reason rides the disconnect itself.
func kick(peer: MultiplayerPeer, peer_id: int, reason: String) -> bool:
	if peer == null or not peer.has_method(&"kick"):
		return false
	peer.call(&"kick", peer_id, reason)
	return true


func close_reason(peer: MultiplayerPeer) -> String:
	if peer == null or not peer.has_method(&"get_close_reason"):
		return ""
	return str(peer.call(&"get_close_reason"))


var _totals_peer := 0
var _last_totals := {}


func pop_bandwidth(peer: MultiplayerPeer) -> Array:
	if peer == null or not peer.has_method(&"get_totals"):
		return super(peer)
	var totals: Dictionary = peer.call(&"get_totals")
	if peer.get_instance_id() != _totals_peer:
		_totals_peer = peer.get_instance_id()
		_last_totals = {}
	var out := []
	for key: String in ["bytes_sent", "bytes_received", "packets_sent", "packets_received"]:
		out.append(int(totals[key]) - int(_last_totals.get(key, 0)))
	_last_totals = totals
	return out
