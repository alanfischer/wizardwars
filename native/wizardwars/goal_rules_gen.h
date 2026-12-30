// Made by lite-godot's tools/gdsub.py from src/shared/goal_rules.gd, whose host is src/entities/entity_base.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// What a goal asks for before it is set off, and what it does to the map's other goals, the scores and the wizards when it is:
// Team Fortress's rules (TFComponent::checkActivation, processGoals), which its maps are written in. Goals, their groups and
// spawn points go by the map's numbers, 0 for none.
#pragma once
#include <stdint.h>

namespace goal_rules {

constexpr int32_t GA_PLAYER_TOUCH = 1; // TFGA_TOUCH — activated by a player touch
constexpr int32_t GA_DETPACK_EXPLOSION = 2; // TFGA_EXPLOSION — activated by a detpack/fissure blast in range
constexpr int32_t GA_DROP_ON_DEATH = 4;
constexpr int32_t GA_RETURN_ON_DEATH_DROP = 8;
constexpr int32_t GA_RETURN_IF_REMOVE_BY_GOAL = 16;
constexpr int32_t GA_RETURN_AFTER_PAUSE_REMOVE = 32;
constexpr int32_t GA_IF_AP_FAILS_CRITERIA = 64;
constexpr int32_t GA_REMOVE_AFTER_PAUSE = 128;
constexpr int32_t GA_KEEP_ITEM_WHEN_PLAYER_DIES = 256;
constexpr int32_t GA_GLOWS_WHEN_NOT_CARRIED = 512;
constexpr int32_t GA_PLAYER_KEEPS_EFFECTS = 1024;
constexpr int32_t GA_DROP_MODEL_ON_SPAWN = 2048;
constexpr int32_t GA_IS_DROPPABLE = 4096;
constexpr int32_t GA_IS_SOLID = 8192;
constexpr int32_t GE_AP = 1; // affect activating player
constexpr int32_t GE_AP_TEAM = 2; // affect AP's teammates
constexpr int32_t GE_AP_NONTEAM = 4; // affect AP's opposing team
constexpr int32_t GE_NONAP = 8; // affect everyone except AP
constexpr int32_t GE_EVERYONE = 16; // affect all players
constexpr int32_t GE_SAME_ENVIRONMENT = 32; // affect all in the goal's environment (water vs air)
constexpr int32_t GE_CHECK_APA_INDIVIDUALLY = 64;
constexpr int32_t GR_REMOVE_IMMEDIATELY = 1; // TFCGOAL_RESULT_SINGLE — RemoveGoal() after firing
constexpr int32_t GR_ENDGAME = 4; // ends the match (no match-end path yet)
constexpr int32_t GR_RESET_SPY = 16; // clears an Ice wizard's disguise (no disguise system yet)
constexpr int32_t GR_FORCE_RESPAWN_NO_DIE = 32;
constexpr int32_t GR_DESTROY_PLANTS = 64; // kills every thornbush/beanstalk in the world
constexpr int32_t GR_ITEM_GLOWS = 512; // defined in the original but never read there either
constexpr int32_t INACTIVE = 0;
constexpr int32_t ACTIVE = 1;
constexpr int32_t REMOVED = 2;
constexpr int32_t ACTIVATE = 0;
constexpr int32_t INACTIVATE = 1;
constexpr int32_t REMOVE = 2;
constexpr int32_t RESTORE = 3;
constexpr int32_t NOTHING = -1;
constexpr int32_t FOR_WHOEVER = 0; // set it off
constexpr int32_t FOR_THEIR_TEAM = 1;
constexpr int32_t FOR_OWNERS = 2;
constexpr int32_t FOR_OTHERS = 3;
constexpr int32_t FOR_ALL = 4;

template <typename Host> struct GoalRules : Host {
	using real = typename Host::real;
	using Host::Host;

	bool reversed = false; // it is set off by whoever doesn't meet it
	int32_t item_is_needed = 0;
	int32_t item_from_group = 0;
	int32_t item_from_not_group = 0;
	int32_t item_has_moved = 0;
	int32_t item_not_has_moved = 0;
	int32_t goal_is_active = 0;
	int32_t goal_is_inactive = 0;
	int32_t goal_is_removed = 0;
	int32_t group_is_active = 0;
	int32_t group_is_inactive = 0;
	int32_t group_is_removed = 0;
	int32_t else_goal = 0; // set off instead when it isn't met
	int32_t goal_to_activate = 0;
	int32_t goal_to_inactivate = 0;
	int32_t goal_to_remove = 0;
	int32_t goal_to_restore = 0;
	int32_t group_to_activate = 0;
	int32_t group_to_inactivate = 0;
	int32_t group_to_remove = 0;
	int32_t group_to_restore = 0;
	int32_t item_to_give = 0;
	int32_t item_to_remove = 0;
	int32_t item_to_return = 0;
	int32_t item_group_to_remove = 0;
	int32_t spawn_to_remove = 0;
	int32_t spawn_to_restore = 0;
	int32_t spawn_group_to_remove = 0;
	int32_t spawn_group_to_restore = 0;
	int32_t all_active = 0; // with all of this group active,
	int32_t all_active_goal = 0; // this one is set off
	int32_t all_carried = 0;
	int32_t all_carried_goal = 0;
	int32_t goal_on_return = 0; // a carried one's, when it is home again
	bool single = false; // it is gone once it has been set off
	int32_t points_1 = 0;
	int32_t points_2 = 0;
	int32_t points_3 = 0;
	int32_t points_4 = 0;
	int32_t points_own = 0; // to the team of whoever set it off
	bool to_team = false;
	bool to_others = false;
	bool to_rest = false;
	bool to_everyone = false;
	int32_t owned_by = 0;
	int32_t team_no = 0; // whom it is for; 0, anyone

	// Whether it is for a wizard of side.
	bool is_for(int32_t side) {
		return team_no == 0 || side == team_no;
	}

	// Whether whoever is setting it off can. If they can't, its else_goal is.
	bool met() {
		if (would_be_met()) {
			return true;
		}
		if (else_goal != 0) {
			this->do_goal(else_goal, ACTIVATE);
		}
		return false;
	}

	bool would_be_met() {
		if (reversed) {
			return !meets();
		}
		return meets();
	}

	bool meets() {
		if (this->anyone() && !is_for(this->by_side())) {
			return false;
		}
		if (goal_is_active != 0 && this->state_of(goal_is_active) != ACTIVE) {
			return false;
		}
		if (goal_is_inactive != 0 && this->state_of(goal_is_inactive) != INACTIVE) {
			return false;
		}
		if (goal_is_removed != 0 && this->state_of(goal_is_removed) != REMOVED) {
			return false;
		}
		if (group_is_active != 0 && !this->all_are(group_is_active, ACTIVE)) {
			return false;
		}
		if (group_is_inactive != 0 && !this->all_are(group_is_inactive, INACTIVE)) {
			return false;
		}
		if (group_is_removed != 0 && !this->all_are(group_is_removed, REMOVED)) {
			return false;
		}
		if (item_is_needed != 0 && !this->carries(item_is_needed)) {
			return false;
		}
		if (item_from_group != 0 && !this->carries_any(item_from_group)) {
			// cz2: also met if what it gives is itself of the group
			if (item_to_give == 0 || !this->in_group(item_to_give, item_from_group)) {
				return false;
			}
		}
		if (item_from_not_group != 0 && this->carries_any(item_from_not_group)) {
			return false;
		}
		if (item_has_moved != 0 && !this->is_away(item_has_moved)) {
			return false;
		}
		if (item_not_has_moved != 0 && !this->is_home(item_not_has_moved)) {
			return false;
		}
		return true;
	}

	// All that it does, in Team Fortress's order.
	void work() {
		goal_op(goal_to_activate, ACTIVATE);
		goal_op(goal_to_inactivate, INACTIVATE);
		goal_op(goal_to_remove, REMOVE);
		goal_op(goal_to_restore, RESTORE);
		group_op(group_to_activate, ACTIVATE);
		group_op(group_to_inactivate, INACTIVATE);
		group_op(group_to_remove, REMOVE);
		group_op(group_to_restore, RESTORE);
		if (item_to_give != 0) {
			this->do_item(item_to_give, ACTIVATE);
		}
		if (item_to_remove != 0) {
			this->do_item(item_to_remove, REMOVE);
		}
		if (item_to_return != 0) {
			this->send_home(item_to_return);
		}
		if (item_group_to_remove != 0) {
			this->remove_items(item_group_to_remove);
		}
		if (spawn_to_remove != 0) {
			this->set_spawn(spawn_to_remove, false);
		}
		if (spawn_to_restore != 0) {
			this->set_spawn(spawn_to_restore, true);
		}
		if (spawn_group_to_remove != 0) {
			this->set_spawn_group(spawn_group_to_remove, false);
		}
		if (spawn_group_to_restore != 0) {
			this->set_spawn_group(spawn_group_to_restore, true);
		}
		score();
		this->affect();
		this->fire_target();
		if (all_active != 0 && all_active_goal != 0 && this->all_are(all_active, ACTIVE)) {
			this->do_goal(all_active_goal, ACTIVATE);
		}
		if (all_carried != 0 && all_carried_goal != 0 && this->all_are_carried(all_carried)) {
			this->do_goal(all_carried_goal, ACTIVATE);
		}
		if (single) {
			this->remove_self();
		}
	}

	void goal_op(int32_t goal, int32_t op) {
		if (goal != 0) {
			this->do_goal(goal, op);
		}
	}

	void group_op(int32_t group, int32_t op) {
		if (group != 0) {
			this->do_group(group, op);
		}
	}

	void score() {
		if (points_1 != 0) {
			this->add_score(1, points_1);
		}
		if (points_2 != 0) {
			this->add_score(2, points_2);
		}
		if (points_3 != 0) {
			this->add_score(3, points_3);
		}
		if (points_4 != 0) {
			this->add_score(4, points_4);
		}
		if (points_own != 0 && this->by_side() > 0) {
			this->add_score(this->by_side(), points_own);
		}
	}

	// A carried one is home: the goal the map sets off then, whether or not it was there to be.
	void home_again() {
		if (goal_on_return != 0) {
			if (this->state_of(goal_on_return) == REMOVED) {
				this->do_goal(goal_on_return, RESTORE);
			}
			this->do_goal(goal_on_return, ACTIVATE);
		}
	}

	// Whether it touches a wizard of side besides whoever set it off, of side its_side. by: they are who did.
	bool touches(bool by, int32_t side, int32_t its_side) {
		if (to_everyone) {
			return true;
		}
		if (to_team && side == its_side && !by) {
			return true;
		}
		if (to_others && side != its_side && side > 0) {
			return true;
		}
		return to_rest && !by;
	}

	// Which of its words, those it has, a wizard of side is told: the most particular. by, its_side: as touches().
	int32_t words_for(bool by, int32_t side, int32_t its_side, bool whoever, bool their_team, bool owners, bool others, bool all) {
		if (by && whoever) {
			return FOR_WHOEVER;
		}
		if (side == its_side && their_team) {
			return FOR_THEIR_TEAM;
		}
		if (side == owned_by && owned_by > 0 && owners) {
			return FOR_OWNERS;
		}
		if (side != its_side && others) {
			return FOR_OTHERS;
		}
		if (all) {
			return FOR_ALL;
		}
		return NOTHING;
	}
};

// The host: what the script asks for and doesn't define, each handed on to the body's
// of the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool anyone() { return body->anyone(); }
	int32_t by_side() { return body->by_side(); }
	int32_t state_of(int32_t goal) { return body->state_of(goal); }
	bool all_are(int32_t group, int32_t state) { return body->all_are(group, state); }
	bool all_are_carried(int32_t group) { return body->all_are_carried(group); }
	bool carries(int32_t item) { return body->carries(item); }
	bool carries_any(int32_t group) { return body->carries_any(group); }
	bool in_group(int32_t goal, int32_t group) { return body->in_group(goal, group); }
	bool is_away(int32_t item) { return body->is_away(item); }
	bool is_home(int32_t item) { return body->is_home(item); }
	void do_goal(int32_t goal, int32_t op) { body->do_goal(goal, op); }
	void do_group(int32_t group, int32_t op) { body->do_group(group, op); }
	void do_item(int32_t item, int32_t op) { body->do_item(item, op); }
	void send_home(int32_t item) { body->send_home(item); }
	void remove_items(int32_t group) { body->remove_items(group); }
	void set_spawn(int32_t spawn, bool on) { body->set_spawn(spawn, on); }
	void set_spawn_group(int32_t group, bool on) { body->set_spawn_group(group, on); }
	void add_score(int32_t team, int32_t points) { body->add_score(team, points); }
	void affect() { body->affect(); }
	void fire_target() { body->fire_target(); }
	void remove_self() { body->remove_self(); }
};

// The script on a body.
template <typename Body> using rules = GoalRules<host<Body>>;

} // namespace goal_rules
