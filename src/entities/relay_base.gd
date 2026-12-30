@abstract
extends "res://src/shared/relay.gd"
# What passes triggers on to others: multi_manager, trigger_relay, trigger_auto. When it passes one on, and when it
# takes another, is src/shared/relay.gd's. What it passes
# them on to, outputs(), delay_of() and fire(), is each one's own.

var _activator: Node  # who set off what it is passing on


func trigger(activator: Node, _type: TriggerSystem.Type) -> void:
	# Host-only: each downstream target is broadcast individually by the host
	# via TriggerSystem, so clients don't need to create local timers.
	if _is_network_client():
		return
	_for(activator, set_off)


func _for(activator: Variant, tell: Callable) -> void:
	var before := _activator
	_activator = activator if is_instance_valid(activator) else null
	tell.call()
	_activator = before if is_instance_valid(before) else null


func _after(seconds: float) -> Signal:
	return get_tree().create_timer(seconds).timeout


func fire_later(output: int, seconds: float) -> void:
	var activator := _activator
	_after(seconds).connect(
		func() -> void:
			if is_instance_valid(self):
				_for(activator, due.bind(output)),
		CONNECT_ONE_SHOT)
