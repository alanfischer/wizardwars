# The rules, which every build runs

The game, in `godot/`, and its Game Boy Advance build, in `native/` and `gba/` ([gba/README.md](../gba/README.md)), run these same
scripts: Godot as they are, and the GBA as the C++ that lite-godot's `gdsub.py` makes of them.

A script here has the rules of one thing: its numbers, what it does when, and what becomes of whom. In the game it is what that
thing's own script extends (`fireball.gd` in `godot/projectiles/` extends the one here), and that adds how it looks, how it sounds
and what the engine does. What a script needs of each build it asks for in `@abstract` functions, at its end.

- **Write it in what `gdsub.py` takes**: numbers, bools, enums, `if`, `match`, `while` and its own functions. No strings, arrays or
  nodes. The C++ counts in whole thousandths, so a float is not multiplied or divided by a float.
- **It can sit on a script of `godot/`'s**, as `bolt.gd` does on `projectile.gd`. What it uses of that, the GBA's struct has too.
- **A rule goes here, and once.** A number both builds need goes here too, with the rule that uses it.

After changing one, run `native/tools/gen.sh`, then `native/tests/run.sh`, which plays random scenarios through both. A new script
needs a function of its name in `native/tests/shared_fuzz.py`, to make its scenarios. If it asks for something none has asked for
before, the stages in `shared_trace.gd` and `shared_trace.cpp` have to answer.
