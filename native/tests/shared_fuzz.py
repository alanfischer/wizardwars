#!/usr/bin/env python3
"""Random scenarios of the shared scripts, for ./run.sh: what each senses and is told changes at random, and the
GDScript and its C++ must do the same with it.

    shared_fuzz.py out_dir count seed script...

Each script has a function of its name here, which makes a scenario for it: lines of what is sensed, and of the script's
own functions and variables (shared_actors.py).

Numbers are whole thousandths, as the C++ holds them, and steps multiples of 7 or 11 ms that don't add up
to a script's own times exactly (a float sum lands a hair to either side of them).
"""
import os
import random
import sys

from shared_actors import Script


def senses(rng, flags, most=3):
    return [f"sense {rng.choice(flags)} {rng.choice('011')}" for _ in range(rng.randint(0, most))]


def trigger(rng):
    lines = [f"sense rest_ms {rng.choice([100, 500, 1700])}", f"secondary_waits {rng.choice('01')}"]
    for _ in range(rng.randint(30, 150)):
        if rng.random() < 0.2:
            lines += senses(rng, ["armed", "charges", "repeats", "can_charge"], 2)
        if rng.random() < 0.3:
            lines.append(f"sense shot {rng.choice([0, 0, 0, 1, 2, 3])}")
        if rng.random() < 0.1:
            lines.append(f"sense charge {rng.choice(['-1.000', '0.000', '0.500', '1.000'])}")
        r = rng.random()
        if r < 0.05:
            lines.append(rng.choice(["reset", "clear", "let_go"]))
        else:
            lines.append(f"think {rng.choice('0111')} {rng.choice('0001')} {rng.choice([16, 17, 50, 100])}")
    return lines


def fireball(rng):
    lines = []
    for _ in range(rng.randint(5, 80)):
        if rng.random() < 0.05:
            lines.append(f"sense met {rng.choice('01')}")
        lines.append("burst" if rng.random() < 0.01 else f"think {rng.choice(['0.049', '0.105', '0.301'])}")
    return lines


def bolt(rng):
    lines = [f"kind {rng.choice('0123')}"]
    for _ in range(rng.randint(5, 80)):
        if rng.random() < 0.02:
            lines.append(f"sense met {rng.choice('01')}")
        lines.append("hit" if rng.random() < 0.01 else f"think {rng.choice(['0.049', '0.105', '0.301'])}")
    return lines + ["pace"]


def pellets(rng):
    lines = []
    for _ in range(rng.randint(3, 12)):
        lines += [f"sense stray {rng.choice(['-1.000', '-0.500', '0.000', '1.000'])}", f"sense met {rng.choice('01')}", f"cast {rng.choice('01')}"]
    return lines


def blow(rng):
    lines = []
    for _ in range(rng.randint(5, 20)):
        lines += [f"sense met {rng.choice('01')}", f"swing {rng.choice(['1.600', '2.000'])} {rng.choice(['30.000', '12.500'])}"]
    return lines


def duel_bot(rng):
    lines = []
    for _ in range(rng.randint(30, 150)):
        lines += senses(rng, ["seen", "mana", "faced", "seen", "bursts", "hidden"], 2)
        if rng.random() < 0.05:
            lines.append(f"sense range {rng.choice(['0.000', '6.000', '12.000', '30.000'])}")
        if rng.random() < 0.4:
            lines.append(f"sense distance {rng.choice([rng.uniform(0, 20), 1.4, 2.0, 5.0, 14.0]):.3f}")
        lines += [f"sense roll {rng.choice('01')}", f"think {rng.choice(['0.022', '0.033', '0.077', '0.297'])}"]
    return lines


def door(rng):
    lines = [f"wait {rng.choice(['-1.000', '-6.000', '0.000', '0.400', '1.000'])}", f"damage {rng.choice(['0.000', '0.000', '2.000'])}",
             f"team_no {rng.choice('012')}", f"named {rng.choice('001')}", f"use_only {rng.choice('001')}",
             f"no_auto_return {rng.choice('001')}", f"always_returns {rng.choice('0001')}"]
    for _ in range(rng.randint(30, 150)):
        lines.append(rng.choices(
            ["lets_in " + rng.choice(["-1", "0", "1", "2"]), "opens_on_touch", "work", "toggle " + rng.choice("01"), "blocked", "hit_top", "hit_bottom",
             "reverse", "think " + rng.choice(["0.022", "0.077", "0.297"])], [1, 1, 3, 3, 1, 4, 4, 0.3, 8])[0])
    return lines


