#!/usr/bin/env bash
# Tests what the game shares with its native builds: ./native/tests/run.sh
#
# src/shared/*.gd are one copy: Godot runs them, and the native builds the C++ lite-godot's gdsub.py makes of
# them (native/wizardwars/*_gen.h). This checks that each *_gen.h is what ../tools/gen.sh makes now, the maps'
# words (../tools/messages.py) and the wizards (../tools/wizards.py) with them, and that FUZZ (400) random
# scenarios (shared_fuzz.py) play out the same through both. Without Godot (GODOT=path, or godot on the path) it
# only checks that the C++ is up to date and runs.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
fuzz="${FUZZ:-400}"

"$root/native/tools/gen.sh" --check
python3 "$root/native/tools/messages.py" --check
python3 "$root/native/tools/wizards.py" --check

scripts=()
for h in "$root"/native/wizardwars/*_gen.h; do
    if ! grep -q '^// Made by lite-godot' "$h"; then continue; fi
    scripts+=("$(basename "$h" _gen.h)")
    echo "#include \"$(basename "$h")\"" >> "$out/headers.h"
done
python3 "$here/shared_actors.py" "$root" "$out" "${scripts[@]}"
"${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Werror -I"$out" -I"$root/native/wizardwars" "$here/shared_trace.cpp" -o "$out/shared_trace"
mkdir "$out/in" "$out/cpp" "$out/gd"
python3 "$here/shared_fuzz.py" "$out/in" "$fuzz" "${FUZZ_SEED:-1}" "${scripts[@]}"
"$out/shared_trace" "$out/cpp" "$out"/in/*.scenario

godot="${GODOT:-$(command -v godot || true)}"
if [ -z "$godot" ]; then
    echo "shared scripts: the C++ is up to date and plays $fuzz random scenarios (no Godot to compare it with: set GODOT)"
    exit 0
fi
"$godot" --headless --path "$out/project" --script shared_trace.gd -- "$out/gd" "$out"/in/*.scenario 2>&1 | grep -v '^Godot Engine\|^$' || true
if ! diff -r "$out/cpp" "$out/gd" > "$out/diff"; then
    head -n 20 "$out/diff"
    echo "FAIL: the GDScript and the C++ differ"
    exit 1
fi
echo "shared scripts (${scripts[*]}): $fuzz random scenarios do the same through GDScript and C++"
