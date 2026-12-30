class_name HealthBehavior
extends "res://src/brains/vitals_brain.gd"

## Manages health, death, and optional regen. Call initialize() then tick(delta) per physics frame. The rules are VitalsBrain's,
## which the native builds share; what is here is whose health it is, and who is told.

var _host: Node
var _is_host: bool = false
var _on_death: Callable


func initialize(host: Node, hp: float, is_host: bool = true, on_death: Callable = Callable()) -> void:
	_host = host
	_is_host = is_host
	begin(hp)
	_on_death = on_death
	host.add_to_group("damageable")


func take_damage(amount: float, _type: int = 0, attacker: Node3D = null) -> void:
	if not _is_host or is_dead:
		return
	if attacker:
		NetworkManager.send_hit_confirmed_to(attacker, health - amount <= 0.0)
	hurt(amount)


func tick(delta: float) -> void:
	if _is_host:
		think(delta)


## Kill outright, skipping the damage path — for a death that isn't an injury (a summon whose
## time ran out). Same one-shot guard and death callback as taking the last point of damage,
## and no blow behind it: see last_damage.
func kill() -> void:
	if _is_host:
		last_damage = 0.0
		fell()


## The brain's (vitals_brain_host.gd).
func felled() -> void:
	_host.remove_from_group("damageable")
	if _on_death.is_valid():
		_on_death.call()
