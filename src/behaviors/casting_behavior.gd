class_name CastingBehavior
extends "res://src/shared/casting.gd"

## A player's mana, and the weapons it is spent on: src/shared/casting.gd's rules on what they have. Held by Player as `casting`.

var _host: Player
# What fire() and can_pay() were given, for as long as they ask the rules.
var _weapon: Weapon
var _aim_from := Vector3.INF
var _aim_dir := Vector3.ZERO
var _charge := 0.0
var _secondary := false


func initialize(host: Player) -> void:
	_host = host


## One shot of a weapon: a FireControl.Shot.
func fire(weapon: Weapon, aim_from: Vector3, aim_dir: Vector3, charge: float, secondary: bool) -> int:
	_weapon = weapon
	_aim_from = aim_from
	_aim_dir = aim_dir
	_charge = charge
	_secondary = secondary
	var shot := cast()
	_weapon = null
	return shot


## Whether there is the mana for it.
func can_pay(weapon: Weapon) -> bool:
	_weapon = weapon
	_aim_dir = Vector3.ZERO
	var can := affords()
	_weapon = null
	return can


func mana_left() -> float:
	return _host.mana


func asks() -> float:
	return _weapon.min_mana_to_fire(_host, _aim_dir)


func drain() -> float:
	return _weapon.mana_drain if _host.peer_id >= 0 else 0.0


func ready() -> bool:
	return _weapon.can_fire(_host, _aim_dir)


func perform() -> bool:
	return _weapon.fire(_host, _aim_from, _aim_dir, _charge, _secondary)


func spent() -> float:
	return _weapon.actual_mana_cost(_host)


func spend(amount: float) -> void:
	_host._spend_mana(amount)


func drink(rate: float, dt: float) -> void:
	_host.mana = maxf(_host.mana - rate * dt, 0.0)


func ran_dry() -> void:
	_host._on_mana_dry()
