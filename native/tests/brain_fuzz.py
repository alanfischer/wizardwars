#!/usr/bin/env python3
"""Random brain scenarios, for ./run.sh: what each script senses and is told changes at random, and the
GDScript and its C++ must do the same with it.

    brain_fuzz.py out_dir count seed

Numbers are whole thousandths, as the C++ holds them, and steps multiples of 7 or 11 ms that don't add up
to a script's own times exactly (a float sum lands a hair to either side of them).
"""
import os
import random
import sys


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


def staff(rng):
    lines = []
    for _ in range(rng.randint(5, 20)):
        lines += [f"sense met {rng.choice('01')}", f"swing {rng.choice(['1.600', '2.000'])} {rng.choice(['30.000', '12.500'])}"]
    return lines


def duel_bot(rng):
    lines = []
    for _ in range(rng.randint(30, 150)):
        lines += senses(rng, ["seen", "mana", "faced", "seen"], 2)
        if rng.random() < 0.4:
            lines.append(f"sense distance {rng.choice([rng.uniform(0, 20), 1.4, 5.0, 14.0]):.3f}")
        lines += [f"sense roll {rng.choice('01')}", f"think {rng.choice(['0.022', '0.033', '0.077', '0.297'])}"]
    return lines


def door(rng):
    lines = [f"wait {rng.choice(['-1.000', '-6.000', '0.000', '0.400', '1.000'])}", f"damage {rng.choice(['0.000', '0.000', '2.000'])}",
             f"team_no {rng.choice('012')}", f"named {rng.choice('001')}", f"use_only {rng.choice('001')}",
             f"no_auto_return {rng.choice('001')}"]
    for _ in range(rng.randint(30, 150)):
        lines.append(rng.choices(
            ["lets_in " + rng.choice(["-1", "0", "1", "2"]), "work", "toggle " + rng.choice("01"), "blocked", "arrive", "reverse",
             "think " + rng.choice(["0.022", "0.077", "0.297"])], [1, 3, 3, 1, 6, 0.3, 8])[0])
    return lines


def goal(rng):
    lines = [f"wait {rng.choice(['-1.000', '0.000', '0.400', '1.000'])}", f"delay {rng.choice(['0.000', '0.000', '0.300'])}",
             f"rest {rng.choice(['0.000', '0.000', '0.700'])}", f"team_no {rng.choice('012')}", f"by_touch {rng.choice('011')}"]
    for _ in range(rng.randint(30, 150)):
        lines += senses(rng, ["allowed", "allowed", "removes"], 1)
        lines.append(rng.choices(
            ["is_for " + rng.choice("012"), "touchable", "activate", "put_back", "remove", "think " + rng.choice(["0.022", "0.077", "0.297"])],
            [1, 1, 5, 0.5, 0.3, 8])[0])
    return lines


def hurt(rng):
    lines = [f"team_no {rng.choice('012')}", f"delay {rng.choice(['0.500', '0.500', '0.100'])}"]
    for _ in range(rng.randint(30, 150)):
        if rng.random() < 0.3:
            lines += [f"sense inside {rng.choice('0123')}", f"sense side {rng.choice(['-1', '0', '1', '2'])}"]
        lines += senses(rng, ["alive", "alive", "harmed"], 1)
        lines.append(rng.choices(
            ["enter " + rng.choice("012"), "empty", "toggle", "hurts " + rng.choice(["-1", "0", "1", "2"]),
             "think " + rng.choice(["0.022", "0.077", "0.297"])], [2, 1, 0.5, 1, 8])[0])
    return lines


BRAINS = [trigger, fireball, staff, duel_bot, door, goal, hurt]


def main():
    out, count, seed = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    rng = random.Random(seed)
    for n in range(count):
        make = BRAINS[n % len(BRAINS)]
        with open(os.path.join(out, f"random{n:03d}.scenario"), "w") as f:
            f.write("\n".join([f"brain {make.__name__}"] + make(rng)) + "\n")


if __name__ == "__main__":
    main()
