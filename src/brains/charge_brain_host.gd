extends RefCounted
## What a charged spell (charge_brain.gd) asks of its caster: SpotboltWeapon's and ChargeBehavior's in Godot, a wizard in the native
## builds (native/wizardwars/duel.h).

var body


## It was held too long: it goes off in their hand.
func backfire() -> void:
	body.backfire()
