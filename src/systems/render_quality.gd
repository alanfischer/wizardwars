class_name RenderQuality
extends Object
## Picture-quality presets, chosen in the lobby and stored beside the renderer choice.
##
## Unlike the rendering method — which is fixed when the engine starts and costs a relaunch to
## change (see LobbyUI._show_renderer_restart_popup) — everything here is a live property on the
## viewport, so a new choice takes effect on the next frame. Every level works on all three
## rendering methods; gl_compatibility resolves MSAA the same way the RD renderers do.

const SETTINGS_PATH := "user://settings.cfg"  # shared with LobbyUI and RendererTrial
const DEFAULT_LEVEL := "medium"

## setting value -> [label, msaa, glow, water depth, sun shadows]. Ordered
## cheapest first; the lobby lists them in this order. 2x is the default because multisampling is resolved in
## tile memory on the mobile GPUs (Quest) and is close to free on any desktop part, while BSP
## maps are nothing but hard geometric edges. Glow changes how the game LOOKS rather than how
## cleanly it draws, so it stays off until asked for. The procedural sky is not a
## quality setting: it comes with dynamic weather (Skybox.procedural), its clouds ray-marched at
## every level, as Overcast marches them ahead of time for about what the flat layer cost (it
## draws them into a panorama a strip a frame). The real-time sun (MapSun) is off everywhere until the
## maps are ready for hard shadows: players and props cast them in places hlrad never would.
const LEVELS := {
	"low": ["Low — no antialiasing", Viewport.MSAA_DISABLED, false, false, false],
	"medium": ["Medium — 2x antialiasing", Viewport.MSAA_2X, false, false, false],
	"high": ["High — 4x antialiasing, glow, water", Viewport.MSAA_4X, true, true, false],
}

## Nothing in the scene renders above 1.0: the world shader clamps albedo x lightmap to it
## (goldsrc_bsp.cpp) and gl_compatibility draws into an LDR buffer either way, so a threshold AT
## 1.0 — Godot's default — would find nothing to bloom. Just under it catches what is meant to
## read as bright: spell sprites, projectile flashes, light fixtures. Additive rather than the
## default soft-light because a fireball should add light to the room, not tint it.
const GLOW_HDR_THRESHOLD := 0.9
const GLOW_INTENSITY := 0.45


static var _logged_level := ""  # so re-applying the same level on every map load stays quiet


## The stored choice, or the default when nothing is stored and when a settings file names a
## level this build no longer has.
static func load_level() -> String:
	var cfg := ConfigFile.new()
	if cfg.load(SETTINGS_PATH) != OK:
		return DEFAULT_LEVEL
	var level := str(cfg.get_value("graphics", "quality", DEFAULT_LEVEL))
	return level if LEVELS.has(level) else DEFAULT_LEVEL


## Whether this level gives liquid its depth-driven half: absorption, shoreline foam and wave
## shading. Read by main.gd rather than applied here, since it needs the loaded map, and handed
## to WaterSurfaces, which owns the liquid materials. Rides the quality level rather than the
## renderer because the depth texture it needs works on both (see WaterSurfaces).
static func water_depth_enabled(level := "") -> bool:
	return _preset(level)[3]


## The level's LEVELS row; "" is the stored level.
static func _preset(level := "") -> Array:
	return LEVELS.get(level if level else load_level(), LEVELS[DEFAULT_LEVEL])


static func save_level(level: String) -> void:
	var cfg := ConfigFile.new()
	cfg.load(SETTINGS_PATH)  # load existing; OK if missing
	cfg.set_value("graphics", "quality", level)
	cfg.save(SETTINGS_PATH)


## Push `level` onto `viewport`, and onto `env` when the caller has one — the gameplay Environment
## is built per map by Skybox.setup, so it arrives later than the viewport and is replaced on every
## map change. Safe to call on a headless server, and with a null env.
static func apply(level: String, viewport: Viewport, env: Environment = null) -> void:
	if not viewport or DisplayServer.get_name() == "headless":
		return
	var preset: Array = LEVELS.get(level, LEVELS[DEFAULT_LEVEL])
	viewport.msaa_3d = preset[1]
	OvercastClouds.set_volumetric(true)
	if MapSun.enabled() != preset[4]:
		MapSun.set_enabled(preset[4])
	if env:
		env.glow_enabled = preset[2]
		env.glow_hdr_threshold = GLOW_HDR_THRESHOLD
		env.glow_intensity = GLOW_INTENSITY
		env.glow_blend_mode = Environment.GLOW_BLEND_MODE_ADDITIVE
	# Logged for the same reason the rendering method is: a report of "it looks different / it is
	# slow" is unreadable without knowing what the machine was actually drawing at. Only on a
	# change, or every map load would repeat it.
	if level != _logged_level:
		_logged_level = level
		Log.info("Render quality: %s (msaa_3d=%d, glow=%s)" % [level, viewport.msaa_3d, preset[2]])
