class_name UnderwaterView
extends Node
## How being under a liquid looks and sounds on this machine: the fog, the muffled mix, the
## rippling view, and the breath bubbles of every swimmer in sight. LocalPlayer owns one and
## reports where its camera is each tick.
##
## Fog and sound are GoldSrc's: the liquid texture's own fog (GoldSrcBSP reads it from the
## palette) and waterroom_type. The ripple is the software renderer's r_waterwarp. Two things are
## the port's own: the fog darkens with depth, and swimmers breathe out bubbles.

## Used where the liquid's texture carries no fog: one green for all three read as a swimming
## pool no matter what you had jumped into — ww_volcano and ww_keep are lava.
const _PRESET_FOG := {
	GameConsts.Liquid.WATER: [Color(0.06, 0.15, 0.1) * 0.4, 0.25],
	GameConsts.Liquid.SLIME: [Color(0.10, 0.16, 0.04) * 0.35, 0.45],
	GameConsts.Liquid.LAVA: [Color(0.45, 0.10, 0.02) * 0.7, 0.9],
}
## Light left at a depth, per metre under the surface, and the least of it.
const DEPTH_FALLOFF := 0.05
const DEPTH_FLOOR := 0.35
const FOG_REFRESH := 0.2
const SWIMMER_REFRESH := 0.25

const BUBBLE_MAX := 96
const BUBBLE_RISE := Vector2(1.0, 1.6)  # m/s
const BUBBLE_SIZE := Vector2(0.02, 0.05)  # radius, m
const BREATH_GAP := Vector2(1.5, 4.0)  # s between puffs
const STAND_EYE := 1.5  # where a remote swimmer's mouth is, over its origin

static var _bubble_mesh: SphereMesh
static var _warp_material: ShaderMaterial

var _liquid := GameConsts.Liquid.NONE
var _eye := Vector3.ZERO
var _fog_info := {}
var _fog_age := INF
var _env: Environment
var _warp: CanvasLayer

var _bubbles: MultiMeshInstance3D
var _live: Array[Dictionary] = []  # {pos, speed, top, phase, size}
var _next_breath := {}  # instance id -> time of the next puff
var _swimmers := {}  # instance id -> [Player, liquid top] for those whose head is under
var _swimmer_age := INF


## Fog stays enabled on every map's environment, clear above water: on gl_compatibility fog on and
## off are separate shader variants, so toggling it compiled every visible material on the first dive.
static func prime_fog(env: Environment) -> void:
	env.fog_enabled = true
	env.fog_density = 0.0
	env.fog_sky_affect = 0.0


## The bubble and ripple draws, for AssetLoader's shader warmup.
static func precache() -> void:
	if DisplayServer.get_name() == "headless":
		return
	var mm := MultiMeshInstance3D.new()
	mm.multimesh = _bubble_multimesh()
	mm.multimesh.instance_count = 1
	mm.multimesh.set_instance_transform(0, Transform3D.IDENTITY.scaled(Vector3.ONE * 0.1))
	AssetLoader.precache_node(mm)
	var rect := ColorRect.new()
	rect.size = Vector2(16, 16)
	rect.material = _warp_shader()
	AssetLoader.precache_node(rect)


static func _bubble_multimesh() -> MultiMesh:
	if _bubble_mesh == null:
		_bubble_mesh = SphereMesh.new()
		_bubble_mesh.radius = 1.0
		_bubble_mesh.height = 2.0
		_bubble_mesh.radial_segments = 10
		_bubble_mesh.rings = 5
		var mat := StandardMaterial3D.new()
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.albedo_color = Color(0.8, 0.9, 1.0, 0.35)
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		mat.disable_receive_shadows = true
		mat.render_priority = WaterSurfaces.PRIORITY_SUBMERGED  # in the pool, under its surface
		_bubble_mesh.material = mat
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.mesh = _bubble_mesh
	return mm


static func _warp_shader() -> ShaderMaterial:
	if _warp_material == null:
		_warp_material = ShaderMaterial.new()
		_warp_material.shader = preload("res://shaders/underwater_warp.gdshader")
	return _warp_material


func _ready() -> void:
	if DisplayServer.get_name() == "headless":
		set_process(false)
		return
	_bubbles = MultiMeshInstance3D.new()
	_bubbles.name = "Bubbles"
	_bubbles.top_level = true
	_bubbles.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	_bubbles.multimesh = _bubble_multimesh()
	_bubbles.multimesh.instance_count = BUBBLE_MAX
	_bubbles.multimesh.visible_instance_count = 0
	add_child(_bubbles)


func _exit_tree() -> void:
	if _liquid != GameConsts.Liquid.NONE:
		SoundSystem.set_underwater(false)


## Where the camera is this tick and what it is in.
func update_view(liquid: GameConsts.Liquid, eye: Vector3) -> void:
	_eye = eye
	if liquid != _liquid:
		_liquid = liquid
		_fog_age = INF
		SoundSystem.set_underwater(liquid != GameConsts.Liquid.NONE)
		_set_warp(liquid != GameConsts.Liquid.NONE)
	_update_fog()


func _environment() -> Environment:
	if not is_instance_valid(_env):
		var world_env := get_tree().root.find_child("WorldEnvironment", true, false) as WorldEnvironment
		_env = world_env.environment if world_env else null
	return _env


