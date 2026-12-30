#!/usr/bin/env bash
# Makes the C++ of the scripts the native builds share with Godot: native/tools/gen.sh [--check]
#
# Each script of src/shared/ becomes native/wizardwars/<its name>_gen.h, a template over the C++ body that does what
# the script leaves to each build (lite-godot's tools/gdsub.py). A script others there are made from, planter.gd, is in
# theirs. --check writes nothing: it says whether what is there is up to date.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
lite="${LITE:-$root/extern/lite-godot}"
cd "$root"
bases=" $(sed -n 's/^extends "\([a-z_]*\)\.gd"$/\1/p' src/shared/*.gd | sort -u | tr '\n' ' ') "
for script in src/shared/*.gd; do
    name="$(basename "$script" .gd)"
    case "$bases" in *" $name "*) ;; *) echo "$name" ;; esac
done | xargs -P 8 -I{} python3 "$lite/tools/gdsub.py" src/shared/{}.gd native/wizardwars/{}_gen.h --namespace {} --forward "$@"
