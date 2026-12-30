class_name HoldBehavior
extends "res://src/shared/hold.gd"

## A held spell's mana, a player's: src/shared/hold.gd's rules on what they have. Held by Player as `hold`.

var _host: Player


func initialize(host: Player) -> void:
	_host = host


func mana_left() -> float:
	return _host.mana


func drink(rate: float, dt: float) -> void:
	_host.mana = maxf(_host.mana - rate * dt, 0.0)


func ran_dry() -> void:
	_host._on_mana_dry()
