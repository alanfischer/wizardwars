extends CanvasLayer
## On-screen controls for a touch screen, after Wanderyn's: a stick under the left thumb that
## moves, a drag anywhere else that looks, and buttons for what the keys and mouse buttons do.
##
## Right thumb: Cast (Mouse 1), Alt (Mouse 2), Jump, Satchel (held, the fuse burns; let go, it is
## thrown) and Use. Along the top: the previous and next spell either side of the clock, the class
## menu, and the pause menu, which a phone has no Escape key for.
##
## The stick presses the move actions as far as it leans (pmove walks as far as Input.get_vector
## says), and the buttons send the same actions the keys do as input events, since the player
## reads casting, spells and the satchel off events rather than polling. The drag turns the player
## through LocalPlayer.look, as the mouse does. A touch also arrives as an emulated mouse click,
## which the menus need and the player ignores while these controls are showing.
##
## They show from the start on a phone or tablet, and anywhere else after the first touch; they
## stand aside while a menu is up (the lobby, the pause menu, team and class, chat), whose nodes
## join MENU_GROUP for that.
##
## No class_name: autoloaded as TouchControls (README, "class_name and preload").

## Nodes that, while visible, take touches as clicks on their own buttons instead of play.
const MENU_GROUP := &"touch_menu"

## Radians the view turns per pixel dragged.
const LOOK_SENSITIVITY := 0.005

enum Role { STICK, LOOK, CAST, ALT, JUMP, SATCHEL, USE, PREV, NEXT, CLASS, MENU }

## role: [label, the action it sends, corner, centre in from that corner, radius]. Corners: "br"
## bottom right (in from the right, up from the bottom), "tc" top centre (right of the middle, down
## from the top). Distances in screen heights.
const BUTTONS := {
	Role.CAST: ["Cast", &"attack", "br", Vector2(0.17, 0.2), 0.1],
	Role.ALT: ["Alt", &"attack2", "br", Vector2(0.37, 0.33), 0.07],
	Role.JUMP: ["Jump", &"jump", "br", Vector2(0.42, 0.12), 0.075],
	Role.SATCHEL: ["Satchel", &"satchel", "br", Vector2(0.13, 0.44), 0.065],
	Role.USE: ["Use", &"use", "br", Vector2(0.64, 0.1), 0.06],
	Role.PREV: ["Prev", &"weapon_prev", "tc", Vector2(-0.3, 0.09), 0.06],
	Role.NEXT: ["Next", &"weapon_next", "tc", Vector2(0.3, 0.09), 0.06],
	Role.CLASS: ["Class", &"class_menu", "tc", Vector2(0.55, 0.09), 0.055],
	Role.MENU: ["Menu", &"ui_cancel", "tc", Vector2(0.75, 0.09), 0.055],
}
## The stick takes touches on this share of the screen from the left.
const STICK_SHARE := 0.4
const STICK_RADIUS := 0.13
## A button is easier to hit than it looks.
const HIT_SLOP := 1.3

## Whether the controls are in use on this device: a touch screen has been touched.
var active := false

var _pad: Control
## Touch index -> Role.
var _touches := {}
## Touch index -> where it was last. A drag's own `relative` will not do in the browser: Godot's web
## build measures it from the last touch in the same place in the browser's list of the touches that
## moved, not from the same finger, so with the stick held a look leapt by the distance between them.
var _last := {}
var _stick_base := Vector2.ZERO
var _stick_at := Vector2.ZERO
var _held := {}
var _was_playing := false


func _ready() -> void:
	layer = 20  # over the HUD (10), under team select (90) and the lobby (100)
	process_mode = Node.PROCESS_MODE_ALWAYS
	_pad = Control.new()
	_pad.set_anchors_preset(Control.PRESET_FULL_RECT)
	_pad.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_pad.draw.connect(_draw_pad)
	_pad.resized.connect(_pad.queue_redraw)
	add_child(_pad)
	active = OS.has_feature("mobile") or OS.has_feature("web_android") or OS.has_feature("web_ios")
	visible = false


## True while the controls stand in for the keyboard and mouse: on a touch screen, in a match, with
## no menu up. The player casts on this where it would otherwise need the mouse captured.
func playing() -> bool:
	if not active or Gamepad.active or XRManager.is_vr or Game.local_player == null:
		return false
	for node in get_tree().get_nodes_in_group(MENU_GROUP):
		if node is CanvasItem and (node as CanvasItem).is_visible_in_tree():
			return false
		if node is CanvasLayer and (node as CanvasLayer).visible:
			return false
	return true


func _process(_delta: float) -> void:
	var now := playing()
	if now != _was_playing:
		_was_playing = now
		visible = now
		if not now:
			_release_all()
		_pad.queue_redraw()


func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT:
		_release_all()


