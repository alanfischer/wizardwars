extends Node
## Game controllers, on the desktop and in the browser alike: Godot reads the browser's Gamepad API
## into the same joypad events, so one layout serves both. Standard (Xbox-style) layout:
##
##     Left stick   move                  Right stick  look
##     RT (ZR)      cast                  LT (ZL)      last spell
##     A            jump                  B            duck
##     X            use                   Y            satchel (hold, then let go to throw)
##     LB / RB      previous / next spell L3           walk slowly
##     D-pad up     second mode           D-pad down   call for help
##     D-pad left   team menu             D-pad right  class menu
##     Back         scoreboard            Start        pause menu
##
## The buttons are bound in project.godot's [input] beside the keys, so the player reads a trigger
## as it reads a mouse button. KeyBindings rebinds keys only and keeps these whatever a key is moved
## to. This node does what bindings cannot:
##  - turns the view with the right stick, every frame, since a stick held over is a speed and not
##    an event (look_left/right/up/down, which no key is bound to);
##  - remembers whether a controller was the last thing used (`active`), so a pad can cast without
##    the mouse captured, which in a browser needs a click, and the touch controls stand aside;
##  - gives the menu that is up a focused button while a controller is in use, so the d-pad and A
##    work it: whatever the menu's pad_focus() names, or its first button. B and Start back out.
##
## No class_name: autoloaded as Gamepad (README, "class_name and preload").

## Radians a second the view turns with the stick all the way over: across, then up and down.
const LOOK_SPEED := Vector2(3.6, 2.4)
## The stick's lean is raised to this power before it turns the view: slow and fine near the
## middle for aiming, quick at the edge for turning round.
const LOOK_CURVE := 2.0
## How far a stick or trigger has to move before it counts as picking the controller up.
const WAKE := 0.5
## A mouse nudged by less than this many pixels has not been picked up.
const MOUSE_WAKE := 4.0

## Pads Godot has no layout for, measured button by button. The PowerA Switch pad over Bluetooth
## (on the Mac, with Apple's controller framework off; see export_presets.cfg) is a bare joystick
## whose raw numbers put L on Back and ZL on Start.
const MAPPINGS: PackedStringArray = [
	"0300b0124c6963332050726f20436f00,Lic3 Pro Controller,a:b0,b:b1,x:b2,y:b3,"
	+ "leftshoulder:b4,rightshoulder:b5,lefttrigger:b6,righttrigger:b7,back:b8,start:b9,"
	+ "leftstick:b10,rightstick:b11,guide:b12,misc1:b13,"
	+ "dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,leftx:a0,lefty:a1,rightx:a2,righty:a3,",
]

## Whether a controller was used last, rather than the keyboard, mouse or a touch.
var active := false

## `?paddebug` on the web page's address: what the browser reports and what reaches the game, live.
var _debug: Label = null
var _debug_events: PackedStringArray = []


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	for mapping in MAPPINGS:
		Input.add_joy_mapping(mapping, true)
	# Godot's own menu actions move with the d-pad and the left stick but press and back out with
	# keys alone. A presses a button, and B backs out of a menu, as on any console; Start opens
	# the pause menu as Escape does. In a match B ducks, and LobbyUI and LocalPlayer keep it from
	# pausing and from letting the mouse go.
	_add_button(&"ui_accept", JOY_BUTTON_A)
	_add_button(&"ui_cancel", JOY_BUTTON_B)
	_add_button(&"ui_cancel", JOY_BUTTON_START)
	if OS.has_feature("web") and JavaScriptBridge.eval("location.search.includes('paddebug')", true):
		_start_debug()


func _add_button(action: StringName, button: JoyButton) -> void:
	var event := InputEventJoypadButton.new()
	event.button_index = button
	InputMap.action_add_event(action, event)


func _input(event: InputEvent) -> void:
	if _debug and (event is InputEventJoypadButton
			or (event is InputEventJoypadMotion and absf(event.axis_value) > WAKE)):
		_debug_events.append("dev%d %s" % [event.device, event.as_text().get_slice(" (", 0)])
		_debug_events = _debug_events.slice(-6)
	if event is InputEventJoypadButton \
			or (event is InputEventJoypadMotion and absf(event.axis_value) > WAKE):
		active = true
		# Before the menus see this press, so that picking the controller up over a menu gives it
		# a focused button. A acts on it at once; a direction only shows where the focus is, as
		# on a console, rather than moving it off the button it has just landed on.
		if not XRManager.is_vr:
			var menu := _top_menu()
			if menu and _focus_menu(menu) and not event.is_action(&"ui_accept"):
				get_viewport().set_input_as_handled()
	elif event is InputEventKey or event is InputEventMouseButton or event is InputEventScreenTouch \
			or (event is InputEventMouseMotion and event.relative.length() > MOUSE_WAKE):
		active = false


