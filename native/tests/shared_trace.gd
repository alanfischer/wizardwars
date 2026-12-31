extends SceneTree
## Plays scenarios through the game's shared scripts (src/shared/*.gd) as Godot runs them, on a stage that answers what each
## scenario says is sensed and writes down what the script has it do: the trace shared_trace.cpp writes for their
## C++. ./run.sh compares them. The scripts' actors, and the project they are in, are shared_actors.py's.
##
##   godot --headless --path project --script shared_trace.gd -- out_dir scenario.scenario...


class Stage:
	var sense := {"armed": 1.0}
	var did := ""
	var playing: RefCounted  # the script on it
	func _note(what: String) -> void: did += " " + what + ";"
	func _num(k: String) -> float: return sense.get(k, 0.0)
	func _on(k: String) -> bool: return _num(k) != 0.0
	# The trigger's.
	func armed() -> bool: return _on("armed")
	func charges() -> bool: return _on("charges")
	func repeats() -> bool: return _on("repeats")
	func rest_ms() -> int: return int(_num("rest_ms"))
	func pull(secondary: bool, charge: float) -> int:
		_note("pull %d %.3f" % [int(secondary), charge])
		return int(_num("shot"))
	func charge_up() -> bool:
		_note("charge_up")
		return _on("can_charge")
	func charge_down() -> float:
		_note("charge_down")
		return _num("charge")
	func hold_over() -> void: _note("hold_over")
	# The fireball's.
	func fly(dt: float) -> bool:  # whether it met something
		_note("fly %.3f" % dt)
		return _on("met")
	func met_someone() -> bool: return _on("someone")
	func show_burst() -> void: _note("show_burst")
	func push_out(speed: float, radius: float) -> void: _note("push_out %.3f %.3f" % [speed, radius])
	func hurt_near(damage: float, radius: float) -> void: _note("hurt_near %.3f %.3f" % [damage, radius])
	func gone() -> void: _note("gone")
	# The bolt's.
	func rock() -> void: _note("rock")
	func press() -> void: _note("press")
	func show_hit() -> void: _note("show_hit")
	# The pellets'.
	func stray(most: float) -> float: return most * _num("stray")
	func pellet(right: float, up: float, reach: float, damage: float) -> bool:
		_note("pellet %.3f %.3f %.3f %.3f" % [right, up, reach, damage])
		return _on("met")
	func splash(radius: float, damage: float) -> void: _note("splash %.3f %.3f" % [radius, damage])
	func meets(reach: float) -> bool:
		_note("meets %.3f" % reach)
		return _on("met")
	func strike(damage: float) -> void: _note("strike %.3f" % damage)
	# The bot's.
	func foe_seen() -> bool: return _on("seen")
	func foe_hidden() -> bool: return _on("hidden")
	func foe_distance() -> float: return _num("distance")
	func can_cast() -> bool: return _on("mana")
	func bursts() -> bool: return _on("bursts")
	func spell_range() -> float: return _num("range")
	func face(dt: float) -> void: _note("face %.3f" % dt)
	func faced() -> bool: return _on("faced")
	func go(ahead: int, side: int) -> void: _note("go %d %d" % [ahead, side])
	func hold(weapon: int, down: bool) -> void: _note("hold %d %d" % [weapon, int(down)])
	func roll(n: int) -> int: return int(_num("roll")) % n
	# The door's.
	func rise() -> void: _note("rise")
	func fall() -> void: _note("fall")
	func at_top() -> void: _note("at_top")
	func at_bottom() -> void: _note("at_bottom")
	# The train's: five corners in a ring, or none after the one it is at.
	func after(corner: int) -> int: return (corner + 1) % 5 if _on("more") else -1
	func speed_from(_corner: int) -> float: return _num("speed")
	func wait_at(_corner: int) -> float: return _num("wait")
	func holds_at(_corner: int) -> bool: return _on("holds")
	func teleports_to(corner: int) -> bool: return _on("teleports") and corner != 0
	func put(corner: int) -> void: _note("put %d" % corner)
	func slide_to(corner: int, speed: float) -> void: _note("slide_to %d %.3f" % [corner, speed])
	func halt() -> void: _note("halt")
	func settle() -> void: _note("settle")
	func reached(corner: int) -> void: _note("reached %d" % corner)
	func hurt_blocker(damage: float) -> void: _note("hurt_blocker %.3f" % damage)
	func reverse_gang() -> void: _note("reverse_gang")
	# The goal's, and an item's.
	func allowed() -> bool: return _on("allowed")
	func give() -> void:
		_note("give")
		if _on("removes"):  # what it does takes it away itself
			playing.play_line(["remove", "1"])
	func set_open(on: bool) -> void: _note("set_open %d" % int(on))
	func set_shown(on: bool) -> void: _note("set_shown %d" % int(on))
	func there() -> bool: return _on("there")
	func attach() -> void: _note("attach")
	func detach() -> void: _note("detach")
	func lay() -> void: _note("lay")
	func place_home() -> void: _note("place_home")
	func came_home(quiet: bool) -> void: _note("came_home %d" % int(quiet))
	# The rules': an answer for each number, turned about by what is sensed.
	func _answer(what: String, n: int) -> bool:
		_note("%s %d" % [what, n])
		return (n + int(_num("answers"))) % 2 != 0
	func anyone() -> bool: return _on("anyone")
	func by_side() -> int: return int(_num("side"))
	func state_of(goal: int) -> int:
		_note("state_of %d" % goal)
		return (goal + int(_num("states"))) % 4 - 1
	func all_are(group: int, state: int) -> bool: return _answer("all_are", group * 4 + state)
	func all_are_carried(group: int) -> bool: return _answer("all_are_carried", group)
	func carries(item: int) -> bool: return _answer("carries", item)
	func carries_any(group: int) -> bool: return _answer("carries_any", group)
	func in_group(goal: int, group: int) -> bool: return _answer("in_group", goal * 8 + group)
	func is_away(item: int) -> bool: return _answer("is_away", item)
	func is_home(item: int) -> bool: return _answer("is_home", item)
	func do_goal(goal: int, op: int) -> void: _note("do_goal %d %d" % [goal, op])
	func do_group(group: int, op: int) -> void: _note("do_group %d %d" % [group, op])
	func do_item(item: int, op: int) -> void: _note("do_item %d %d" % [item, op])
	func send_home(item: int) -> void: _note("send_home %d" % item)
	func remove_items(group: int) -> void: _note("remove_items %d" % group)
	func set_spawn(spawn: int, on: bool) -> void: _note("set_spawn %d %d" % [spawn, int(on)])
	func set_spawn_group(group: int, on: bool) -> void: _note("set_spawn_group %d %d" % [group, int(on)])
	func add_score(team: int, points: int) -> void: _note("add_score %d %d" % [team, points])
	func affect() -> void: _note("affect")
	func fire_target() -> void: _note("fire_target")
	func remove_self() -> void: _note("remove_self")
	# The hurt volume's.
	func inside() -> int: return int(_num("inside"))
	func alive(_who: int) -> bool: return _on("alive")
	func side(who: int) -> int: return (who * 3 + int(_num("sides"))) % 4 if _on("points") else int(_num("side")) + who
	func harm(who: int, entering: bool) -> bool:
		_note("harm %d %d" % [who, int(entering)])
		return _on("harmed")
	func fire(output := -1) -> void:
		_note("fire" if output < 0 else "fire %d" % output)
		if output >= 0 and _on("again"):  # it leads back to the relay
			sense["again"] = 0.0
			playing.play_line(["set_off"])
	# The relay's.
	func outputs() -> int: return int(_num("outputs"))
	func delay_of(_output: int) -> float: return _num("delay")
	func fire_later(output: int, seconds: float) -> void: _note("fire_later %d %.3f" % [output, seconds])
	# The spawn points', turned about by what is sensed.
	func count() -> int: return int(_num("points"))
	func group(i: int) -> int: return (i * 5 + int(_num("groups"))) % 4
	func active(i: int) -> bool: return (i * 7 + int(_num("used"))) % 3 != 0
	func remove_group(of: int) -> void: _note("remove_group %d" % of)
	# The comet's.
	func hunted_dead() -> bool: return _on("dead")
	func distance() -> float: return _num("distance")
	# The rays' and the bursts'.
	func mend(health: float) -> void: _note("mend %.3f" % health)
	func feed(health: float) -> void: _note("feed %.3f" % health)
	func land(reach: float) -> void: _note("land %.3f" % reach)
	func lift(speed: float, up: float, radius: float) -> void: _note("lift %.3f %.3f %.3f" % [speed, up, radius])
	func kick(speed: float, from: float) -> void: _note("kick %.3f %.3f" % [speed, from])
	func blow(speed: float, radius: float, damage: float) -> void: _note("blow %.3f %.3f %.3f" % [speed, radius, damage])
	# The comet's spell's: how each foe is, turned about by what is sensed.
	func foes() -> int: return int(_num("foes"))
	func how_far(i := -1) -> float: return _num("distance") if i < 0 else (i * 37 + int(_num("far"))) % 120
	func facing(i := 0) -> float: return ((i * 29 + int(_num("faces"))) % 200 - 100) / 100.0
	func in_sight(i: int) -> bool: return (i * 5 + int(_num("hides"))) % 3 != 0
	# What seeks.
	func prey_lives() -> bool: return _on("lives")
	func find(sees: float) -> bool:
		_note("find %.3f" % sees)
		return _on("there")
	func found() -> void: _note("found")
	func turn(degrees: float, dt := 0.0) -> void: _note("turn %.3f %.3f" % [degrees, dt])
	func steer(dt: float) -> void: _note("steer %.3f" % dt)
	func drop(struck: bool) -> void: _note("drop %d" % int(struck))
	func show_leaving(seconds: float) -> void: _note("show_leaving %.3f" % seconds)
	func climb(degrees: float, dt: float) -> void: _note("climb %.3f %.3f" % [degrees, dt])
	# The stone's.
	func show_bounce() -> void: _note("show_bounce")
	func smash(whole: float, impact: float, full: float) -> void: _note("smash %.3f %.3f %.3f" % [whole, impact, full])
	func show_fading(seconds: float) -> void: _note("show_fading %.3f" % seconds)
	# A held spell's, and the bear's.
	func mana_left() -> float: return _num("left")
	func drink(rate: float, dt: float) -> void:
		_note("drink %.3f %.3f" % [rate, dt])
		drink_at_once(roundi(rate) * dt)
	func drink_at_once(amount: float) -> void:
		_note("less %.3f" % amount)
		sense["left"] = maxf(_num("left") - amount, 0.0)
	func ran_dry() -> void: _note("ran_dry")
	func asks() -> float: return _num("asks")
	func drain() -> float: return _num("drain")
	func ready() -> bool: return _on("ready")
	func perform() -> bool:
		_note("perform")
		return _on("performed")
	func spent() -> float: return _num("spent")
	func spend(amount: float) -> void: drink_at_once(amount)
	# What a bot carries, turned about by what is sensed.
	func range_of(i: int) -> float: return (i * 7 + int(_num("ranges"))) % 5 * 6.0
	func affordable(i: int) -> bool: return (i * 5 + int(_num("purse"))) % 3 != 0
	func change(bear: bool) -> void: _note("change %d" % int(bear))
	# What has health; a fissure, a charge and a clone.
	func felled() -> void: _note("felled")
	func show_widening() -> void: _note("show_widening")
	func go_off(damage: float, radius: float) -> void: _note("go_off %.3f %.3f" % [damage, radius])
	func backfire() -> void: _note("backfire")
	func on_ground() -> bool: return _on("ground")
	func speed() -> float: return _num("speed")
	func send(degrees: float) -> void: _note("send %.3f" % degrees)
	func drift(dt: float) -> void: _note("drift %.3f" % dt)
	# A planter's, and a thornplant's.
	func now() -> float: return _num("clock")
	func stands() -> bool: return _on("stands")
	func warn() -> void: _note("warn")
	func take_down() -> void:
		_note("take_down")
		sense["stands"] = 0.0
	func plant() -> bool:
		_note("plant")
		return _on("planted")
	func stand_still(still: bool) -> void: _note("stand_still %d" % int(still))
	func top_stands() -> bool: return _on("top")
	func roof_within(height: float) -> bool:
		_note("roof_within %.3f" % height)
		return _on("roof")
	func grow() -> void: _note("grow")
	func wants_nothing() -> bool: return _on("nothing")
	func mendable() -> bool: return _on("mendable")
	func tend(cost: float) -> float:
		_note("tend %.3f" % cost)
		return _num("took")
	func shoot(harm: float, speed_: float, spits: bool) -> void: _note("shoot %.3f %.3f %d" % [harm, speed_, int(spits)])
	func missing() -> float: return _num("missing")
	# The spells' about a death.
	func show_ring() -> void: _note("show_ring")
	func foes_near(radius: float) -> int:
		_note("foes_near %.3f" % radius)
		return int(_num("foes"))
	func bless(i: int, health: float) -> void: _note("bless %d %.3f" % [i, health])
	func blind(i: int) -> void: _note("blind %d" % i)
	func life_of(i: int) -> float: return _num("life") + i * 2
	func wound(i: int, damage: float) -> void: _note("wound %d %.3f" % [i, damage])
	func perish() -> void: _note("perish")
	func eat(radius: float) -> bool:
		_note("eat %.3f" % radius)
		return _on("there")
	func feast() -> void: _note("feast")
	# The ailments'.
	func hurt(damage: float) -> void:
		_note("hurt %.3f" % damage)
		sense["life"] = _num("life") - damage
	func life() -> float: return _num("life")
	func living() -> bool: return _num("life") > 0.0
	func ended(status: int) -> void: _note("ended %d" % status)
	# PotatoC's: its variables by name.
	var code := PackedByteArray()
	var names := {}  # number -> name: from 1000 the globals
	var values := {}
	var kept := PackedByteArray()
	func set_code(to: String) -> void:
		code = to.to_ascii_buffer()
		kept.clear()
		for n in names.keys():
			if n < 1000:
				names.erase(n)
	func shown() -> String:
		var s := "" if kept.is_empty() else " " + kept.get_string_from_ascii()
		for n in names:
			if n >= 1000:
				s += " %s %d" % [names[n], values[n]]
		return s
	func keep(c: int) -> void: kept.append(c)
	func letter(at: int) -> int: return kept[at]
	func length() -> int: return kept.size()
	func piece(at: int, end: int) -> String: return kept.slice(at, end).get_string_from_ascii()
	func named(name: String, from: int) -> int:
		var n := from
		while names.has(n):
			if names[n] == name:
				return n
			n += 1
		return -1
	func add(name: String, from: int) -> int:
		while names.has(from):
			from += 1
		names[from] = name
		values[from] = 0
		return from
	func raw(at: int) -> int: return code[at]
	func raw_length() -> int: return code.size()
	func own(at: int, end: int) -> int: return named(piece(at, end), 0)
	func global(at: int, end: int) -> int: return named(piece(at, end), 1000)
	func add_own(at: int, end: int) -> int: return add(piece(at, end), 0)
	func read(v: int) -> int: return values[v]
	func write(v: int, to: int) -> void: values[v] = to
	@warning_ignore("integer_division")
	func quotient(a: int, b: int) -> int: return a / b
	func run_function(at: int, end: int, t1: int, e1: int, n1: int, t2: int, e2: int, n2: int) -> int:
		_note("%s(%s,%s)" % [piece(at, end), str(n1) if t1 < 0 else piece(t1, e1), str(n2) if t2 < 0 else piece(t2, e2)])
		return int(_num("F"))


