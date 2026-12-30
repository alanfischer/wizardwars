extends "rite_brain_host.gd"
## The spells about a death: the sanomancer's Sacrifice, their own, and the necromancer's Grimfeast, on a body. One copy for every
## build: Godot runs this (src/weapons/sacrifice_weapon.gd, grimfeast_weapon.gd), and the native builds its C++
## (native/wizardwars/rite_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

enum Kind { SACRIFICE, GRIMFEAST }

const SACRIFICE_COOLDOWN := 5.0
const SACRIFICE_MANA := 10.0
const SACRIFICE_RADIUS := 3.0
const SACRIFICE_HEALS := 300.0

const GRIMFEAST_COOLDOWN := 3.0
const GRIMFEAST_MANA := 25.0
const GRIMFEAST_RADIUS := 2.0

const BURSTS_OVER := 30.0  # a killing blow harder than this leaves no body (CBaseEntity::TakeDamage's gib rule)


func cast(kind: Kind) -> void:
	match kind:
		Kind.SACRIFICE:
			# Each foe near is healed past their most, which cures what ails them too, blinded, and left with half.
			show_ring()
			for i in range(foes_near(SACRIFICE_RADIUS)):
				bless(i, SACRIFICE_HEALS)
				blind(i)
				wound(i, life_of(i) / 2)
			perish()
		Kind.GRIMFEAST:
			if eat(GRIMFEAST_RADIUS):
				feast()
