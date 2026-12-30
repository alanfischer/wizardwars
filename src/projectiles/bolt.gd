@abstract
class_name Bolt
extends "res://src/shared/bolt.gd"

## What the bolts have in common in Godot. How fast, how hard and how long is src/shared/bolt.gd's. A subclass says which it is
## in setup() and what it looks and sounds like.

## What it hits for; and so what it leaves behind on whom it hits (StatusSystem.on_damage_dealt).
var damage_type := GameConsts.DamageType.PHYSICAL

var _hurt: Node  # whom what it met hurt, if anyone


func _setup_bolt(which: Kind, data: Dictionary, is_host: bool) -> void:
	kind = which
	speed = pace()
	contact_radius = CONTACT
	super.setup(data, is_host)


func strike(harm: float) -> void:
	_hurt = Combat.damage_chain(_met, harm, damage_type, owner_node, global_position)


func rock() -> void:
	pass


func press() -> void:
	pass
