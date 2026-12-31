@abstract
extends RefCounted
## What comes of a shot: what the trigger (trigger.gd) hears from the casting (casting.gd).

enum Shot {
	FIRED,
	REFUSED,  ## nothing happened
	DENIED,   ## short of mana: a repeating hold ends until a fresh press
	WARNED,   ## a warning press (confirm-before-destroy): the next press goes straight through
}
