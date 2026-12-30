extends "homing_brain_host.gd"
## How what seeks someone finds them and turns to them. It keeps to the one it found till they are dead or gone. One copy for
## every build: Godot runs this (src/behaviors/homing_behavior.gd), and the native builds its C++
## (native/wizardwars/homing_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres, seconds and degrees.

var sees := 12.5  # this far
var turns := 360.0  # degrees a second
var looks_every := 0.1  # seconds from one look for someone to the next
var hunting := false
var look_wait := 0.0


func steer(dt: float) -> void:
	look_wait -= dt
	if hunting and not prey_lives():
		hunting = false
	if hunting:
		turn(turns, dt)
	elif look_wait <= 0.0:
		look_wait = looks_every
		if find(sees):
			hunting = true
			found()  # it turns from the next tick on, not this one
