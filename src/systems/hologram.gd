extends CanvasLayer
## Hologram: the whole screen mirrored left to right, from the menu's Hologram button. The world,
## the HUD, the menus and their text, and the popups too: this layer sits over the embedded
## windows (Viewport's SUBWINDOW_CANVAS_LAYER, 1024) and redraws the finished screen flipped.
##
## Pointer input is flipped back as the window hands it over, before any control, popup or touch
## control reads it, so a click lands on the button drawn under it. Relative mouse motion is
## flipped too, so the view turns the way the hand moves; the keys and sticks that strafe and look
## are swapped where they are read (LocalPlayer, Gamepad, TouchControls' stick) by on().
##
## No class_name: autoloaded as Hologram (README, "class_name and preload").

const LAYER := 1025

var _rect: ColorRect


func _ready() -> void:
	layer = LAYER
	process_mode = Node.PROCESS_MODE_ALWAYS
	_rect = ColorRect.new()
	_rect.set_anchors_preset(Control.PRESET_FULL_RECT)
	_rect.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var shader := Shader.new()
	shader.code = """shader_type canvas_item;
uniform sampler2D screen : hint_screen_texture, filter_linear;
void fragment() {
	COLOR = textureLod(screen, vec2(1.0 - SCREEN_UV.x, SCREEN_UV.y), 0.0);
}
"""
	var material := ShaderMaterial.new()
	material.shader = shader
	_rect.material = material
	add_child(_rect)
	visible = false
	get_tree().root.window_input.connect(_mirror_input)


## Whether the screen is mirrored.
func on() -> bool:
	return visible


func set_on(enabled: bool) -> void:
	visible = enabled and not XRManager.is_vr


## The window's event, changed in place before the viewport pushes it on.
func _mirror_input(event: InputEvent) -> void:
	if not visible:
		return
	var width := float(get_tree().root.size.x)
	if event is InputEventMouse:
		var mouse := event as InputEventMouse
		mouse.position.x = width - mouse.position.x
		mouse.global_position.x = width - mouse.global_position.x
		if event is InputEventMouseMotion:
			var motion := event as InputEventMouseMotion
			motion.relative.x = -motion.relative.x
			motion.screen_relative.x = -motion.screen_relative.x
			motion.velocity.x = -motion.velocity.x
			motion.screen_velocity.x = -motion.screen_velocity.x
	elif event is InputEventScreenTouch:
		var touch := event as InputEventScreenTouch
		touch.position.x = width - touch.position.x
	elif event is InputEventScreenDrag:
		var drag := event as InputEventScreenDrag
		drag.position.x = width - drag.position.x
		drag.relative.x = -drag.relative.x
		drag.screen_relative.x = -drag.screen_relative.x
		drag.velocity.x = -drag.velocity.x
		drag.screen_velocity.x = -drag.screen_velocity.x
