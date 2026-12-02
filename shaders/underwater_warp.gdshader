shader_type canvas_item;

// GoldSrc's software renderer rippled the whole view underwater (r_waterwarp): every pixel
// displaced by sines of the other axis, drifting over time.

uniform sampler2D screen : hint_screen_texture, filter_linear;
uniform float strength = 0.004;

void fragment() {
	vec2 uv = SCREEN_UV;
	vec2 wobble = vec2(sin(uv.y * 19.0 + TIME * 1.9), cos(uv.x * 15.0 + TIME * 1.5)) * strength;
	// Pulled in by the amplitude so the edges never sample past the screen.
	uv = (uv - 0.5) * (1.0 - 2.0 * strength) + 0.5 + wobble;
	COLOR = vec4(texture(screen, uv).rgb, 1.0);
}
