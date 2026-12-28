extends "relay_brain_host.gd"
## A multi_manager, trigger_relay or trigger_auto: when it passes a trigger on, and when it takes another. One copy
## for every build: Godot runs this (src/entities/multi_manager.gd, trigger_relay.gd), and the native builds its C++
## (native/wizardwars/relay_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.

var threaded := false  # each trigger runs its own copy of the sequence: a relay's, or by SF_MULTIMAN_THREAD
var running := false


## CMultiManager::ManagerUse clears its Use until the last target has fired, so a manager without the thread flag
## ignores triggers while its sequence is still running.
func set_off() -> void:
	if running:
		return
	running = not threaded
	var many := outputs()
	for i in range(many):
		if delay_of(i) > 0.0:
			fire_later(i, delay_of(i))
		else:
			fire(i)
	if many == 0 or delay_of(many - 1) <= 0.0:
		running = false


## The time of one of them has come. It takes no trigger till the last has fired, that one's own included.
func due(output: int) -> void:
	fire(output)
	if output == outputs() - 1:
		running = false
