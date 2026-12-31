@abstract
extends RigidBody3D
## The geomancer's rolling stone: it falls, bounces and rolls, and hurts a foe by how fast it is as it hits them. Metres and
## seconds.

const COOLDOWN := 1.0
const MANA := 5.0
const SPEED := 17.5  # 700 GS * 0.025, as it is thrown
const GRAVITY := 20.0
const GIRTH := 0.2  # its radius
const BOUNCE := 0.75  # of its speed into what it hits, back off it
const DAMAGE := 80.0  # at the speed it is thrown at, and less by as much as it is slower
const LEAST_BOUNCE := 2.1875  # an eighth of that: slower, it isn't heard
const LIFETIME := 2.0
const FADE := 0.6  # and then it fades

var flying := true
var fading := false
var age := 0.0


func think(dt: float) -> void:
	if not flying:
		return
	age += dt
	if fading:
		if age >= LIFETIME + FADE:
			end()
	elif age >= LIFETIME:
		fading = true
		show_fading(FADE)


## It has come up against something, at impact: a foe, or anything else.
func knock(impact: float, foe: bool) -> void:
	if not flying:
		return
	if impact > LEAST_BOUNCE:
		show_bounce()
	if foe:
		smash(DAMAGE, impact, SPEED)
		end()


func end() -> void:
	flying = false
	gone()


# --- Each build's own ---

@abstract func show_bounce() -> void

## Whom it hit, hurt: whole at full speed, and at impact its share of that.
@abstract func smash(whole: float, impact: float, full: float) -> void

## It fades, for so long.
@abstract func show_fading(seconds: float) -> void

@abstract func gone() -> void
