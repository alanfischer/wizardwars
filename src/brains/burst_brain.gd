extends "burst_brain_host.gd"
## The spells that go off at once in one place: flame lick and updraft where the caster aims, force blast round the caster. One
## copy for every build: Godot runs this (src/weapons/flamelick_weapon.gd, updraft_weapon.gd, forceblast_weapon.gd), and the
## native builds its C++ (native/wizardwars/burst_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

enum Kind { FLAME, UPDRAFT, FORCE }

const REACH := 205.0  # 8192 GS * 0.025
const RADIUS := 3.2  # 128 GS * 0.025

const FLAME_DAMAGE := 15.0
const FLAME_COOLDOWN := 0.5
const FLAME_MANA := 5.0

const UPDRAFT_DAMAGE := 5.0
const UPDRAFT_SPEED := 20.0  # 800 GS * 0.025
const UPDRAFT_COOLDOWN := 0.8
const UPDRAFT_MANA := 5.0

const FORCE_DAMAGE := 5.0
const FORCE_RADIUS := 12.8
const FORCE_SPEED := 50.0
const FORCE_KICK := 6.0
const FORCE_COOLDOWN := 1.5
const FORCE_MANA := 5.0


func cast(kind: Kind) -> void:
	match kind:
		Kind.FLAME:
			land(REACH)
			hurt_near(FLAME_DAMAGE, RADIUS)
		Kind.UPDRAFT:
			land(REACH)
			hurt_near(UPDRAFT_DAMAGE, RADIUS)
			lift(UPDRAFT_SPEED, RADIUS)
		Kind.FORCE:
			kick(FORCE_KICK)
			blow(FORCE_SPEED, FORCE_RADIUS, FORCE_DAMAGE)
