extends SceneTree
## Plays brain scenarios through the game's shared scripts (src/brains/*_brain.gd) as Godot runs them,
## on a body that answers what each scenario says it senses and writes down what the script has it
## do: the trace brain_trace.cpp writes for their C++. ./run.sh compares them.
##
##   godot --headless --script brain_trace.gd -- project_dir out_dir scenario.scenario...


class FakeBody:
	var sense := {"armed": 1.0}
	var did := ""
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
	func fly(dt: float) -> int:  # a seeker's Met; for the others, whether it met something
		_note("fly %.3f" % dt)
		return int(_num("met"))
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
	# The staff's.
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
	var goal_ref: WeakRef
	var is_item := false
	func allowed() -> bool: return _on("allowed")
	func give() -> void:
		_note("give")
		if _on("removes"):  # what it does takes it away itself
			if is_item:
				goal_ref.get_ref().remove(true)
			else:
				goal_ref.get_ref().remove()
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
	func for_side() -> bool: return _on("for_side")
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
			goal_ref.get_ref().set_off()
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
	func lift(speed: float, radius: float) -> void: _note("lift %.3f %.3f" % [speed, radius])
	func kick(speed: float) -> void: _note("kick %.3f" % speed)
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
	func piece(at: int, end: int) -> String: return goal_ref.get_ref().text.slice(at, end).get_string_from_ascii()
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


var project := ""


func _init() -> void:
	var args := OS.get_cmdline_user_args()
	project = args[0]
	for i in range(2, args.size()):
		var trace: Variant = _play(args[i])
		if trace == null:
			quit(2)
			return
		var name := args[i].get_file().get_basename() + ".trace"
		FileAccess.open(args[1].path_join(name), FileAccess.WRITE).store_string(trace)
	quit(0)


