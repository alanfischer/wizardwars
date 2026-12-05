extends Node3D
## Renders the procedural sky's clouds from a map's spawn. OUT=dir, MAPS=a,b, STORM=0, VOL=1 for
## the volumetric (High quality) clouds, RAIN=0.8 for rain, SNOW=1 for it to fall as snow, WIND=8
## for a wind to drift it (m/s, toward WIND_DIR degrees), MELT=1 to melt holes in it every 6 m as
## fireballs would (ICE=1 glazes the wet ground over first, so they thaw holes in it), FIRE=1 to light a fire satchel's spiral where the snow lies deepest under the
## "ground" view and shoot it before and after. PERF=1 instead prints the GPU frame time looking
## up, with the volumetric clouds off and on. LOOK="yaw pitch [rise]" shoots one view instead, yaw
## from the sun's, from rise metres over the spawn. SUN=1 lights it with MapSun's real-time sun
## rather than the baked one; CONVERT=1 reconverts the map first; CLEAR=1 clears the sky of cloud. DAY=n shoots the views n times across a day,
## midnight to midnight, as day_0000.png on. MOON=0.25 sets the moon's phase, and LOOK=moon shoots
## it close. TOWERING=0.8 raises thunderheads round the horizon.

const _Towers = preload("res://addons/overcast/overcast_towers.gd")