def goal(rng):
    lines = [f"wait {rng.choice(['-1.000', '0.000', '0.400', '1.000'])}", f"delay {rng.choice(['0.000', '0.000', '0.300'])}",
             f"rest {rng.choice(['0.000', '0.000', '0.700'])}", f"by_touch {rng.choice('011')}"]
    for _ in range(rng.randint(30, 150)):
        lines += senses(rng, ["allowed", "allowed", "removes"], 1)
        lines.append(rng.choices(
            ["touchable", "activate", "put_back", "remove", "think " + rng.choice(["0.022", "0.077", "0.297"])], [1, 5, 0.5, 0.3, 8])[0])
    return lines


def hurt(rng):
    lines = [f"team_no {rng.choice('012')}", f"set_delay {rng.choice(['0.500', '-1.000', '0.000', '0.100'])}"]
    for _ in range(rng.randint(30, 150)):
        if rng.random() < 0.3:
            lines += [f"sense inside {rng.choice('0123')}", f"sense side {rng.choice(['-1', '0', '1', '2'])}"]
        lines += senses(rng, ["alive", "alive", "harmed"], 1)
        lines.append(rng.choices(
            ["enter " + rng.choice("012"), "empty", "toggle", "hurts " + rng.choice(["-1", "0", "1", "2"]),
             "think " + rng.choice(["0.022", "0.077", "0.297"])], [2, 1, 0.5, 1, 8])[0])
    return lines


def item(rng):
    lines = [f"{k} {rng.choice('01')}" for k in ("home_when_dropped", "remove_after_pause", "home_after_pause", "home_when_removed")]
    lines += [f"delay {rng.choice(['0.000', '0.000', '0.300'])}", f"wait {rng.choice(['0.000', '0.400'])}",
              f"rest {rng.choice(['0.000', '0.000', '0.700'])}", f"pause {rng.choice(['0.000', '1.000', '3.000'])}",
              f"by_touch {rng.choice('0111')}", f"fixed {rng.choice('0001')}", "sense there 1"]
    for _ in range(rng.randint(30, 150)):
        lines += senses(rng, ["allowed", "allowed", "there", "there", "removes"], 1)
        lines.append(rng.choices(
            ["touchable", "activate", "drop", "go_home " + rng.choice("01"), "put_back", "remove " + rng.choice("01"),
             "restore", "think " + rng.choice(["0.022", "0.077", "0.297"])], [1, 5, 2, 0.3, 0.3, 1, 0.5, 12])[0])
    return lines


# goal_rules.gd's variables: numbers of goals and groups, points, and the flags.
RULE_NUMBERS = """item_is_needed item_from_group item_from_not_group item_has_moved item_not_has_moved goal_is_active goal_is_inactive
    goal_is_removed group_is_active group_is_inactive group_is_removed else_goal goal_to_activate goal_to_inactivate
    goal_to_remove goal_to_restore group_to_activate group_to_inactivate group_to_remove group_to_restore item_to_give
    item_to_remove item_to_return item_group_to_remove spawn_to_remove spawn_to_restore spawn_group_to_remove spawn_group_to_restore
    all_active all_active_goal all_carried all_carried_goal goal_on_return points_1 points_2
    points_3 points_4 points_own owned_by team_no""".split()
RULE_FLAGS = "reversed single to_team to_others to_rest to_everyone".split()


def goal_rules(rng):
    lines = []
    for _ in range(rng.randint(20, 60)):
        # A real goal has a few of them.
        lines += [f"{k} {rng.choice([0, 0, 1, 2, 3, 7])}" for k in rng.sample(RULE_NUMBERS, 5)]
        lines += [f"{k} {rng.choice('01')}" for k in rng.sample(RULE_FLAGS, 2)]
        lines += [f"sense {k} {rng.choice('0123')}" for k in rng.sample(["states", "side", "answers"], 2)]
        lines += senses(rng, ["anyone"], 2)
        bits = " ".join(rng.choice("01") for _ in range(5))
        lines.append(rng.choice(["met", "met", "met", "would_be_met", "work", "home_again", f"is_for {rng.choice('012')}",
                                 f"touches {rng.choice('01')} {rng.choice('012')} {rng.choice('012')}",
                                 f"words_for {rng.choice('01')} {rng.choice('012')} {rng.choice('012')} {bits}"]))
    return lines


def touch(rng):
    lines = [f"team_no {rng.choice('0012')}", f"set_wait {rng.choice(['-1.000', '0.000', '0.400', '2.000'])}", f"once {rng.choice('0001')}"]
    for _ in range(rng.randint(30, 150)):
        lines.append(rng.choices(["work " + rng.choice(["-1", "0", "1", "2"]), "ready_again", "think " + rng.choice(["0.022", "0.077", "0.297"])],
                                 [4, 1, 6])[0])
    return lines


