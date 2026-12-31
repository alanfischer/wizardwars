extends SceneTree
## The native builds' sprite sheets, rendered from the game's own models: a wizard of each class, staff in hand, in red,
## and the grail they carry off, from 8 sides, and the player's own hand with each class's staff and spells. Run from the
## project's folder, with a display; names after -- are the sheets to do, else all:
##
##     godot --rendering-driver opengl3 --path . -s "$PWD/native/tools/render_sprites.gd" -- ice ice2
##
## A wizard's sheet has its element's name, and a hand's that and the number of its slot, the staff's 1 (Wizard.weapons).
## It writes native/wizardwars/sprites/<name>.png and a .json beside it, as
## extern/lite-godot/tools/sprites.py describes them: a row for each eighth of a turn round the
## model from its front, a column for each frame of its animations.

const BoneMerge = preload("res://godot/bone_merge.gd")

const OUT := "res://native/wizardwars/sprites"
const SS := 4  # rendered this many times finer each way, then averaged down
const CELL := 80  # a wizard's cell, SPAN metres of it
const SPAN := 2.4
const HELD_CELL := 210  # the hand's cell: HELD_REACH times the view's height, so as wide as the view
const HELD_REACH := VIEW_ASPECT
const VIEW_FOV := 75.0  # local_player.tscn's camera, top to bottom
const VIEW_ASPECT := 240.0 / 128.0  # the GBA's view, over its strip of text
const MODEL_CENTRE := 0.9  # a model's origin is this far over its feet
const MODEL_FRONT := -PI / 2.0  # turns a model's front, its +X, to +Z

## An animation: its name in the native builds, the model's, how many frames taken evenly over it,
## ms a frame shows (0: the animation's own length over them), and true if it plays once. A wizard's: %s is its class's cast.
const BODY := [
	["idle", "ref_aim_staff", 1, 1000, false],
	["run", "run2", 4, 0, false],
	["staff", "ref_shoot_staff", 3, 0, true],
	["cast", "ref_shoot_%s", 3, 0, true],
	["die", "die_simple", 4, 0, true],
]
## Each class's: how its body casts, and by slot, what its hand does with a spell the native builds have: <it>idle, the
## animation that casts, and in how many frames: one of a ray's, which is cast anew four times a second while it is held. And
## then what more there is: a charge as it grows is its "run", and a whole one its "staff".
const CLASSES := {
	"fire": ["fireball", {2: ["magicmissile", "magicmissileshoot", 4], 3: ["flamelick", "flamelickshoot", 4], 4: ["fireball", "fireballshoot", 6],
			5: ["fireball", "fireballshoot", 5]}],
	"ice": ["magicmissile", {2: ["magicmissile", "magicmissileshoot", 4], 3: ["icepoke", "icepokeshoot", 6], 4: ["iceray", "icerayshoot", 1], 5: ["iceray", "icerayidle", 1]}],
	"lightning": ["zap", {2: ["lightningbolt", "lightningboltshoot", 2],
			3: ["spotbolt", "spotboltshoot", 4, [["run", "spotboltcharge", 4, 350, false], ["staff", "spotboltchargefull", 4, 0, false]]]}],
	"earth": ["thornblast", {2: ["rollingstone", "rollingstoneshoot", 5], 3: ["thornblast", "thornblastshoot", 5], 4: ["bird", "birdshoot", 5],
			5: ["staff", "staffidle", 1]}],
	"wind": ["magicmissile", {2: ["magicmissile", "magicmissileshoot", 4], 3: ["updraft", "updraftshoot", 4], 4: ["fly", "flyidle", 1],
			5: ["updraft", "updraftshoot", 4]}],
	"nature": ["thornblast", {2: ["magicmissile", "magicmissileshoot", 4], 3: ["thornblast", "thornblastshoot", 5],
			4: ["beanstalk", "beanstalkidle", 1], 5: ["beanstalk", "beanstalkidle", 1]}],
	"life": ["dualmagicmissile", {2: ["doublemagicmissile", "doublemagicmissileshoot", 4], 3: ["liferay", "liferayshoot", 1],
			4: ["forceblast", "forceblastshoot", 5], 5: ["forceblast", "forceblastshoot", 3]}],
	"death": ["magicmissile", {2: ["magicmissile", "magicmissileshoot", 4], 3: ["deathray", "deathrayshoot", 1], 4: ["skull", "skullshoot", 5], 5: ["staff", "staffmiss1", 3]}],
	"archmage": ["magicmissile", {2: ["magicmissile", "magicmissileshoot", 4], 3: ["shield", "shieldidle", 1]}],
}
# prop: a model that stands on its origin, alone; cell and span its own. One that flies or rolls has its middle so far over that, and
# is drawn about it (projectiles.h's skulls_middle and its like know how much is under the origin). turned: from its front to +Z.
const PROPS := [
	{"name": "skull", "prop": "res://models/flyingskull.mdl", "cell": 28, "span": 0.6, "middle": 0.1, "anims": [["idle", "idle", 1, 1000, false]]},
	{"name": "bird", "prop": "res://models/npc/bird.mdl", "cell": 72, "span": 2.3, "middle": 0.25, "turned": MODEL_FRONT,
			"anims": [["idle", "flapping", 4, 100, false]]},
	{"name": "stone", "prop": "res://models/rollingstone.mdl", "cell": 28, "span": 0.65, "middle": 0.0, "anims": [["idle", "roll1", 4, 0, false]]},
	{"name": "bear1", "element": "bear", "held": true, "anims": [["idle", "biteidle", 1, 1000, false], ["staff", "biteattack", 5, 0, true],
			["cast", "biteidle", 1, 1000, true]]},
	{"name": "stalk", "prop": "res://models/beanstalk.mdl", "cell": 40, "span": 1.2, "turned": PI / 2.0, "anims": [["idle", "idle", 1, 1000, false]]},
	# How it grows is its "run", and its shot its "cast": half as fast again as the models have them (thornplant.gd).
	{"name": "thorn1", "prop": "res://models/npc/thornbush1.mdl", "cell": 72, "span": 2.2, "anims": [["idle", "thornplant2_idle1", 2, 740, false],
			["run", "thornplant2_grow", 5, 2000, true], ["cast", "thornplant2_attack", 3, 267, true]]},
	{"name": "thorn2", "prop": "res://models/npc/thornbush2.mdl", "cell": 72, "span": 2.2, "anims": [["idle", "thornplant2_2_idle1", 2, 740, false],
			["run", "thornplant2_2_grow", 5, 2000, true], ["cast", "thornplant2_2_attack", 3, 267, true]]},
	{"name": "thorn3", "prop": "res://models/npc/thornbush3.mdl", "cell": 96, "span": 3.2, "anims": [["idle", "thornplant2_3_idle1", 2, 740, false],
			["run", "thornplant2_3_grow", 5, 2000, true], ["cast", "thornplant2_3_attack", 3, 267, true]]},
	{"name": "grail", "prop": "res://models/flag.mdl", "cell": 48, "span": 1.3, "anims": [["idle", "on_ground", 1, 1000, false]]},
]

