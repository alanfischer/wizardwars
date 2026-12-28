extends "spawns_brain_host.gd"
## The map's spawn points: which are in use as a round begins, and which a wizard starts from. One copy for every
## build: Godot runs this (src/systems/spawn_system.gd), and the native builds its C++
## (native/wizardwars/spawns_gen.h, made by extern/lite-godot/tools/gdsub.py).


## TFC's game code started with only the home spawns in use, and nothing in a map says which those are: by its
## convention a base's have the lowest group_no of their team's, and the forward ones, for points taken, higher.
func begin() -> void:
	for i in range(count()):
		if not is_home(i):
			remove_group(group(i))


func is_home(spawn: int) -> bool:
	if side(spawn) == 0 or group(spawn) == 0:
		return true
	for i in range(count()):
		if side(i) == side(spawn) and group(i) != 0 and group(i) < group(spawn):
			return false
	return true


## One for a wizard of team, any of those in use but the last it gave the team, unless that is the only one; -1 if
## there is none. A map without the team's own has them for everyone.
func pick(team: int, last: int) -> int:
	var whose := team if many(team, -1) > 0 else 0
	var but := last if many(whose, -1) > 1 else -1
	var left := many(whose, but)
	if left == 0:
		return -1
	left = roll(left)
	for i in range(count()):
		if fits(i, whose, but):
			if left == 0:
				return i
			left -= 1
	return -1


func many(whose: int, but: int) -> int:
	var n := 0
	for i in range(count()):
		if fits(i, whose, but):
			n += 1
	return n


func fits(spawn: int, whose: int, but: int) -> bool:
	return spawn != but and side(spawn) == whose and active(spawn)
