class_name PotatoC
# PotatoC, the maps' scripting language. What its text means is src/brains/potatoc_brain.gd's, which the native
# builds share; this is its body: the variables, and the way to the functions a script can call.

const Brain = preload("res://src/brains/potatoc_brain.gd")
const FIRST_GLOBAL := 1000  # variables' numbers: from 0 a run's own, from here the globals

static var global_vars: Dictionary = {}

## Called with a function's name and its two arguments, as strings ("" for one not given); gives an int.
var function_handler: Callable
var _brain := Brain.new()  # its body is this for as long as it is at work: for good, neither would ever be freed
var _code: PackedByteArray
var _own_names: Array[String] = []  # this run's variables
var _own_values: Array[int] = []
var _global_names: Array[String] = []  # those it has met, by number


static func parse_globals(globals: String) -> void:
	for part in globals.split(";", false):
		var name := part.strip_edges()
		if not name.is_empty() and not global_vars.has(name):
			global_vars[name] = 0


func parse_code(code: String) -> void:
	_code = code.to_utf8_buffer()
	_brain.text.clear()
	_brain.body = self
	_brain.clean()
	_brain.body = null


## A script can set itself off: each run has its own variables.
func execute() -> int:
	var names := _own_names
	var values := _own_values
	var body: PotatoC = _brain.body
	_own_names = []
	_own_values = []
	_brain.body = self
	var it := _brain.run()
	_brain.body = body
	_own_names = names
	_own_values = values
	return it


# --- The brain's body (potatoc_brain_host.gd) ---

func raw(at: int) -> int:
	return _code[at]


func raw_length() -> int:
	return _code.size()


func own(at: int, end: int) -> int:
	return _own_names.find(_piece(at, end))


func global(at: int, end: int) -> int:
	var name := _piece(at, end)
	if not global_vars.has(name):
		return -1
	if not _global_names.has(name):
		_global_names.append(name)
	return FIRST_GLOBAL + _global_names.find(name)


func add_own(at: int, end: int) -> int:
	_own_names.append(_piece(at, end))
	_own_values.append(0)
	return _own_names.size() - 1


func read(variable: int) -> int:
	return _own_values[variable] if variable < FIRST_GLOBAL else global_vars[_global_names[variable - FIRST_GLOBAL]]


func write(variable: int, value: int) -> void:
	if variable < FIRST_GLOBAL:
		_own_values[variable] = value
	else:
		global_vars[_global_names[variable - FIRST_GLOBAL]] = value


func quotient(a: int, b: int) -> int:
	@warning_ignore("integer_division")
	return a / b


func run_function(at: int, end: int, text_1: int, end_1: int, number_1: int, text_2: int, end_2: int, number_2: int) -> int:
	if not function_handler.is_valid():
		return 0
	return function_handler.call(_piece(at, end), str(number_1) if text_1 < 0 else _piece(text_1, end_1),
			str(number_2) if text_2 < 0 else _piece(text_2, end_2))


func _piece(at: int, end: int) -> String:
	return _brain.text.slice(at, end).get_string_from_utf8()
