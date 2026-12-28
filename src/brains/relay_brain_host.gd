extends RefCounted
## What passes a trigger on (relay_brain.gd) asks of its body and has it do: MultiManager and TriggerRelay in
## Godot, a relay in the native builds (native/wizardwars/chains.h). What it fires goes by a number, from 0, the
## soonest first.

var body


## How many it fires.
func outputs() -> int:
	return body.outputs()


## How long after it is triggered it fires that one.
func delay_of(output: int) -> float:
	return body.delay_of(output)


## Fires it now.
func fire(output: int) -> void:
	body.fire(output)


## Has due(output) called once that long has gone by.
func fire_later(output: int, seconds: float) -> void:
	body.fire_later(output, seconds)
