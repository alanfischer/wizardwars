class_name HolidayProp
extends Node3D
## What a weapon hits of one holiday prop, on the server only: any blow pops it (HolidayGroup.pop).
## Damageable but unhunted, so nothing aims at it, and team NONE, so nobody is its ally.
## Walking into one pops it too, and the toucher gets a treat: health and mana by its size.

const SOLID := GameConsts.MASK_HITBOX | GameConsts.MASK_TRAP

var team := GameConsts.Team.NONE
var health := 1.0  # read by the spells that hurt by a share of it (sacrifice)
## Health and mana a touch gives, for the smallest and the biggest prop.
const TREAT := Vector2(5.0, 15.0)
const TOUCH_MARGIN := 0.15

var is_dead := false
var index := 0
var treat := 0.0
var _group: HolidayGroup
var _body: StaticBody3D
var _touch: Area3D


static func make(group: HolidayGroup, prop_idx: int, at: Vector3, radius: float, height: float) -> HolidayProp:
	var prop := HolidayProp.new()
	prop._group = group
	prop.index = prop_idx
	prop.name = "Prop%d" % prop_idx
	prop.position = at
	prop.set_meta(&"_collision_center_local", Vector3(0, height * 0.5, 0))
	# Shootable, not walkable, as the siege altar is: hitscan reads the hitbox layer, a staff swing
	# the trap layer, and movement neither. A body, not an area, since a swing traces bodies only.
	# Under a plain Node3D rather than being one, or the blast sweep's fallback would skip it.
	prop._body = StaticBody3D.new()
	prop._body.collision_layer = SOLID
	prop._body.collision_mask = 0
	var shape := CollisionShape3D.new()
	var cylinder := CylinderShape3D.new()
	cylinder.radius = radius
	cylinder.height = height
	shape.shape = cylinder
	shape.position = Vector3(0, height * 0.5, 0)
	prop._body.add_child(shape)
	prop.add_child(prop._body)
	prop._touch = Area3D.new()
	prop._touch.collision_layer = 0
	prop._touch.collision_mask = GameConsts.MASK_PLAYER
	prop._touch.monitorable = false
	var reach := CylinderShape3D.new()
	reach.radius = radius + TOUCH_MARGIN
	reach.height = height
	var reach_col := CollisionShape3D.new()
	reach_col.shape = reach
	reach_col.position = shape.position
	prop._touch.add_child(reach_col)
	prop.add_child(prop._touch)
	prop.treat = lerpf(TREAT.x, TREAT.y, clampf(radius / 0.6, 0.0, 1.0))
	prop.add_to_group(&"damageable")
	prop.add_to_group(&"unhunted")
	return prop


func take_damage(_amount: float, _type: int = 0, _attacker: Node3D = null) -> void:
	if not is_dead:
		_group.pop(index)


## Polled by the group: whoever stands in it pops it and gets the treat.
func check_touch() -> void:
	if is_dead or not _touch.monitoring:
		return
	for body in _touch.get_overlapping_bodies():
		if body.get("is_dead") == false and body.has_method("heal"):
			_group.pop(index)
			body.heal(treat, null)
			if body.has_method("add_mana"):
				body.add_mana(treat)
			return


## Gone (popped) or back: out of every search and every trace while gone.
func set_gone(gone: bool) -> void:
	is_dead = gone
	_body.collision_layer = 0 if gone else SOLID
	_touch.set_deferred("monitoring", not gone)
	if gone:
		remove_from_group(&"damageable")
	else:
		add_to_group(&"damageable")
