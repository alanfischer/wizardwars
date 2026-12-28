class_name MultiManager
extends "res://src/entities/relay_base.gd"
# multi_manager — point entity that fires a sequence of targets at timed delays.
# Entity keys that aren't standard properties become target_name → delay_time pairs.
# When triggered, fires each target after its specified delay.

const SF_THREAD := 1  # SF_MULTIMAN_THREAD: each trigger runs its own copy of the sequence

# Standard entity keys that are NOT target+time pairs
const RESERVED_KEYS := [
	"classname", "targetname", "origin", "angles", "angle",
	"spawnflags", "model", "target", "team_no", "playerclass",
]

# Additional reserved keys set by the game layer (e.g. TFC goal keys)
static var extra_reserved_keys: PackedStringArray = []

var _targets: Array[Dictionary] = []  # [{name: String, time: float, type: TriggerSystem.Type}], sorted by time


func _ready() -> void:
	super()
	brain.threaded = (parse_spawnflags(ent) & SF_THREAD) != 0

	# Parse target+time pairs from unrecognized keys
	for key in ent.keys():
		if key in RESERVED_KEYS or key in extra_reserved_keys:
			continue
		var time_val := float(ent[key])
		# Strip '#' suffix used for deduplication or type override.
		# Numeric suffix (e.g., "target#1") is just dedup. Named suffixes set fire type:
		#   "target#off" → fire with Type.OFF
		#   "target#on"  → fire with Type.ON
		var target_name: String = key
		var fire_type: TriggerSystem.Type = TriggerSystem.Type.TOGGLE
		var hash_idx: int = key.find("#")
		if hash_idx >= 0:
			var suffix = key.substr(hash_idx + 1)
			target_name = key.substr(0, hash_idx)
			match suffix:
				"off": fire_type = TriggerSystem.Type.OFF
				"on":  fire_type = TriggerSystem.Type.ON
		_targets.append({"name": target_name, "time": time_val, "type": fire_type})

	_targets.sort_custom(func(a: Dictionary, b: Dictionary) -> bool:
		return a["time"] < b["time"]
	)


# --- The brain's body (relay_brain_host.gd) ---

func outputs() -> int:
	return _targets.size()


func delay_of(output: int) -> float:
	return _targets[output]["time"]


func fire(output: int) -> void:
	TriggerSystem.fire(_targets[output]["name"], _activator, _targets[output]["type"])
