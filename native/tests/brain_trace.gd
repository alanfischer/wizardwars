extends SceneTree
## Plays brain scenarios through the game's shared scripts (src/brains/*_brain.gd) as Godot runs them,
## on a body that answers what each scenario says it senses and writes down what the script has it
## do: the trace brain_trace.cpp writes for their C++. ./run.sh compares them.
##
##   godot --headless --script brain_trace.gd -- project_dir out_dir scenario.scenario...

const BRAINS := ["trigger", "fireball", "staff", "duel_bot", "door", "goal", "hurt"]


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
	func fly(dt: float) -> bool:
		_note("fly %.3f" % dt)
		return _on("met")
	func show_burst() -> void: _note("show_burst")
	func push_out(speed: float, radius: float) -> void: _note("push_out %.3f %.3f" % [speed, radius])
	func hurt_near(damage: float, radius: float) -> void: _note("hurt_near %.3f %.3f" % [damage, radius])
	func gone() -> void: _note("gone")
	# The staff's.
	func meets(reach: float) -> bool:
		_note("meets %.3f" % reach)
		return _on("met")
	func strike(damage: float) -> void: _note("strike %.3f" % damage)
	# The bot's.
	func foe_seen() -> bool: return _on("seen")
	func foe_distance() -> float: return _num("distance")
	func can_cast() -> bool: return _on("mana")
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
	func hurt_blocker(damage: float) -> void: _note("hurt_blocker %.3f" % damage)
	func reverse_gang() -> void: _note("reverse_gang")
	# The goal's.
	var goal_ref: WeakRef
	func allowed() -> bool: return _on("allowed")
	func give() -> void:
		_note("give")
		if _on("removes"):  # what it does takes it away itself
			goal_ref.get_ref().remove()
	func set_open(on: bool) -> void: _note("set_open %d" % int(on))
	func set_shown(on: bool) -> void: _note("set_shown %d" % int(on))
	# The hurt volume's.
	func inside() -> int: return int(_num("inside"))
	func alive(_who: int) -> bool: return _on("alive")
	func side(who: int) -> int: return int(_num("side")) + who
	func harm(who: int, entering: bool) -> bool:
		_note("harm %d %d" % [who, int(entering)])
		return _on("harmed")
	func fire() -> void: _note("fire")


var scripts := {}


func _init() -> void:
	var args := OS.get_cmdline_user_args()
	for b in BRAINS:
		scripts[b] = load(args[0].path_join("src/brains/%s_brain.gd" % b))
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
			brain = scripts[kind].new()
			brain.body = body
			body.goal_ref = weakref(brain)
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
			"fireball think", "duel_bot think", "door think", "goal think", "hurt think": brain.think(float(w[1]))
			"fireball burst": brain.burst()
			"staff swing": said = " -> %d" % int(brain.swing(float(w[1]), float(w[2])))
			"door wait", "goal wait": brain.wait = float(w[1])
			"door damage": brain.damage = float(w[1])
			"door team_no", "goal team_no", "hurt team_no": brain.team_no = int(w[1])
			"door named": brain.named = w[1] == "1"
			"door use_only": brain.use_only = w[1] == "1"
			"door no_auto_return": brain.no_auto_return = w[1] == "1"
			"door lets_in": said = " -> %d" % int(brain.lets_in(int(w[1])))
			"door work": brain.work()
			"door toggle": brain.toggle(w[1] == "1")
			"door blocked": brain.blocked()
			"door reverse": brain.reverse()
			"door arrive":
				if brain.state == brain.State.GOING_UP: brain.hit_top()
				elif brain.state == brain.State.GOING_DOWN: brain.hit_bottom()
			"goal delay", "hurt delay": brain.delay = float(w[1])
			"goal rest": brain.rest = float(w[1])
			"goal by_touch": brain.by_touch = w[1] == "1"
			"goal is_for": said = " -> %d" % int(brain.is_for(int(w[1])))
			"goal touchable": said = " -> %d" % int(brain.touchable())
			"goal activate": said = " -> %d" % int(brain.activate())
			"goal put_back": brain.put_back()
			"goal remove": brain.remove()
			"hurt enter": brain.enter(int(w[1]))
			"hurt empty": brain.empty()
			"hurt toggle": brain.toggle()
			"hurt hurts": said = " -> %d" % int(brain.hurts(int(w[1])))
			_:
				printerr("brain_trace.gd: can't read: ", line)
				return null
		var state := ""
		match kind:
			"trigger": state = "down %d %d cooldown %d auto %d charging %d" % [int(brain.fire_down), int(brain.alt_down),
					brain.cooldown_ms, int(brain.auto_firing), int(brain.charging)]
			"fireball": state = "flying %d age %.3f" % [int(brain.flying), brain.age]
			"staff": state = "%.3f %.3f %.3f" % [brain.COOLDOWN, brain.DAMAGE, brain.REACH]
			"door": state = "state %d waiting %d flip %d touch %d" % [brain.state, int(brain.waiting), int(brain.pending_flip), int(brain.opens_on_touch())]
			"goal": state = "state %d pending %d resetting %d" % [brain.state, int(brain.pending), int(brain.resetting)]
			"hurt": state = "on %d occupied %d fired %d left %.3f" % [int(brain.on), int(brain.occupied), int(brain.fired), brain.left]
			"duel_bot": state = "side %d step %.3f seen %.3f lost %.3f near %.3f" % [brain.side, brain.step_left, brain.seen_for, brain.lost_for, brain.near_for]
		trace += "%s%s:%s | %s\n" % [w[0], said, body.did if body.did else " -", state]
	return trace
