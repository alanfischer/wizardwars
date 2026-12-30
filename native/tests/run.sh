#!/usr/bin/env bash
# Tests what the game shares with its native builds: ./native/tests/run.sh
#
# src/brains/*_brain.gd are one copy: Godot runs them, and the native builds the C++ lite-godot's
# gdsub.py makes of them (native/wizardwars/*_gen.h). This checks that each *_gen.h is up to date, the
# maps' words (../tools/messages.py) and the wizards (../tools/wizards.py) with them, and
# that FUZZ (400) random scenarios (brain_fuzz.py) play out the same through both. Without Godot
# (GODOT=path, or godot on the path) it only checks that the C++ is up to date and runs.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
lite="${LITE:-$root/extern/lite-godot}"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT

brains="$(cd "$root/src/brains" && ls ./*_brain.gd | sed 's|^\./||; s|_brain\.gd$||' | tr '\n' ' ')"
brains="${brains% }"
for b in $brains; do
    python3 "$lite/tools/gdsub.py" "$root/src/brains/${b}_brain.gd" "$root/native/wizardwars/${b}_gen.h" \
        --namespace "$b" --forward --check
done

python3 "$root/native/tools/messages.py" --check
python3 "$root/native/tools/wizards.py" --check

"${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Werror -I"$root/native/wizardwars" "$here/brain_trace.cpp" -o "$out/brain_trace"
mkdir "$out/in" "$out/cpp" "$out/gd" "$out/empty"
python3 "$here/brain_fuzz.py" "$out/in" "${FUZZ:-400}" "${FUZZ_SEED:-1}" $brains
"$out/brain_trace" "$out/cpp" "$out"/in/*.scenario

godot="${GODOT:-$(command -v godot || true)}"
if [ -z "$godot" ]; then
    echo "brains: the C++ is up to date and plays ${FUZZ:-400} random scenarios (no Godot to compare it with: set GODOT)"
    exit 0
fi
# Outside any project, so that nothing but the scripts loads.
(cd "$out/empty" && "$godot" --headless --script "$here/brain_trace.gd" -- "$root" "$out/gd" "$out"/in/*.scenario 2>&1 | grep -v '^Godot Engine\|^$' || true)
if ! diff -r "$out/cpp" "$out/gd" > "$out/diff"; then
    head -n 20 "$out/diff"
    echo "FAIL: the GDScript and the C++ differ"
    exit 1
fi
echo "brains (${brains// /, }): ${FUZZ:-400} random scenarios do the same through GDScript and C++"