var viewport: SubViewport
var camera: Camera3D


func _initialize() -> void:
	viewport = SubViewport.new()
	viewport.transparent_bg = true
	viewport.own_world_3d = true
	viewport.physics_interpolation_mode = Node.PHYSICS_INTERPOLATION_MODE_OFF  # the camera is where it is put, at once
	viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(viewport)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_CLEAR_COLOR
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color.WHITE
	env.environment.ambient_light_energy = 0.7
	viewport.add_child(env)
	camera = Camera3D.new()
	viewport.add_child(camera)
	var light := DirectionalLight3D.new()
	light.light_energy = 0.9
	camera.add_child(light)
	light.rotation_degrees = Vector3(-35, 30, 0)
	_render_all.call_deferred()


func _render_all() -> void:
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(OUT))
	var wanted := OS.get_cmdline_user_args()
	for sheet: Dictionary in _sheets():
		if wanted.is_empty() or wanted.has(sheet.name):
			await _render(sheet)
	quit()


func _sheets() -> Array:
	var all := PROPS.duplicate()
	for element: String in CLASSES:
		var body := BODY.map(func(a: Array) -> Array: return [a[0], a[1].replace("%s", CLASSES[element][0])] + a.slice(2))
		all.append({"name": element, "element": element, "team": 2, "anims": body})
		all.append({"name": element + "1", "element": element, "held": true,
				"anims": [["idle", "staffidle", 1, 1000, false], ["staff", "staffmiss1", 5, 0, true]]})
		var spells: Dictionary = CLASSES[element][1]
		for slot: int in spells:
			var spell: Array = spells[slot]
			all.append({"name": element + str(slot), "element": element, "held": true,
					"anims": [["idle", spell[0] + "idle", 1, 1000, false], ["cast", spell[1], spell[2], 0, true]] + (spell[3] if spell.size() > 3 else [])})
	return all


func _model(path: String) -> Node3D:
	return (load(path) as PackedScene).instantiate()


