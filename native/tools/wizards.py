#!/usr/bin/env python3
"""The nine wizards (src/wizards/*_wizard.gd) as a table for the native builds: how fast each is, its health, and what it carries.

    wizards.py [--check]        native/wizardwars/wizards_gen.h; --check only says whether it is up to date

A wizard's weapons are read from its script's own list, each X.new() or a function here or in wizard.gd that makes one: the
spell is the class of what it makes, less "Weapon", and any staff is STAFF.
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../..")
OUT = "native/wizardwars/wizards_gen.h"


def read(path):
    with open(os.path.join(ROOT, path)) as f:
        return f.read()


def one(pattern, text, what):
    found = re.findall(pattern, text, re.M | re.S)
    if len(found) != 1:
        sys.exit(f"{what}: {len(found)} matches for {pattern!r}")
    return found[0]


consts, base = read("src/game_consts.gd"), read("src/wizards/wizard.gd")
elements = re.findall(r"^\t([A-Z]+) = (\d+),$", one(r"^enum Element \{\n(.*?)^\}", consts, "Element"), re.M)
harms = re.findall(r"([A-Z]+) = (\d+)", one(r"^enum DamageType \{(.*?)\}", consts, "DamageType"))
names = dict(re.findall(r'Element\.([A-Z]+): "([a-z]+)"', one(r"^const ELEMENT_NAMES := \{(.*?)^\}", consts, "ELEMENT_NAMES")))
labels = dict(re.findall(r'Element\.([A-Z]+): "([A-Za-z]+)"', one(r"^const ELEMENT_LABELS := \{(.*?)^\}", consts, "ELEMENT_LABELS")))


def own_reach(spell):
    """How far a bot uses a spell whose maker doesn't say: a ray as far as it goes, as RayWeapon has it; any other not at all."""
    script = read(f"src/weapons/{spell.lower()}_weapon.gd") if os.path.exists(os.path.join(ROOT, f"src/weapons/{spell.lower()}_weapon.gd")) else ""
    if "extends RayWeapon" not in script:
        return 0
    one(r"^\t(bot_range = RANGE)", read("src/weapons/ray_weapon.gd"), "RayWeapon")
    return float(one(r"^const REACH := ([\d.]+)", read("src/brains/ray_brain.gd"), "RayBrain"))


def carried(script, item, what):
    """An item of a wizard's weapons: its spell, the harm it does, and from how far a bot uses it."""
    made = re.fullmatch(r"(\w+)Weapon\.new\(\)", item)
    if made:
        return made.group(1), "PHYSICAL", own_reach(made.group(1))
    maker, args = re.fullmatch(r"(\w+)\((.*)\)", item).groups()
    here = [t for t in (script, base) if f"func {maker}(" in t][0]
    body = one(rf"^func {maker}\([^\n]*\n(.*?)(?:^func |\Z)", here, f"{what}: {maker}")
    reach = re.search(r"\.bot_range = ([\d.]+)|_dress_missile\(w, hand_model, ([\d.]+)\)", body)
    harm = re.search(r"DamageType\.(\w+)", args)
    return re.search(r"(\w+)Weapon\.new\(\)", body).group(1), harm.group(1) if harm else "PHYSICAL", float(reach.group(1) or reach.group(2)) if reach else own_reach(re.search(r"(\w+)Weapon\.new\(\)", body).group(1))


spells, rows = ["STAFF"], []
for element, number in elements:
    path = f"src/wizards/{names[element]}_wizard.gd"
    script = read(path)
    listed = one(r"^\tweapons = \[(.*?)\]$", script, path)
    weapons = []
    for item in re.findall(r"\w+(?:\.\w+)?\((?:[^()]|\([^()]*\))*\)", listed):
        spell, harm, reach = carried(script, item, path)
        spell = "STAFF" if spell.endswith("Staff") else re.sub(r"(?<!^)(?=[A-Z])", "_", spell).upper()
        if spell not in spells:
            spells.append(spell)
        weapons.append(f"{{ {spell}, harm::{harm}, {round(reach * 1000)} }}")
    if len(weapons) != listed.count(".new()") + listed.count("_make_"):
        sys.exit(f"{path}: can't read its weapons")
    speed, health = (float(one(rf"^\t{k} = ([\d.]+)", script, f"{path}: {k}")) for k in ("speed_multiplier", "max_health"))
    rows.append(f'\t{{ "{labels[element].upper()}", "{names[element].capitalize()}", {round(speed * 1000)}, {round(health * 1000)}, {len(weapons)},\n'
                f'\t  {{ {", ".join(weapons)} }} }},')
# The bear a geomancer can be (EarthWizard.make_bear_loadout), its numbers BearBrain's: a bite in the staff's slot, and the way back.
earth, bear = read("src/wizards/earth_wizard.gd"), read("src/brains/bear_brain.gd")
made = dict(re.findall(r"var (\w+) := (\w+)Weapon\.new\(\)", one(r"^func make_bear_loadout\(.*?\n(.*)", earth, "make_bear_loadout")))
carries = [re.sub(r"(?<!^)(?=[A-Z])", "_", made[k]).upper() for k in one(r"^\treturn \[(bite, spell)\]$", earth, "make_bear_loadout").split(", ")]
spells += [s for s in carries if s not in spells]
speed, health = (float(one(rf"^const {k} := ([\d.]+)", bear, f"BearBrain.{k}")) for k in ("SPEED", "HEALTH"))
bear_row = (f'inline constexpr wizard bear = {{ "BEAR", "Bear", {round(speed * 1000)}, {round(health * 1000)}, {len(carries)},\n'
            f'\t{{ {", ".join(f"{{ {s}, harm::PHYSICAL, 0 }}" for s in carries)} }} }};')
most = max(row.count("{") - 2 for row in rows)
text = "\n".join([
    "// Made by native/tools/wizards.py from src/wizards/*_wizard.gd: edit those, not this. Numbers are thousandths.", "#pragma once", "#include <stdint.h>", "",
    "namespace wizards {", "",
    "// GameConsts.Element, from 0.", f"enum element : uint8_t {{ {', '.join(e for e, _ in elements)}, elements }};",
    "// GameConsts.DamageType.", f"enum class harm : uint8_t {{ {', '.join(h for h, _ in harms)} }};",
    f"enum spell : uint8_t {{ {', '.join(spells)}, spells }};",
    "struct weapon {", "\tspell is;", "\tharm missile; // what it hurts with, if it is one: any other spell's is its own (duel.h's cast)", "\tint32_t bot_range; // 0: the bots don't fight with it", "};",
    "struct wizard {", "\tconst char * name; // for the screen", "\tconst char * sheet; // its sprites' (render_sprites.gd); its hand's have a slot's number after it, from 1",
    "\tint32_t speed; // of a wizard's whole speed, 1000", "\tint32_t health;", "\tuint8_t slots;", f"\tweapon carries[{most}];", "};",
    "inline constexpr wizard all[elements] = {", *rows, "};", "// What the geomancer turns into.", bear_row, "", "} // namespace wizards", ""])
if [int(n) for _, n in elements] != list(range(1, len(elements) + 1)) or [int(n) for _, n in harms] != list(range(len(harms))):
    sys.exit("GameConsts.Element or DamageType isn't numbered in order")
path = os.path.join(ROOT, OUT)
if "--check" in sys.argv[1:]:
    if not os.path.exists(path) or open(path).read() != text:
        sys.exit(f"{OUT} is out of date: run native/tools/wizards.py")
else:
    with open(path, "w") as f:
        f.write(text)