def relay(rng):
    lines = [f"threaded {rng.choice('01')}"]
    for _ in range(rng.randint(20, 80)):
        if rng.random() < 0.2:  # the same for all of them, or none
            lines += [f"sense outputs {rng.choice('0123')}", f"sense delay {rng.choice(['0.000', '0.500', '3.000'])}"]
        lines += senses(rng, ["again"], 1)
        lines.append(rng.choice(["set_off", "set_off", "due 0", "due 1", "due 2"]))
    return lines


def spawns(rng):
    lines = []
    for _ in range(rng.randint(10, 40)):
        if rng.random() < 0.3:
            lines += [f"sense points {rng.randint(0, 12)}", f"sense sides {rng.randint(0, 9)}", f"sense groups {rng.randint(0, 9)}"]
        lines += [f"sense used {rng.randint(0, 9)}", f"sense roll {rng.randint(0, 9)}"]
        lines.append(rng.choice(["begin", f"is_home {rng.randint(0, 3)}"] + [f"pick {rng.randint(0, 3)} {rng.randint(-1, 5)}"] * 4))
    return lines


def comet(rng):
    lines = ["sense distance 20.000"]
    for _ in range(rng.randint(5, 80)):
        if rng.random() < 0.03:
            lines.append(rng.choice(["sense met 1", "sense dead 1", "sense distance 1.200"]))
        lines.append("burst" if rng.random() < 0.01 else f"think {rng.choice(['0.049', '0.105', '0.301'])}")
    return lines


def comet_spell(rng):
    lines = []
    for _ in range(20):
        lines += [f"sense {k} {rng.randint(0, 200)}" for k in ("far", "faces", "hides")] + [f"sense foes {rng.randint(0, 6)}", "pick"]
    return lines


def homing(rng):
    lines = [f"sees {rng.choice(['12.500', '12.800'])}", f"looks_every {rng.choice(['0.100', '0.200'])}"]
    for _ in range(rng.randint(20, 100)):
        lines += senses(rng, ["lives", "lives", "there"], 1)
        lines.append(f"steer {rng.choice(['0.033', '0.077'])}")
    return lines


def seeker(rng):
    lines = [f"begin {rng.choice('01')}", "pace", "sees", "turns", "looks_every"]
    for _ in range(rng.randint(20, 100)):
        if rng.random() < 0.02:
            lines.append(f"sense {rng.choice(['met', 'someone'])} {rng.choice('01')}")
        r = rng.random()
        lines.append("found" if r < 0.05 else "burst" if r < 0.055 else "leave" if r < 0.06 else "pace" if r < 0.1 else f"think {rng.choice(['0.049', '0.077', '0.301'])}")
    return lines


def rolling_stone(rng):
    lines = []
    for _ in range(rng.randint(20, 80)):
        lines.append(f"knock {rng.choice(['17.500', '9.100', '2.100', '2.300', '0.000'])} {rng.choice('00001')}" if rng.random() < 0.15 else
                     f"think {rng.choice(['0.049', '0.077'])}")
    return lines


def casting(rng):
    drain = rng.choice(["1.000", "2.000", "0.000"])
    lines = [f"sense left {rng.choice(['100.000', '19.000', '5.000', '1.000'])}", f"sense drain {drain}", "sense ready 1", "sense performed 1"]
    for _ in range(rng.randint(20, 100)):
        if rng.random() < 0.1:
            asks = rng.choice(["0.000", "5.000", "8.000"])
            lines += [f"sense asks {asks}", f"sense spent {rng.choice([asks, asks, '1.500'])}"]
        lines += senses(rng, ["ready", "performed"], 1)
        lines.append(rng.choices(["cast", "affords", f"price 5.000 {drain}", "let_go", f"think {rng.choice(['0.049', '0.301'])} {drain}"], [4, 1, 1, 0.5, 8])[0])
    return lines


def spell_choice(rng):
    lines = []
    for _ in range(rng.randint(10, 60)):
        lines += [f"sense {k} {rng.randint(0, 9)}" for k in rng.sample(["points", "ranges", "purse"], 2)]
        lines.append(f"choose {rng.choice(['0.000', '6.000', '30.000', f'{rng.uniform(0, 40):.3f}'])}")
    return lines