## True while the controller is playing: in use, in a match, with no menu up. The player casts on
## this where it would otherwise need the mouse captured.
func playing() -> bool:
	return active and not XRManager.is_vr and Game.local_player != null \
			and _top_menu() == null


func _process(delta: float) -> void:
	if not active or XRManager.is_vr:
		return
	var menu := _top_menu()
	if menu:
		_focus_menu(menu)
		return
	if Game.local_player == null:
		return
	var stick := Input.get_vector(&"look_left", &"look_right", &"look_up", &"look_down")
	if Hologram.on():
		stick.x = -stick.x
	if stick != Vector2.ZERO:
		var lean := pow(stick.length(), LOOK_CURVE - 1.0)
		Game.local_player.look(stick * lean * LOOK_SPEED * delta)


## The menu that is up and in front, of those that join TouchControls.MENU_GROUP, or null.
func _top_menu() -> Node:
	var top: Node = null
	var top_layer := -(1 << 30)
	for node in get_tree().get_nodes_in_group(TouchControls.MENU_GROUP):
		var shown := false
		var layer := 0
		if node is CanvasLayer:
			shown = (node as CanvasLayer).visible
			layer = (node as CanvasLayer).layer
		elif node is CanvasItem:
			shown = (node as CanvasItem).is_visible_in_tree()
			var canvas := (node as CanvasItem).get_canvas_layer_node()
			layer = canvas.layer if canvas else 0
		if shown and layer > top_layer:
			top = node
			top_layer = layer
	return top


## Hands the menu focus when nothing visible has it: a menu that has just opened, or one whose
## focused button has gone (team select rebuilds its buttons between team and class).
## Returns whether it moved the focus.
func _focus_menu(menu: Node) -> bool:
	var focused := get_viewport().gui_get_focus_owner()
	if focused and focused.is_visible_in_tree():
		return false
	var target: Control = menu.call(&"pad_focus") if menu.has_method(&"pad_focus") else null
	if target == null or not target.is_visible_in_tree():
		target = first_focusable(menu)
	if target == null:
		return false
	target.grab_focus()
	return true


## The first control under `node` that can be focused and pressed, in tree order, or null.
func first_focusable(node: Node) -> Control:
	for child in node.get_children():
		var control := child as Control
		if control and not control.is_visible_in_tree():
			continue
		if control and control.focus_mode == Control.FOCUS_ALL \
				and not (control is BaseButton and (control as BaseButton).disabled):
			return control
		var inner := first_focusable(child)
		if inner:
			return inner
	return null


func _start_debug() -> void:
	var layer := CanvasLayer.new()
	layer.layer = 128
	add_child(layer)
	_debug = Label.new()
	_debug.position = Vector2(8, 40)
	_debug.add_theme_font_size_override(&"font_size", 13)
	_debug.add_theme_color_override(&"font_outline_color", Color.BLACK)
	_debug.add_theme_constant_override(&"outline_size", 4)
	_debug.mouse_filter = Control.MOUSE_FILTER_IGNORE
	layer.add_child(_debug)
	var timer := Timer.new()
	timer.wait_time = 0.25
	timer.autostart = true
	timer.timeout.connect(_update_debug)
	add_child(timer)


func _update_debug() -> void:
	var browser := str(JavaScriptBridge.eval("""
		Array.from(navigator.getGamepads ? navigator.getGamepads() : []).map((p, i) => !p ? i + ': -' :
			i + ': ' + p.id + ' [' + p.mapping + '] b' + p.buttons.length + ' a' + p.axes.length
			+ ' down:' + p.buttons.map((b, j) => b.pressed ? j : -1).filter(j => j >= 0)
			+ ' axes:' + p.axes.map(v => v.toFixed(1))).join('\\n') || 'none'""", true))
	var lines := PackedStringArray(["browser: " + browser, "game:"])
	for device in Input.get_connected_joypads():
		lines.append("  %d: %s guid=%s known=%s" % [device, Input.get_joy_name(device),
				Input.get_joy_guid(device), Input.is_joy_known(device)])
	lines.append("active=%s touch=%s playing=%s" % [active, TouchControls.active, playing()])
	lines.append_array(_debug_events)
	_debug.text = "\n".join(lines)