func _update_fog() -> void:
	var env := _environment()
	if env == null:
		return
	if _liquid == GameConsts.Liquid.NONE:
		env.fog_density = 0.0
		return
	_fog_age += get_physics_process_delta_time()
	if _fog_age >= FOG_REFRESH:
		_fog_age = 0.0
		_fog_info = SpatialQuery.liquid_fog_at(get_parent() as Node3D, _eye)
	var preset: Array = _PRESET_FOG.get(_liquid, _PRESET_FOG[GameConsts.Liquid.WATER])
	var color: Color = _fog_info.get("color", preset[0])
	var density: float = _fog_info.get("density", preset[1])
	var depth := maxf(float(_fog_info.get("surface_y", _eye.y)) - _eye.y, 0.0)
	var light := maxf(exp(-depth * DEPTH_FALLOFF), DEPTH_FLOOR)
	env.fog_light_color = color * light
	env.fog_light_energy = 1.0
	env.fog_density = density


func _set_warp(on: bool) -> void:
	if XRManager.is_vr:
		return  # a rippling view in a headset is nausea, not water
	if on and _warp == null:
		_warp = CanvasLayer.new()
		_warp.name = "UnderwaterWarp"
		_warp.layer = 1  # over the world, under the HUD (layer 10)
		var rect := ColorRect.new()
		rect.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		rect.mouse_filter = Control.MOUSE_FILTER_IGNORE
		rect.material = _warp_shader()
		_warp.add_child(rect)
		add_child(_warp)
	if _warp:
		_warp.visible = on


# --- Breath bubbles ---


func _process(delta: float) -> void:
	_swimmer_age += delta
	if _swimmer_age >= SWIMMER_REFRESH:
		_swimmer_age = 0.0
		_find_swimmers()
	var now := Time.get_ticks_msec() * 0.001
	for id: int in _swimmers:
		var entry: Array = _swimmers[id]
		var who := entry[0] as Player
		if not is_instance_valid(who):
			continue
		if now >= float(_next_breath.get(id, 0.0)):
			_next_breath[id] = now + randf_range(BREATH_GAP.x, BREATH_GAP.y)
			_breathe(_mouth(who), float(entry[1]))
	_step_bubbles(delta)


## Every player in sight with their head under water or slime — lava takes no breath.
func _find_swimmers() -> void:
	var found := {}
	var me := get_parent() as Player
	if me and not me.is_dead and (_liquid == GameConsts.Liquid.WATER or _liquid == GameConsts.Liquid.SLIME):
		found[me.get_instance_id()] = [me, _liquid_top(_mouth(me))]
	for node in get_tree().get_nodes_in_group(&"damageable"):
		var other := node as RemotePlayer
		if other == null or other.is_dead or not other.is_visible_in_tree():
			continue
		var head := _mouth(other)
		var liquid := SpatialQuery.liquid_at_point(other, head)
		if liquid == GameConsts.Liquid.WATER or liquid == GameConsts.Liquid.SLIME:
			found[other.get_instance_id()] = [other, _liquid_top(head)]
	_swimmers = found
	for id: int in _next_breath.keys():
		if not found.has(id):
			_next_breath.erase(id)


func _liquid_top(pos: Vector3) -> float:
	return float(SpatialQuery.liquid_fog_at(get_parent() as Node3D, pos).get("surface_y", pos.y))


func _mouth(who: Player) -> Vector3:
	if who is LocalPlayer:
		var cam := get_viewport().get_camera_3d()
		var ahead := -cam.global_basis.z if cam else Vector3.ZERO
		return (who as LocalPlayer).get_eye_position() + ahead * 0.25 + Vector3.DOWN * 0.1
	return who.global_position + Vector3(0, STAND_EYE, 0)


func _breathe(from: Vector3, top: float) -> void:
	for i in randi_range(3, 6):
		if _live.size() >= BUBBLE_MAX:
			_live.pop_front()
		_live.append({
			"pos": from + Vector3(randf_range(-0.05, 0.05), randf_range(-0.05, 0.05), randf_range(-0.05, 0.05)),
			"speed": randf_range(BUBBLE_RISE.x, BUBBLE_RISE.y),
			"delay": i * randf_range(0.05, 0.12),
			"top": top,
			"phase": randf() * TAU,
			"size": randf_range(BUBBLE_SIZE.x, BUBBLE_SIZE.y),
		})


func _step_bubbles(delta: float) -> void:
	var mm := _bubbles.multimesh
	var shown := 0
	var i := 0
	while i < _live.size():
		var b := _live[i]
		var delay: float = b.delay
		if delay > 0.0:
			b.delay = delay - delta
			i += 1
			continue
		var pos: Vector3 = b.pos
		pos.y += float(b.speed) * delta
		if pos.y >= float(b.top):
			_live.remove_at(i)
			continue
		b.pos = pos
		var phase: float = b.phase + delta * 7.0
		b.phase = phase
		var drift := Vector3(sin(phase), 0.0, cos(phase * 0.8)) * 0.03
		var size: float = b.size
		mm.set_instance_transform(shown, Transform3D(Basis.IDENTITY.scaled(Vector3.ONE * size), pos + drift))
		shown += 1
		i += 1
	mm.visible_instance_count = shown