def bear(rng):
    lines = [f"sense left {rng.choice(['100.000', '12.000', '5.000', '3.000'])}"]
    for _ in range(rng.randint(20, 100)):
        lines.append(rng.choices(["turn", "clear", f"think {rng.choice(['0.101', '0.303', '0.909'])}"], [1, 0.2, 10])[0])
    return lines


def vitals(rng):
    lines = [f"begin {rng.choice(['80.000', '100.000', '300.000'])}", f"regen_amount {rng.choice(['0.000', '3.000', '5.000'])}",
             f"regen_interval {rng.choice(['1.000', '2.000'])}"]
    for _ in range(rng.randint(20, 100)):
        lines.append(rng.choices([f"hurt {rng.choice(['1.500', '13.000', '40.000'])}", f"mend {rng.choice(['2.500', '50.000'])}", "fell", "begin 100.000",
                                  f"think {rng.choice(['0.101', '0.303', '0.707'])}"], [3, 1, 0.1, 0.1, 10])[0])
    return lines


def fissure(rng):
    return [f"think {rng.choice(['0.049', '0.077', '0.301'])}" for _ in range(rng.randint(5, 60))]


def charge(rng):
    lines = []
    most = rng.choice(["0.000", "16.000"])
    for _ in range(rng.randint(20, 100)):  # in steps of 0.11 s, of which a share is whole thousandths
        lines.append(rng.choices(["begin", "clear", f"share_at {rng.choice(['0.000', '0.550', '3.300', '9.900'])}", f"harm_of {rng.choice(['0.000', '0.250', '1.000'])}", f"think {rng.choice(['0.110', '0.330', '0.880'])} {most}"], [1, 0.3, 2, 2, 12])[0])
    return lines


def clone(rng):
    return [f"think {rng.choice(['0.049', '0.077', '0.301'])}" for _ in range(rng.randint(10, 80))]


def clone_spell(rng):
    lines = []
    for _ in range(rng.randint(10, 50)):
        lines += senses(rng, ["ground"], 1)
        lines.append(rng.choice([f"sense speed {rng.choice(['0.000', '4.999', '5.000', '8.000'])}", "ready", f"cast {rng.choice('01')}"]))
    return lines


def planting(rng, own):
    """Its spell's: own is what a plant of its has beside planter.gd's."""
    lines = []
    clock = 0
    for _ in range(rng.randint(20, 100)):
        clock += rng.choice([51, 510, 1530])
        lines.append(f"sense clock {clock / 1000:.3f}")
        lines += senses(rng, ["stands", "planted", "top", "roof", "nothing", "mendable"], 3)
        if rng.random() < 0.3:
            lines += [f"sense distance {rng.choice(['0.000', '2.900', '3.100'])}", f"sense faces {rng.choice(['0', '49', '99', '160'])}", f"sense took {rng.choice(['0.000', '7.000', '75.000'])}"]
        lines.append(rng.choice(["ready", "cast", "cast", own]))
    return lines


def beanstalk_spell(rng):
    return planting(rng, "let_go")


def thornplant_spell(rng):
    return planting(rng, "price")


def thornplant(rng):
    lines = []
    for _ in range(rng.randint(20, 100)):
        lines += senses(rng, ["there"], 1)
        if rng.random() < 0.2:
            lines.append(f"sense missing {rng.choice(['0.000', '4.500', '60.000'])}")
        lines.append(rng.choices(["grown", "shot", rng.choice(["whole", "damage", "rests", "reach", "prick", "push", "mendable"]), "wants_nothing", f"tend 75.000 {rng.choice(['0.000', '10.000', '75.000', '100.000'])}",
                                  f"think {rng.choice(['0.049', '0.077', '0.301'])}"], [2, 3, 1, 1, 1, 12])[0])
    return lines


def sacrifice(rng):
    lines = []
    for _ in range(10):
        lines += [f"sense foes {rng.randint(0, 3)}", f"sense life {rng.choice(['150.000', '62.000'])}", "cast"]
    return lines


def grimfeast(rng):
    return [line for _ in range(10) for line in (f"sense there {rng.choice('01')}", "cast")]


def ray(rng):
    return [f"land {rng.randint(0, 2)} {rng.choice('01')} {rng.choice('01')}" for _ in range(20)]


def lightning_bolt(rng):
    return [f"land {rng.choice('01')}" for _ in range(5)]


def burst(rng):
    return [f"cast {rng.randint(0, 1)}" for _ in range(10)]


def force_blast(rng):
    return ["cast"]


