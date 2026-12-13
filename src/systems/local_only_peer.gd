extends MultiplayerPeerExtension
## A listen server that nobody can join: peer 1, connected from the start, with no socket under it.
##
## The browser cannot open a UDP socket, so GoldNetPeer.create_server fails there, and playing
## offline without any peer is a different path through the game than every desktop player takes
## (spawners, the host's body puppet, bots). This keeps the browser on the listen-server path: the
## host is a server like any other, it just never hears from a client. Everything sent is dropped,
## since there is nobody to send it to.
##
## No class_name: NetworkManager preloads it (README, "class_name and preload").

var _target_peer := 0
var _transfer_channel := 0
var _transfer_mode := TRANSFER_MODE_RELIABLE
var _refusing := false
var _status := CONNECTION_CONNECTED


func _get_unique_id() -> int:
	return 1


func _is_server() -> bool:
	return true


func _get_connection_status() -> ConnectionStatus:
	return _status


func _poll() -> void:
	pass


func _close() -> void:
	_status = CONNECTION_DISCONNECTED


func _disconnect_peer(_peer: int, _force: bool) -> void:
	pass


func _get_available_packet_count() -> int:
	return 0


func _get_packet_script() -> PackedByteArray:
	return PackedByteArray()


func _put_packet_script(_buffer: PackedByteArray) -> Error:
	return OK


func _get_packet_peer() -> int:
	return 0


func _get_packet_channel() -> int:
	return 0


func _get_packet_mode() -> TransferMode:
	return TRANSFER_MODE_RELIABLE


func _set_target_peer(peer: int) -> void:
	_target_peer = peer


func _set_transfer_channel(channel: int) -> void:
	_transfer_channel = channel


func _get_transfer_channel() -> int:
	return _transfer_channel


func _set_transfer_mode(mode: TransferMode) -> void:
	_transfer_mode = mode


func _get_transfer_mode() -> TransferMode:
	return _transfer_mode


func _get_max_packet_size() -> int:
	return 1 << 24


func _set_refuse_new_connections(enable: bool) -> void:
	_refusing = enable


func _is_refusing_new_connections() -> bool:
	return _refusing


func _is_server_relay_supported() -> bool:
	return false
