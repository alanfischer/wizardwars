extends "res://godot/tests/test_base.gd"
## What a cast takes of a player's mana, in the game: a bot's, and one's own offline. And which spell a bot fights with.
##
## Scene-run only (needs autoloads): res://godot/tests/run_tests.tscn.

const BotBrain = preload("res://godot/bot/bot_brain.gd")


func _bot(held: Array[Weapon]) -> RemotePlayer:
	var p: RemotePlayer = load("res://godot/remote_player.tscn").instantiate()
	_root().add_child(p)
	_keep(p)
	p.peer_id = -7201
	p.weapons = held
	p.current_weapon_idx = 0
	p.mana = 100.0
	p.max_mana = 100.0
	return p


func _brain_of(bot: RemotePlayer) -> BotBrain:
	var brain: BotBrain = _keep(BotBrain.new())
	brain._bot = bot
	return brain


func test_a_bot_picks_a_spell_it_can_pay_for() -> void:
	var near := MissileWeapon.new()
	near.bot_range = 8.0
	near.mana_cost = 5.0
	var far := MissileWeapon.new()
	far.bot_range = 30.0
	far.mana_cost = 20.0
	var bot := _bot([FireStaffWeapon.new(), far, null, near] as Array[Weapon])
	var brain := _brain_of(bot)
	assert_eq([brain._choose_weapon(6.0), brain._choose_weapon(20.0), brain._choose_weapon(50.0)], [3, 1, 1], "the least range that will do, or the longest")
	bot.mana = 19.0
	assert_eq(brain._choose_weapon(20.0), 3, "the other, if that is all it has the mana for")
	bot.mana = 4.0
	assert_eq(brain._choose_weapon(20.0), 0, "and its staff with none")


func test_a_bot_pays_for_each_pulse() -> void:
	var bot := _bot([LevitateWeapon.new()] as Array[Weapon])
	var brain := _brain_of(bot)
	for i in 3:
		brain._fire_at(null)
	assert_almost_eq(bot.mana, 85.0, 0.001, "5 each")
	assert_eq(bot.casting.paid, false, "and it drinks nothing besides")


func test_a_bots_mana_is_not_shown_as_yours() -> void:
	var you: LocalPlayer = LocalPlayer.new()
	_keep(you)
	var before := Game.local_player
	Game.local_player = you
	you.mana = 60.0
	_bot([] as Array[Weapon])._spend_mana(10.0)
	Game.local_player = before
	assert_eq(you.mana, 60.0, "offline too, where every player's owner is here")


## What it holds once it is a bear costs nothing, but becoming one did.
func test_offline_a_bear_costs_what_it_does_online() -> void:
	var you: LocalPlayer = _keep(load("res://godot/local_player.tscn").instantiate())
	_root().add_child(you)
	you.element = GameConsts.Element.EARTH
	you.set_loadout(EarthWizard.new().weapons)
	you.mana = 100.0
	var spells := you.weapons.filter(func(w: Weapon) -> bool: return w is BearSpellWeapon)
	you.set_weapon(spells[0])
	assert_eq([you.shoot(null, false, 0.0), you.is_bear, you.mana], [FireControl.Shot.FIRED, true, 80.0], "20")
	you.set_weapon(you.weapons[1])
	assert_eq([you.shoot(null, false, 0.0), you.is_bear, you.mana], [FireControl.Shot.FIRED, false, 80.0], "and back is free")