func _ready() -> void:
	ServerVars.set_from_string("dynamic_weather", "1")
	var out := OS.get_environment("OUT")
	var storm := float(OS.get_environment("STORM")) if OS.get_environment("STORM") != "" else 0.0
	for map_name in OS.get_environment("MAPS").split(","):
		# The converted scene the game plays, which carries the sun-share bake cloud shadows need.
		var scn := "user://resources/maps/%s.scn" % map_name
		if OS.get_environment("CONVERT") == "1":
			var converter := MapConverter.new()
			add_child(converter)
			converter.convert(map_name)
			converter.queue_free()
		var map: Node3D = load(scn if ResourceLoader.exists(scn) else "res://maps/%s.bsp" % map_name).instantiate()
		EntityRender.apply_color_space(map)
		add_child(map)
		AssetLoader.light_grid = LightGrid.from_meta(map)  # as main loads it, for what it lights
		var sky := Skybox.new()
		add_child(sky)
		Game.skybox = sky
		OvercastClouds.set_volumetric(OS.get_environment("VOL") == "1")
		var ws := map.get_node_or_null("worldspawn")
		var sky_name: String = ws.get_meta("entity").get("skyname", "") if ws else ""
		MapSun.set_enabled(OS.get_environment("SUN") == "1")
		MapSun.setup(map)
		sky.setup(sky_name, map, _find(map, "light_environment"))
		if sky.overcast:
			sky.overcast.set_weather(storm, sky.overcast.snowy)
		if OS.get_environment("CLEAR") == "1":
			sky.overcast.cloud_amount = 0.0
			sky.overcast.cirrus_amount = 0.0
		if OS.get_environment("TOWERING") != "":
			sky.overcast.cloud_towering = float(OS.get_environment("TOWERING"))
		if OS.get_environment("TIME") != "":
			ServerVars.set_from_string("time", OS.get_environment("TIME"))
		if OS.get_environment("MOON") != "":
			ServerVars.set_from_string("moon", OS.get_environment("MOON"))
		NightMode.apply(map)
		var weather: WeatherSystem = null
		if OS.get_environment("RAIN") != "":
			ServerVars.set_from_string("rain", OS.get_environment("RAIN"))
			if OS.get_environment("TEMP") != "":
				ServerVars.set_from_string("temperature", OS.get_environment("TEMP"))
			if OS.get_environment("WIND") != "":
				ServerVars.set_from_string("wind", OS.get_environment("WIND"))
				ServerVars.set_from_string("wind_dir", OS.get_environment("WIND_DIR") if OS.get_environment("WIND_DIR") != "" else "0")
			weather = WeatherSystem.new()
			weather.map_root = map
			add_child(weather)
			Game.weather_system = weather
			if OS.get_environment("ICE") == "1":
				weather.ground.wetness = 1.0  # frozen hard, if TEMP is below freezing
			weather.settle()
			weather.bake_drifts()
		var spawn := {}
		for cls in ["info_player_deathmatch", "info_player_start", "info_player_teamspawn"]:
			spawn = _find(map, cls)
			if not spawn.is_empty():
				break
		var cam := Camera3D.new()
		cam.fov = 80.0
		cam.far = 4000.0
		add_child(cam)
		cam.global_position = _gs(spawn.get("origin", "0 0 0")) + Vector3(0, 1.0, 0)
		cam.current = true
		var sun: Vector3 = sky._params.get("sun_dir", Vector3.UP)
		var sun_yaw := rad_to_deg(atan2(-sun.x, -sun.z))
		if weather and OS.get_environment("MELT") == "1" and weather.rain_floor:
			# A hole every 6 m over the whole rain floor, wherever the views end up looking.
			var f := weather.rain_floor
			var dims := f.image.get_size()
			var cell := f.size / Vector2(dims)
			for j in range(0, dims.y, ceili(6.0 / cell.y)):
				for i in range(0, dims.x, ceili(6.0 / cell.x)):
					WeatherSystem.heat_ground(Vector3(f.origin.x + (i + 0.5) * cell.x,
						f.image.get_pixel(i, j).r, f.origin.z + (j + 0.5) * cell.y), 1.5)
		var views := [[sun_yaw + 180.0, 20.0, "away"], [sun_yaw, 15.0, "sun"],
			[sun_yaw + 90.0, 55.0, "up"], [sun_yaw + 90.0, 8.0, "horizon"],
			[sun_yaw + 180.0, -30.0, "ground"]]
		if weather and OS.get_environment("FIRE") == "1":
			# Where the snow lies deepest under the "ground" view's middle, in steps of 0.25 m.
			var ground_view: Array = views[-1]
			cam.rotation_degrees = Vector3(ground_view[1], ground_view[0], 0)
			var look := -cam.global_basis.z
			var at := Vector3.INF
			var deepest := 0.1
			for k in 400:
				var p := cam.global_position + look * (k * 0.25)
				var ground: float = weather.floor_at(p)
				var depth := weather.ground.snow_depth_at(p)
				if ground >= p.y - 3.0 and depth > deepest:
					deepest = depth
					at = Vector3(p.x, ground, p.z)
			if at != Vector3.INF:
				# Shot from 6 m back toward the spawn and 4 m up, before and after.
				var spawn_at := cam.global_position
				var back := Vector3(spawn_at.x - at.x, 0.0, spawn_at.z - at.z).normalized()
				cam.global_position = at + back * 6.0 + Vector3.UP * 4.0
				cam.look_at(at)
				await _shoot("%s/%s_fire_before.png" % [out, map_name])
				var spiral := FireSpiral.new()
				spiral.setup({"position": at + Vector3(0, 0.5, 0), "team": 0, "start_angle": 0.0})
				add_child(spiral)
				await spiral.tree_exited
				await _shoot("%s/%s_fire.png" % [out, map_name], 30)  # its last flames burning out
				cam.global_position = spawn_at
		if OS.get_environment("PERF") == "1":
			cam.rotation_degrees = Vector3(50.0, sun_yaw + 180.0, 0)
			DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
			Engine.max_fps = 0
			for vol in [false, true, false, true]:
				OvercastClouds.set_volumetric(vol)
				for i in 60:
					await get_tree().process_frame
				var t0 := Time.get_ticks_usec()
				for i in 300:
					await get_tree().process_frame
				var ms := (Time.get_ticks_usec() - t0) / 300.0 / 1000.0
				print("PERF %s %v %s %.2f ms/frame" % [map_name, DisplayServer.window_get_size(), "volumetric" if vol else "flat", ms])
			get_tree().quit()
			return
		if OS.get_environment("LOOK") == "moon":
			var m: Vector3 = sky.overcast.moon_dir()
			cam.fov = 30.0
			views = [[rad_to_deg(atan2(-m.x, -m.z)), rad_to_deg(asin(m.y)), "moon"]]
		elif OS.get_environment("LOOK") != "":
			var look := OS.get_environment("LOOK").split(" ")
			cam.global_position.y += float(look[2]) if look.size() > 2 else 0.0
			views = [[sun_yaw + float(look[0]), float(look[1]), "look"]]
		var day := int(OS.get_environment("DAY"))
		for v in views:
			cam.rotation_degrees = Vector3(v[1], v[0], 0)
			if day <= 0:
				await _shoot("%s/%s_%s.png" % [out, map_name, v[2]])
			for i in day:
				ServerVars.set_from_string("time", str(24.0 * i / day))
				NightMode.apply(map)
				await _shoot("%s/%s_%s_day_%04d.png" % [out, map_name, v[2], i], 2)
		map.queue_free()
		sky.queue_free()
		if weather:
			weather.queue_free()
		cam.queue_free()
		await get_tree().process_frame
	get_tree().quit()

## The view as drawn once it has had `frames` to settle, saved to `path`.
func _shoot(path: String, frames := 6) -> void:
	if OS.get_environment("TOWERING") != "":
		frames = maxi(frames, _Towers.STRIPS + 4)  # their atlas drawn whole
	for i in frames:
		await get_tree().process_frame
	await RenderingServer.frame_post_draw
	get_viewport().get_texture().get_image().save_png(path)

func _find(root: Node, cls: String) -> Dictionary:
	for c in root.get_children():
		if c.has_meta("entity") and c.get_meta("entity").get("classname", "") == cls:
			return c.get_meta("entity")
	return {}

func _gs(s: String) -> Vector3:
	var p := s.split(" ")
	var g := Vector3(float(p[0]), float(p[1]), float(p[2]))
	return Vector3(-g.x, g.z, g.y) * GameConsts.SCALE_FACTOR