func _play(path: String) -> Variant:
	var body := FakeBody.new()
	var kind := ""
	var brain = null
	var trace := ""
	for line in FileAccess.get_file_as_string(path).split("\n"):
		var w := line.strip_edges().split(" ", false)
		if w.is_empty() or w[0].begins_with("#"):
			continue
		if w[0] == "brain":
			kind = w[1]
			brain = load(project.path_join("src/brains/%s_brain.gd" % kind)).new()
			brain.body = body
			body.goal_ref = weakref(brain)
			body.is_item = kind == "item"
			continue
		if w[0] == "sense":
			body.sense[w[1]] = float(w[2])
			continue
		body.did = ""
		var said := ""
		match kind + " " + w[0]:
			"trigger think": brain.think(w[1] == "1", w[2] == "1", int(w[3]))
			"trigger secondary_waits": brain.secondary_waits = w[1] == "1"
			"trigger reset": brain.reset()
			"trigger clear": brain.clear()
			"trigger let_go": brain.let_go()
			"fireball think", "bolt think", "duel_bot think", "door think", "goal think", "hurt think", "item think", "touch think", "comet think", "train think", "seeker think", "stone think", "bear think", "vitals think", "fissure think", "clone think", "thornplant think": brain.think(float(w[1]))
			"fireball burst", "comet burst", "seeker burst": brain.burst()
			"comet pick": said = " -> %d" % brain.pick()
			"homing steer": brain.steer(float(w[1]))
			"homing sees": brain.sees = float(w[1])
			"homing looks_every": brain.looks_every = float(w[1])
			"seeker begin": brain.begin(int(w[1]))
			"seeker found": brain.found()
			"seeker leave": brain.leave()
			"stone knock": brain.knock(float(w[1]), w[2] == "1")
			"hold price": said = " -> %.3f" % brain.price(float(w[1]), float(w[2]))
			"hold cast": brain.cast(float(w[1]))
			"hold let_go": brain.let_go()
			"hold think": brain.think(float(w[1]), float(w[2]))
			"vitals begin": brain.begin(float(w[1]))
			"vitals mends":
				brain.regen_amount = float(w[1])
				brain.regen_interval = float(w[2])
			"vitals hurt": brain.hurt(float(w[1]))
			"vitals mend": brain.mend(float(w[1]))
			"vitals fell": brain.fell()
			"charge begin": brain.begin()
			"charge clear": brain.clear()
			"charge think": brain.think(float(w[1]), float(w[2]))
			"charge share": said = " -> %.3f %.3f" % [brain.share_at(brain.time), brain.harm_of(brain.share_at(brain.time))]
			"clone ready": said = " -> %d" % int(brain.ready())
			"clone cast": brain.cast(w[1] == "1")
			"planter stalk_ready": said = " -> %d" % int(brain.stalk_ready())
			"planter cast_stalk": brain.cast_stalk()
			"planter let_go": brain.let_go()
			"planter thorn_ready": said = " -> %d" % int(brain.thorn_ready())
			"planter thorn_price": said = " -> %.3f" % brain.thorn_price()
			"planter cast_thorn": said = " -> %.3f" % brain.cast_thorn()
			"thornplant grown": brain.grown()
			"thornplant shot": brain.shot()
			"thornplant is": said = " -> %.3f %.3f %.3f %.3f %.3f %.3f" % [brain.whole(), brain.damage(), brain.rests(), brain.reach(), brain.prick(), brain.push()]
			"thornplant nothing": said = " -> %d" % int(brain.wants_nothing())
			"thornplant tend": said = " -> %.3f" % brain.tend(float(w[1]), float(w[2]))
			"bear turn": brain.turn()
			"bear clear": brain.clear()
			"bolt kind": brain.kind = int(w[1])
			"bolt hit": brain.hit()
			"pellets cast": brain.cast(int(w[1]))
			"staff swing": said = " -> %d" % int(brain.swing(float(w[1]), float(w[2])))
			"door wait", "goal wait", "item wait": brain.wait = float(w[1])
			"door damage": brain.damage = float(w[1])
			"door team_no", "goal team_no", "hurt team_no", "item team_no", "touch team_no": brain.team_no = int(w[1])
			"door named": brain.named = w[1] == "1"
			"door use_only": brain.use_only = w[1] == "1"
			"door no_auto_return": brain.no_auto_return = w[1] == "1"
			"door always_returns": brain.always_returns = w[1] == "1"
			"train holding": brain.holding = w[1] == "1"
			"train speed": brain.speed = float(w[1])
			"train damage": brain.damage = float(w[1])
			"train begin": brain.begin(int(w[1]))
			"train start": brain.start()
			"train arrive":
				if brain.rolling: brain.arrive(true)
			"train set_off": brain.set_off(int(w[1]))
			"train blocked": brain.blocked()
			"touch set_wait": brain.set_wait(float(w[1]))
			"touch once": brain.once = w[1] == "1"
			"touch work": said = " -> %d" % int(brain.work(int(w[1])))
			"touch ready_again": said = " -> %d" % int(brain.ready_again())
			"relay threaded": brain.threaded = w[1] == "1"
			"relay set_off": brain.set_off()
			"relay due": brain.due(int(w[1]))
			"spawns begin": brain.begin()
			"spawns is_home": said = " -> %d" % int(brain.is_home(int(w[1])))
			"spawns pick": said = " -> %d" % brain.pick(int(w[1]), int(w[2]))
			"potatoc global": body.add(w[1], 1000)
			"potatoc code":
				body.code = line.substr(5).to_ascii_buffer()
				brain.text.clear()
				brain.clean()
				said = " " + brain.text.get_string_from_ascii()
			"potatoc run":
				for n in body.names.keys():
					if n < 1000:
						body.names.erase(n)
				said = " -> %d" % brain.run()
			"door lets_in": said = " -> %d" % int(brain.lets_in(int(w[1])))
			"door work": brain.work()
			"door toggle": brain.toggle(w[1] == "1")
			"door blocked": brain.blocked()
			"door reverse": brain.reverse()
			"door arrive":
				if brain.state == brain.State.GOING_UP: brain.hit_top()
				elif brain.state == brain.State.GOING_DOWN: brain.hit_bottom()
			"goal delay", "hurt delay", "item delay": brain.delay = float(w[1])
			"goal rest", "item rest": brain.rest = float(w[1])
			"goal by_touch", "item by_touch": brain.by_touch = w[1] == "1"
			"goal is_for", "item is_for": said = " -> %d" % int(brain.is_for(int(w[1])))
			"goal touchable", "item touchable": said = " -> %d" % int(brain.touchable())
			"goal activate", "item activate": said = " -> %d" % int(brain.activate())
			"goal put_back", "item put_back": brain.put_back()
			"goal remove": brain.remove()
			"hurt enter": brain.enter(int(w[1]))
			"hurt empty": brain.empty()
			"hurt toggle": brain.toggle()
			"ray land": brain.land(int(w[1]), w[2] == "1", w[3] == "1")
			"burst cast", "rite cast": brain.cast(int(w[1]))
			"status poison": said = " -> %d" % int(brain.poison())
			"status burn": said = " -> %d" % int(brain.burn())
			"status frost": said = " -> %d" % int(brain.frost(float(w[1])))
			"status clear": said = " -> %d" % int(brain.clear(int(w[1])))
			"status clear_all": brain.clear_all()
			"status think": brain.think(float(w[1]), w[2] == "1")
			"hurt hurts": said = " -> %d" % int(brain.hurts(int(w[1])))
			"item pause": brain.pause = float(w[1])
			"item fixed", "item home_when_dropped", "item remove_after_pause", "item home_after_pause", "item home_when_removed":
				brain.set(w[0], w[1] == "1")
			"item drop": brain.drop()
			"item go_home": brain.go_home(w[1] == "1")
			"item remove": brain.remove(w[1] == "1")
			"item restore": brain.restore()
			"goal_rules met": said = " -> %d" % int(brain.met())
			"goal_rules would_be_met": said = " -> %d" % int(brain.would_be_met())
			"goal_rules work": brain.work()
			"goal_rules home_again": brain.home_again()
			"goal_rules touches": said = " -> %d" % int(brain.touches(w[1] == "1", int(w[2]), int(w[3])))
			"goal_rules words_for": said = " -> %d" % brain.words_for(w[1] == "1", int(w[2]), int(w[3]), w[4] == "1", w[5] == "1",
					w[6] == "1", w[7] == "1", w[8] == "1")
			_:
				if kind == "goal_rules" and brain.get(w[0]) is int:
					brain.set(w[0], int(w[1]))
				elif kind == "goal_rules" and brain.get(w[0]) is bool:
					brain.set(w[0], w[1] == "1")
				else:
					printerr("brain_trace.gd: can't read: ", line)
					return null
		var state := ""
		match kind:
			"trigger": state = "down %d %d cooldown %d auto %d charging %d" % [int(brain.fire_down), int(brain.alt_down),
					brain.cooldown_ms, int(brain.auto_firing), int(brain.charging)]
			"fireball": state = "flying %d age %.3f" % [int(brain.flying), brain.age]
			"bolt": state = "flying %d age %.3f speed %.3f" % [int(brain.flying), brain.age, brain.speed()]
			"pellets": state = "-"
			"staff": state = "%.3f %.3f %.3f" % [brain.COOLDOWN, brain.DAMAGE, brain.REACH]
			"door": state = "state %d waiting %d flip %d touch %d" % [brain.state, int(brain.waiting), int(brain.pending_flip), int(brain.opens_on_touch())]
			"goal": state = "state %d pending %d resetting %d" % [brain.state, int(brain.pending), int(brain.resetting)]
			"hurt": state = "on %d occupied %d fired %d left %.3f" % [int(brain.on), int(brain.occupied), int(brain.fired), brain.left]
			"item": state = "state %d held %d moved %d pending %d lying %d %.3f home %d untouched %.3f" % [brain.state, int(brain.held),
					int(brain.moved), int(brain.pending), int(brain.lying), brain.lie_left, int(brain.going_home), brain.untouched_left]
			"goal_rules", "spawns", "ray", "burst", "rite": state = "-"
			"homing": state = "hunting %d wait %.3f" % [int(brain.hunting), brain.look_wait]
			"seeker": state = "flying %d leaving %d age %.3f life %.3f speed %.3f" % [int(brain.flying), int(brain.leaving), brain.age, brain.life, brain.speed()]
			"stone": state = "flying %d fading %d age %.3f" % [int(brain.flying), int(brain.fading), brain.age]
			"hold": state = "paid %d left %.3f" % [int(brain.paid), body._num("left")]
			"bear": state = "bear %d wait %.3f left %.3f" % [int(brain.is_bear), brain.wait, body._num("left")]
			"vitals": state = "health %.3f of %.3f dead %d last %.3f wait %.3f" % [brain.health, brain.max_health, int(brain.is_dead), brain.last_damage, brain.regen_wait]
			"fissure": state = "phase %d age %.3f" % [brain.phase, brain.age]
			"charge": state = "charging %d %.3f" % [int(brain.charging), brain.time]
			"clone": state = "age %.3f" % brain.age
			"planter": state = "building %d warned %.3f" % [int(brain.building), brain.warned_at]
			"thornplant": state = "level %d growing %d shooting %d wait %.3f" % [brain.level, int(brain.growing), int(brain.shooting), brain.wait]
			"touch": state = "fired %d rest %.3f" % [int(brain.fired), brain.rest_left]
			"train": state = "at %d holding %d rolling %d cut %d waiting %d %.3f speed %.3f hurt %.3f" % [brain.corner, int(brain.holding),
					int(brain.rolling), int(brain.cut_short), int(brain.waiting), brain.wait_left, brain.speed, brain.hurt_left]
			"relay": state = "running %d" % int(brain.running)
			"comet": state = "flying %d age %.3f" % [int(brain.flying), brain.age]
			"status": state = "poison %d burn %.3f frost %.3f dot %.3f well %d grip %.3f" % [int(brain.has(1)), brain.burn_left, brain.frost_left,
					brain.dot_wait, int(brain.well()), brain.grip()]
			"potatoc": state = "a %d b %d" % [body.values.get(1000, 0), body.values.get(1001, 0)]
			"duel_bot": state = "side %d step %.3f seen %.3f lost %.3f near %.3f" % [brain.side, brain.step_left, brain.seen_for, brain.lost_for, brain.near_for]
		trace += "%s%s:%s | %s\n" % [w[0], said, body.did if body.did else " -", state]
	return trace
