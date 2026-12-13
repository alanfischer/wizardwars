class_name BlenderMapAdapter
extends RefCounted
# Any Blender object with a "classname" custom property becomes an entity for
# EntityRegistry.apply_scripts; its other custom properties become string-valued keys
# (matching BSP, where every .map value is a string). Godot's GLTF importer surfaces
# those properties either as individual meta keys or nested under an `extras` dict;
# we accept both.


static func adapt(root: Node3D) -> void:
	var entities := _collect_entities(root)
	for node in entities:
		var ent := _build_entity_dict(node)
		node.set_meta("entity", ent)
		_add_trigger_volume(node, ent)
		# apply_scripts only walks direct children of root; reparent nested entities up.
		if node.get_parent() != root:
			var gxform: Transform3D = node.global_transform
			node.get_parent().remove_child(node)
			root.add_child(node)
			node.global_transform = gxform
	var collided := _add_world_collision(root)
	var added_env := _ensure_world_environment(root)
	if entities.size() > 0 or collided > 0:
		Log.info("[BlenderMap] %d entities, %d mesh colliders%s" % [
			entities.size(), collided, ", default WorldEnvironment" if added_env else ""])


# A brush entity in a BSP map (trigger_once, trigger_hurt...) arrives with its "Volume" Area3D
# already built. A Blender empty has no brush, so a `size` property ("x y z", metres, centred on
# the empty, in Godot axes) stands in for one.
static func _add_trigger_volume(node: Node3D, ent: Dictionary) -> void:
	if not ent.has("size") or node.get_node_or_null("Volume") != null:
		return
	var parts: PackedStringArray = str(ent["size"]).split(" ", false)
	if parts.size() != 3:
		push_warning("[BlenderMap] %s: size wants \"x y z\", got \"%s\"" % [node.name, ent["size"]])
		return
	var box := BoxShape3D.new()
	box.size = Vector3(float(parts[0]), float(parts[1]), float(parts[2]))
	var shape := CollisionShape3D.new()
	shape.name = "Shape"
	shape.shape = box
	var volume := Area3D.new()
	volume.name = "Volume"
	volume.add_child(shape)
	node.add_child(volume)


# Blender maps have no BSP lightmaps; without ambient light, surfaces facing away
# from the sun lamp render pure black. Add a default sky-lit environment if needed.
static func _ensure_world_environment(root: Node3D) -> bool:
	if _find_world_environment(root) != null:
		return false
	var env := Environment.new()
	env.background_mode = Environment.BG_SKY
	var sky := Sky.new()
	sky.sky_material = ProceduralSkyMaterial.new()
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	env.ambient_light_energy = 0.5
	UnderwaterView.prime_fog(env)
	var we := WorldEnvironment.new()
	we.name = "WorldEnvironment"
	we.environment = env
	root.add_child(we)
	return true


static func _find_world_environment(node: Node) -> WorldEnvironment:
	if node is WorldEnvironment:
		return node as WorldEnvironment
	for child in node.get_children():
		var found := _find_world_environment(child)
		if found != null:
			return found
	return null


# Every mesh gets a static trimesh collider unless `collide` is false or it's
# already under a manually-authored CollisionObject3D. A mesh with `visible` false is hidden
# after its collider is made: a low-poly collision stand-in for a detailed render mesh.
static func _add_world_collision(node: Node) -> int:
	var count := 0
	for child in node.get_children():
		count += _add_world_collision(child)
	if node is MeshInstance3D and not _is_under_collision_object(node) and _collide_flag(node):
		var mi := node as MeshInstance3D
		if mi.mesh != null:
			mi.create_trimesh_collision()
			var body := mi.get_node_or_null(NodePath("%s_col" % mi.name)) as StaticBody3D
			if body != null:
				body.collision_layer = GameConsts.MASK_WORLD
				body.collision_mask = 0
				count += 1
	if node is MeshInstance3D and _meta_or_extra(node, "vertex_lit") != null and bool(_meta_or_extra(node, "vertex_lit")):
		_use_vertex_light(node as MeshInstance3D)
	if node is MeshInstance3D and _meta_or_extra(node, "visible") != null and not bool(_meta_or_extra(node, "visible")):
		(node as MeshInstance3D).visible = false
	return count


# Light baked into vertex colours (tools/stl_map.py) multiplies the texture, the way a BSP
# lightmap does; Godot's GLTF import leaves vertex colours out of the albedo. Like BSP world
# geometry it sits on VISUAL_LAYER_BSP, which the map's light entities leave alone.
static func _use_vertex_light(mi: MeshInstance3D) -> void:
	mi.layers = GameConsts.VISUAL_LAYER_BSP
	if mi.mesh == null:
		return
	for i in mi.mesh.get_surface_count():
		var mat := mi.mesh.surface_get_material(i) as BaseMaterial3D
		if mat != null:
			mat.vertex_color_use_as_albedo = true


static func _is_under_collision_object(n: Node) -> bool:
	var p := n.get_parent()
	while p != null:
		if p is CollisionObject3D:
			return true
		p = p.get_parent()
	return false


static func _collide_flag(n: Node) -> bool:
	var v: Variant = _meta_or_extra(n, "collide")
	return bool(v) if v != null else true


static func _collect_entities(node: Node) -> Array:
	var out: Array = []
	if node is Node3D and _meta_or_extra(node, "classname") != null:
		out.append(node)
	for child in node.get_children():
		out.append_array(_collect_entities(child))
	return out


static func _build_entity_dict(node: Node3D) -> Dictionary:
	var ent := {}
	var extras: Dictionary = _get_extras(node)
	for k in extras:
		ent[str(k)] = _stringify(extras[k])
	for key in node.get_meta_list():
		if key == "extras":
			continue
		ent[str(key)] = _stringify(node.get_meta(key))
	return ent


# Direct meta wins over a nested `extras` entry when both are present.
static func _meta_or_extra(node: Node, key: String) -> Variant:
	if node.has_meta(key):
		return node.get_meta(key)
	var extras := _get_extras(node)
	return extras[key] if extras.has(key) else null


static func _get_extras(node: Node) -> Dictionary:
	if not node.has_meta("extras"):
		return {}
	var x = node.get_meta("extras")
	return x if x is Dictionary else {}


static func _stringify(v: Variant) -> String:
	if v is String:
		return v
	if v is bool:
		return "1" if v else "0"
	return str(v)
