extends CanvasLayer
## Hologram: the whole screen mirrored left to right, from the menu's Hologram button. The world,
## the HUD, the menus and their text, and the popups too: this layer sits over the embedded
## windows (Viewport's SUBWINDOW_CANVAS_LAYER, 1024) and redraws the finished screen flipped.
##
## Pointer positions are flipped back as the window hands them over, before any control, popup or
## touch control reads them, so a click or a tap lands on the button drawn under it. Play is left
## mirrored on purpose: the mouse, keys and sticks steer as they always do, so pushing right goes
## left on the screen. TouchControls un-flips its stick and its look drag to match.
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
	elif event is InputEventScreenTouch:
		var touch := event as InputEventScreenTouch
		touch.position.x = width - touch.position.x
	elif event is InputEventScreenDrag:
		var drag := event as InputEventScreenDrag
		drag.position.x = width - drag.position.x
		drag.relative.x = -drag.relative.x
		drag.screen_relative.x = -drag.screen_relative.x