def ailments(rng):
    lines = [f"sense life {rng.choice(['100.000', '12.000', '3.200', '1.000'])}"]
    rules = rng.choice("1110")
    for _ in range(rng.randint(20, 200)):
        if rng.random() < 0.15:
            lines.append(rng.choice(["poison", "burn", "frost 1.000", "frost 0.503", f"fall_ill {rng.randint(0, 4)}"]))
        if rng.random() < 0.05:
            lines.append(rng.choice(["clear_all", f"left_by {rng.randint(0, 5)}", "clear 1", "clear 2", "clear 3", "has 1", "has 3", "well", "grip", "sense life 40.300"]))
        lines.append(f"think {rng.choice(['0.101', '0.202', '0.303'])} {rules}")  # of 101 ms: 7 is up at every seventh half-second
    return lines


def living(rng):
    lines = []
    for _ in range(30):
        health, whole = rng.choice(["0.500", "60.000", "100.000", "149.999", "170.000"]), rng.choice(["100.000", "85.000", "99.999"])
        lines += [f"healed {health} {whole} {rng.choice(['1.500', '25.000', '200.000'])} {rng.choice('01')}", f"drained {health} {whole} {rng.choice(['0.017', '3.000'])}"]
    return lines


def potatoc(rng):
    def atom():
        return rng.choice(["a", "b", "x", "y", "1", "0", "12", "F()", "G(a)", "H('s t=u',b)", "(a+1)", "F(b,'v')"])

    def expr(n):
        if n == 0 or rng.random() < 0.3:
            return atom()
        return expr(n - 1) + rng.choice(["+", "-", "*", "/", "==", "!=", "<", ">", "&&", "||", " && ", " + "]) + expr(n - 1)

    def program(n):
        s = ["#x;"] if rng.random() < 0.4 else []
        for _ in range(rng.randint(1, 4)):
            s.append(rng.choice([
                lambda: rng.choice("abxy") + rng.choice(["=", " = "]) + expr(1) + ";",
                lambda: rng.choice("abxy") + "=" + expr(2) + rng.choice([";", ";", ""]),
                lambda: rng.choice(["F();", "G('one');", "H(a,'two');", f"H('a',{expr(1)});", f"G({expr(1)});", "G(('p'));", "F(", "]", "'q'"]),
                lambda: f"if({expr(2)}){program(n - 1) if n else '[F();]'}",
                lambda: f"x=0;while(x<{rng.randint(0, 3)})[x=x+1;{rng.choice(['F();', 'b=b+1;', 'if(x==2)[G(x);]'])}]"])())
        return "[" + "".join(s) + "]" if rng.random() < 0.7 else "".join(s)

    lines = ["global a", "global b"]
    for _ in range(rng.randint(5, 20)):
        lines += [f"sense F {rng.randint(0, 2)}", f"code {program(2)}", "clean", "run"]
    return lines


def train(rng):
    lines = [f"holding {rng.choice('001')}", f"speed {rng.choice(['0.000', '2.500'])}", f"crush {rng.choice(['0.000', '2.000'])}", "sense more 1",
             f"begin {rng.choice(['-1', '0', '1', '3'])}", "start"]
    for _ in range(rng.randint(30, 120)):
        lines += senses(rng, ["more", "more", "holds", "teleports"], 1)
        if rng.random() < 0.2:
            lines += [f"sense speed {rng.choice(['0.000', '1.250', '5.000'])}", f"sense wait {rng.choice(['-1.000', '0.000', '0.400', '2.000'])}"]
        lines.append(rng.choices(["arrive 1", "blocked", f"set_off {rng.choice('012')}", "think " + rng.choice(["0.022", "0.077", "0.297"])], [4, 2, 2, 6])[0])
    return lines


def main():
    out, count, seed = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    scripts = sys.argv[4:]
    unknown = [s for s in scripts if not callable(globals().get(s))]
    if unknown:
        sys.exit(f"shared_fuzz.py makes no scenarios for: {', '.join(unknown)}")
    rng = random.Random(seed)
    played = {s: set() for s in scripts}
    for n in range(count):
        name = scripts[n % len(scripts)]
        lines = globals()[name](rng)
        played[name].update(line.split()[0] for line in lines)
        with open(os.path.join(out, f"random{n:03d}.scenario"), "w") as f:
            f.write("\n".join([f"script {name}"] + lines) + "\n")
    if count >= 10 * len(scripts):  # enough for each function to have had its turn
        root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../..")
        missed = [f"{s}'s {f}" for s in scripts for f in Script(root, s).left_out(played[s])]
        if missed:
            sys.exit(f"shared_fuzz.py never plays {', '.join(missed)}")


if __name__ == "__main__":
    main()
