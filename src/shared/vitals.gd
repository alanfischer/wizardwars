@abstract
extends RefCounted
## The health of whatever can be felled and is no player: a plant, a beast, a thing. It may mend itself, so much every so often.
## Seconds.

const BURSTS_OVER := 30.0  # a killing blow harder than this leaves no body (CBaseEntity::TakeDamage's gib rule)

var health := 100.0
var max_health := 100.0
var is_dead := false
var regen_amount := 0.0  ## each time; 0 for what doesn't mend
var regen_interval := 1.0
## How big the last blow was. What it is for is the death that reads it: a dragon comes apart over GameConsts.GIB_DAMAGE and leaves a
## body under it. A kill() that isn't an injury CLEARS it: a body that took a hit and was later put down some other way must not read
## that old hit as the one that killed it.
var last_damage := 0.0
var regen_wait := 0.0


func begin(whole: float) -> void:
	health = whole
	max_health = whole
	is_dead = false
	last_damage = 0.0
	regen_wait = 0.0


func hurt(amount: float) -> void:
	if is_dead:
		return
	health -= amount
	last_damage = amount
	if health <= 0.0:
		fell()


func mend(amount: float) -> void:
	if health >= max_health:
		return
	health += amount
	if health > max_health:
		health = max_health


func think(dt: float) -> void:
	if is_dead or regen_amount <= 0.0:
		return
	regen_wait -= dt
	if regen_wait <= 0.0:
		regen_wait = regen_interval
		mend(regen_amount)


func fell() -> void:
	if is_dead:
		return
	is_dead = true
	felled()


# --- Each build's own ---

## Its health is gone: once.
@abstract func felled() -> void
