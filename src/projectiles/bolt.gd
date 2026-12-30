class_name Bolt
extends Projectile

## What flies straight and hurts what it hits, with no splash: the magic missile, the mind missile and the ice shard. The
## rules (how fast, how hard, how long), which the native builds share, are BoltBrain's; this is its body. A subclass says
## which it is in setup() and what it looks and sounds like.

const BoltBrain = preload("res://src/brains/bolt_brain.gd")

## What it hits for; and so what it leaves behind on whom it hits (StatusSystem.on_damage_dealt).
var damage_type := GameConsts.DamageType.PHYSICAL

var _brain := BoltBrain.new()
## What this tick's flight met: a wall's collider or a body; null for nothing.
var _met: Object
var _hurt: Node  # whom that hurt, if anyone


func _setup_bolt(kind: BoltBrain.Kind, data: Dictionary, is_host: bool) -> void:
	_brain.kind = kind
	_brain.body = self
	speed = _brain.speed()
	lifetime = BoltBrain.LIFETIME
	contact_radius = BoltBrain.CONTACT
	super.setup(data, is_host)


func _host_physics(delta: float) -> void:
	_brain.think(delta)


func _on_world_hit(result: Dictionary) -> void:
	_met = result.collider


func _on_actor_hit(victim) -> void:
	_met = victim


# --- The brain's body (bolt_brain_host.gd) ---

func fly(dt: float) -> bool:
	_met = null
	_sweep_and_advance(dt)
	return _met != null


func strike(damage: float) -> void:
	_hurt = Combat.damage_chain(_met, damage, damage_type, owner_node, global_position)


func rock() -> void:
	pass


func press() -> void:
	pass


func show_hit() -> void:
	pass


func gone() -> void:
	_die()
