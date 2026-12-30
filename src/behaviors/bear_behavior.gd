class_name BearBehavior
extends "res://src/shared/bear.gd"

## Being a bear, a player's: src/shared/bear.gd's rules on their mana and their body. Held by Player as `bear`.

var _host: Player


func initialize(host: Player) -> void:
	_host = host


func mana_left() -> float:
	return _host.mana


func drink_at_once(amount: float) -> void:
	_host._spend_mana(amount)


func change(to_bear: bool) -> void:
	_host._change_shape(to_bear)
