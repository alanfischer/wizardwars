extends RefCounted
## What a volume that fires when walked into (touch_brain.gd) has its body do: TriggerMultiple in Godot, a
## trigger_multiple in the native builds (native/wizardwars/chains.h). The body finds who is inside.

var body


## Fires its target, set off by whoever the body asked about.
func fire() -> void:
	body.fire()