func _init() -> void:
	var args := OS.get_cmdline_user_args()
	for path in args.slice(1):
		var stage := Stage.new()
		var trace: Variant = _play(path, stage)
		stage.playing = null
		if trace == null:
			quit(2)
			return
		FileAccess.open(args[0].path_join(path.get_file().get_basename() + ".trace"), FileAccess.WRITE).store_string(trace)
	quit(0)


func _play(path: String, stage: Stage) -> Variant:
	var trace := ""
	for line in FileAccess.get_file_as_string(path).split("\n"):
		var w := line.strip_edges().split(" ", false)
		if w.is_empty() or w[0].begins_with("#"):
			continue
		stage.did = ""
		match w[0]:
			"script":
				stage.playing = load("res://actors/%s.gd" % w[1]).new()
				stage.playing.stage = stage
				trace += "%s:%s\n" % [line, stage.playing.constants()]
			"sense": stage.sense[w[1]] = float(w[2])
			"global": stage.add(w[1], 1000)  # PotatoC's
			"code": stage.set_code(line.substr(5))
			_:
				var said: Variant = stage.playing.play_line(w)
				if said == null:
					printerr("shared_trace.gd: can't read: ", line)
					return null
				trace += "%s%s:%s |%s%s\n" % [w[0], said, stage.did if stage.did else " -", stage.playing.shown(), stage.shown()]
	return trace