func _input(event: InputEvent) -> void:
	if event is InputEventScreenTouch and not active:
		active = true
		return  # this touch is the one that found the screen: the menus may want it as a click
	if not _was_playing:
		return
	if event is InputEventScreenTouch:
		if event.pressed and not event.canceled:
			_touch_down(event.index, event.position)
		else:
			_touch_up(event.index)
		_pad.queue_redraw()
	elif event is InputEventScreenDrag and _touches.has(event.index):
		var moved: Vector2 = event.position - _last.get(event.index, event.position)
		_last[event.index] = event.position
		match _touches[event.index]:
			Role.STICK:
				_stick_at = event.position
				_update_stick()
			Role.LOOK:
				if Hologram.on():
					moved.x = -moved.x  # as the stick: the drag came in flipped back
				if Game.local_player:
					Game.local_player.look(moved * LOOK_SENSITIVITY)
		_pad.queue_redraw()


func _touch_down(index: int, at: Vector2) -> void:
	var role := _role_at(at)
	_touches[index] = role
	_last[index] = at
	_held[role] = true
	match role:
		Role.STICK:
			_stick_base = at
			_stick_at = at
			_update_stick()
		Role.LOOK:
			pass
		_:
			_send(BUTTONS[role][1], true)


func _touch_up(index: int) -> void:
	if not _touches.has(index):
		return
	var role: Role = _touches[index]
	_touches.erase(index)
	_last.erase(index)
	_held.erase(role)
	match role:
		Role.STICK:
			_stick_at = _stick_base
			_update_stick()
		Role.LOOK:
			pass
		_:
			_send(BUTTONS[role][1], false)


func _release_all() -> void:
	for index in _touches.keys():
		_touch_up(index)
	if _pad:
		_pad.queue_redraw()


## An action as an input event, so whatever reads it off events (the player's casting, spells and
## satchel, the menus) sees it as it sees a key; Input's own state follows it too.
func _send(action: StringName, pressed: bool) -> void:
	var event := InputEventAction.new()
	event.action = action
	event.pressed = pressed
	event.strength = 1.0 if pressed else 0.0
	Input.parse_input_event(event)


## Presses the move actions as far as the stick leans.
func _update_stick() -> void:
	var lean := (_stick_at - _stick_base) / _px(STICK_RADIUS)
	lean = lean.limit_length(1.0)
	if Hologram.on():
		lean.x = -lean.x  # the touch came in flipped back (Hologram); play stays mirrored
	_press(&"move_right", lean.x)
	_press(&"move_left", -lean.x)
	_press(&"move_back", lean.y)
	_press(&"move_forward", -lean.y)


func _press(action: StringName, strength: float) -> void:
	if strength > 0.05:
		Input.action_press(action, strength)
	else:
		Input.action_release(action)


func _role_at(at: Vector2) -> Role:
	for role in BUTTONS:
		if at.distance_to(_button_centre(BUTTONS[role])) < _px(BUTTONS[role][4]) * HIT_SLOP:
			return role
	if at.x < _size().x * STICK_SHARE and at.y > _size().y * 0.25:
		return Role.STICK
	return Role.LOOK


func _size() -> Vector2:
	return _pad.size


## Screen heights to pixels.
func _px(heights: float) -> float:
	return heights * _size().y


func _button_centre(button: Array) -> Vector2:
	var at: Vector2 = button[3]
	if button[2] == "tc":
		return Vector2(_size().x * 0.5 + _px(at.x), _px(at.y))
	return _size() - Vector2(_px(at.x), _px(at.y))


func _draw_pad() -> void:
	if not _was_playing:
		return
	var font := ThemeDB.fallback_font
	# The stick: where the thumb went down, or a hint of it at rest.
	var r := _px(STICK_RADIUS)
	var base := _stick_base if _held.has(Role.STICK) else Vector2(_px(0.24), _size().y - _px(0.24))
	var knob := _stick_at if _held.has(Role.STICK) else base
	knob = base + (knob - base).limit_length(r)
	_pad.draw_circle(base, r, Color(1, 1, 1, 0.08))
	_pad.draw_arc(base, r, 0, TAU, 48, Color(1, 1, 1, 0.35), 2.0, true)
	_pad.draw_circle(knob, r * 0.42, Color(1, 1, 1, 0.35 if _held.has(Role.STICK) else 0.2))

	for role in BUTTONS:
		var b: Array = BUTTONS[role]
		var c := _button_centre(b)
		var radius := _px(b[4])
		_pad.draw_circle(c, radius, Color(1, 1, 1, 0.3 if _held.has(role) else 0.1))
		_pad.draw_arc(c, radius, 0, TAU, 48, Color(1, 1, 1, 0.45), 2.0, true)
		var text: String = b[0]
		var fs := int(radius * 0.42)
		var w := font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x
		_pad.draw_string(font, c + Vector2(-w * 0.5, fs * 0.35), text, HORIZONTAL_ALIGNMENT_LEFT, -1, fs,
				Color(1, 1, 1, 0.85))
