class_name StockTransport
extends RefCounted

## What WW asks of its network transport; stock SceneMultiplayer answers no to all of it.
## GoldnetTransport is the other answer, resolved once at install.

var is_goldnet := false        ## the identity question: handshake, sim commands, clock and cadence gates
var relevance_events := false  ## also the test seam; false = relevance needs the game-level RPC


func mark_dirty(_node: Node) -> void:
	pass


func set_snapshot_rate(_hz: float) -> void:
	pass


## Client: the most bytes per second the server may send us (GoldSrc rate), or let goldnet pick it.
func set_rate(_bytes_per_sec: int, _auto: bool) -> void:
	pass


## Client: the snapshots per second we ask to be served at (GoldSrc cl_updaterate); 0 = all of them.
## Stock serves everyone at the server's rate.
func set_update_rate(_hz: int) -> void:
	pass


func send_snapshots() -> void:
	pass


## Input packets per second (GoldSrc cl_cmdrate); 0 = one per command. Stock sends each command
## RPC as it's made.
func set_command_rate(_hz: float, _auto: bool) -> void:
	pass


## The link's measures (goldnet's get_peer_stats; a client passes 1); empty without goldnet.
func link_stats(_peer := 1) -> Dictionary:
	return {}


## goldnet's wire version; 0 = no goldnet.
func protocol_version() -> int:
	return 0


## The error from the last create_*_peer call that returned null.
var peer_error := OK


## The peer host() listens with: ENet, under stock SceneMultiplayer. Null on failure (peer_error).
func create_server_peer(port: int, max_clients: int) -> MultiplayerPeer:
	var peer := ENetMultiplayerPeer.new()
	peer_error = peer.create_server(port, max_clients)
	return peer if peer_error == OK else null


## The peer join() connects with. Null on failure (peer_error).
func create_client_peer(address: String, port: int) -> MultiplayerPeer:
	var peer := ENetMultiplayerPeer.new()
	peer_error = peer.create_client(address, port)
	return peer if peer_error == OK else null


## Drops a client with a reason it gets to show. False where the disconnect can't carry one, and
## the caller sends the reason itself.
func kick(_peer: MultiplayerPeer, _peer_id: int, _reason: String) -> bool:
	return false


## Why a client's connection failed or ended, in words; empty where the transport doesn't say.
func close_reason(_peer: MultiplayerPeer) -> String:
	return ""


## [sent bytes, received bytes, sent packets, received packets] on the socket since the last call,
## UDP/IP headers not counted.
func pop_bandwidth(peer: MultiplayerPeer) -> Array:
	var enet := peer as ENetMultiplayerPeer
	var host: ENetConnection = enet.get_host() if enet != null else null
	if host == null:
		return [0, 0, 0, 0]
	return [host.pop_statistic(ENetConnection.HOST_TOTAL_SENT_DATA),
		host.pop_statistic(ENetConnection.HOST_TOTAL_RECEIVED_DATA),
		host.pop_statistic(ENetConnection.HOST_TOTAL_SENT_PACKETS),
		host.pop_statistic(ENetConnection.HOST_TOTAL_RECEIVED_PACKETS)]
