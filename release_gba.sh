#!/usr/bin/env bash
set -euo pipefail
# Build Wizard Wars for the GBA and copy it to the flashcart's SD card (SuperFW), delete the patch SuperFW
# kept for the old one, and eject the card.
#
# Usage:
#   ./release_gba.sh               # build, copy to /Volumes/SD-FAT32, eject
#   ./release_gba.sh --no-build    # copy what was built last
#   ./release_gba.sh --no-eject    # leave the card mounted, to put another game on it
#   GBA_CARD=/path ./release_gba.sh    # the card is mounted elsewhere

ROOT="$(cd "$(dirname "$0")" && pwd)"
release="$ROOT/extern/lite-godot/gba/release.sh"
[ -x "$release" ] || { echo "ERROR: extern/lite-godot is missing or old: run git submodule update --init --recursive" >&2; exit 1; }
exec "$release" "$ROOT/gba" wizardwars "$@"