## AssetLoader.set_model_skin, which needs the game running.
func _skin(node: Node, team: int) -> void:
	var skins = node.get_meta("skin_%d" % team) if node.has_meta("skin_%d" % team) else null
	if skins is Array:
		for i in skins.size():
			if skins[i]:
				(node as MeshInstance3D).set_surface_override_material(i, skins[i])
	elif skins:
		(node as MeshInstance3D).set_surface_override_material(0, skins)
	for child in node.get_children():
		_skin(child, team)


func _render(sheet: Dictionary) -> void:
	var held: bool = sheet.get("held", false)
	var extra: Node3D = null  # the staff in a wizard's hand
	var prop: String = sheet.get("prop", "")
	var model := _model(prop if prop else "res://models/%s/%s.mdl" % ["hands" if held else "player", sheet.element])
	viewport.add_child(model)
	_skin(model, sheet.get("team", 1))
	var cell: int = HELD_CELL if held else sheet.get("cell", CELL)
	var span: float = sheet.get("span", SPAN)
	var dirs := 1 if held else 8
	if held:
		var h := 2.0 * 0.05 * tan(deg_to_rad(VIEW_FOV / 2.0))
		camera.projection = Camera3D.PROJECTION_FRUSTUM
		camera.near = 0.05
		camera.size = h * HELD_REACH  # its bottom right corner the view's
		camera.frustum_offset = Vector2(VIEW_ASPECT - HELD_REACH, HELD_REACH - 1.0) * h / 2.0
		camera.transform = Transform3D.IDENTITY
	elif prop:
		model.rotation.y = sheet.get("turned", 0.0)
		if sheet.has("middle"):
			model.position.y = span / 2.0 - sheet.middle
		camera.projection = Camera3D.PROJECTION_ORTHOGONAL
		camera.size = span
	else:
		model.rotation.y = MODEL_FRONT
		model.position.y = MODEL_CENTRE
		var staff := _model("res://models/staves/%s.mdl" % sheet.element)
		viewport.add_child(staff)
		staff.rotation.y = MODEL_FRONT
		staff.position.y = MODEL_CENTRE
		BoneMerge.attach(staff.find_child("Skeleton3D"), model.find_child("Skeleton3D"))
		extra = staff
		camera.projection = Camera3D.PROJECTION_ORTHOGONAL
		camera.size = SPAN
	viewport.size = Vector2i(cell * SS, cell * SS)
	var player: AnimationPlayer = model.find_child("AnimationPlayer")
	var columns := 0
	for a: Array in sheet.anims:
		columns += a[2]
	var image := Image.create(cell * columns, cell * dirs, false, Image.FORMAT_RGBA8)
	var info := {"cell": cell, "span": 0.0 if held else span, "below": 0, "anims": []}
	if held:
		info["dirs"] = 1
		info["screen"] = true
		info["reach"] = HELD_REACH
	var column := 0
	for a: Array in sheet.anims:
		var length := player.get_animation(a[1]).length
		info.anims.append([a[0], a[2], a[3] if a[3] > 0 else roundi(length * 1000.0 / a[2])])
		for f: int in a[2]:
			player.play(a[1])
			player.seek(length * (float(f + 1) if a[4] else float(f)) / a[2] * 0.999, true)
			player.pause()
			for settle in 4:  # the staff follows the hand a frame behind
				await process_frame
			for d in dirs:
				if not held:
					var angle := TAU * d / 8.0
					var middle := Vector3(0, span / 2.0, 0)
					camera.position = middle + Vector3(sin(angle), 0, cos(angle)) * 50.0
					camera.look_at(middle)
				await RenderingServer.frame_post_draw
				await RenderingServer.frame_post_draw
				image.blit_rect(_shrink(viewport.get_texture().get_image(), cell), Rect2i(0, 0, cell, cell),
						Vector2i(column * cell, d * cell))
			column += 1
	model.queue_free()
	if extra:
		extra.queue_free()
	await process_frame
	var base := ProjectSettings.globalize_path("%s/%s" % [OUT, sheet.name])
	image.save_png(base + ".png")
	FileAccess.open(base + ".json", FileAccess.WRITE).store_string(JSON.stringify(info, "\t") + "\n")
	print("wrote ", base, ".png ", image.get_size())


## SS x SS pixels to one, weighted by how solid each is.
func _shrink(image: Image, cell: int) -> Image:
	var out := Image.create(cell, cell, false, Image.FORMAT_RGBA8)
	for y in cell:
		for x in cell:
			var sum := Vector3.ZERO
			var cover := 0.0
			for j in SS:
				for i in SS:
					var c := image.get_pixel(x * SS + i, y * SS + j)
					sum += Vector3(c.r, c.g, c.b) * c.a
					cover += c.a
			if cover > 0.0:
				out.set_pixel(x, y, Color(sum.x / cover, sum.y / cover, sum.z / cover, cover / (SS * SS)))
	return out
