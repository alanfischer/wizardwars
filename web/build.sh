#!/usr/bin/env bash
set -euo pipefail
# Export Wizard Wars for the browser, into build/web.
#
# goldsrc-godot, hop-godot and goldnet-godot are GDExtensions, so the page needs them as WebAssembly
# too: this compiles each with Emscripten as a side module, names it in the extension's
# .gdextension, and exports with Godot's web template for extensions (dlink), without threads, so
# the page runs on GitHub Pages, which cannot send the headers threads need.
#
# The page loads all three libraries into one symbol namespace, so each is built with its symbols
# hidden but its entry point (as godot-cpp's SCons build does): left visible, the second library's
# godot-cpp would bind to the first's, and its first object would fail to construct.
#
# The browser is its own host: it converts the map it plays from the .bsp in the page's pack, as a
# listen server does, so the Web preset keeps the sources the desktop clients leave out.
#
# Needs: the project imported once (./build_extension.sh linux, then an editor or --import run),
# emcmake on PATH from Emscripten 4.0.20 (the version Godot 4.7's web templates are built with: a
# side module from another version may not load), cmake, and Godot 4.7 with its web export
# templates.
#
# Usage: web/build.sh          (GODOT=/path/to/godot to pick the editor binary)
#        web/build.sh --libs   (only compile the WebAssembly libraries)

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
# repo:addon:library basename:the CMake option that names the platform in the file name
NATIVE=(
    goldsrc-godot:goldsrc:libgoldsrc:GOLDSRC_PLATFORM_NAME
    hop-godot:hop-physics:libhop-physics:HOP_PLATFORM_NAME
    goldnet-godot:goldnet:libgoldnet:GOLDNET_PLATFORM_NAME
)
WASM_SUFFIX="web.template_release.wasm32.nothreads.wasm"

die() { echo "ERROR: $*" >&2; exit 1; }

# The .gdextension files belong to the libraries' own repositories: each is named for the web only
# for as long as this script runs, then put back as it was, so the submodules stay clean.
NAMED=()
restore_named() {
    for ext in ${NAMED[@]+"${NAMED[@]}"}; do
        [ -f "$ext.orig" ] && mv -f "$ext.orig" "$ext"
    done
}
trap restore_named EXIT

for entry in "${NATIVE[@]}"; do
    IFS=: read -r repo addon lib platform_opt <<< "$entry"
    src="extern/$repo"
    [ -f "$src/CMakeLists.txt" ] || die "$src is empty: run git submodule update --init --recursive"
    bin="$src/addons/$addon/bin"
    # A library already built from the commit the submodule is at is kept.
    stamp="$bin/$lib.$WASM_SUFFIX.commit"
    commit="$(git -C "$src" rev-parse HEAD)"
    if [ -f "$bin/$lib.$WASM_SUFFIX" ] && [ "$(cat "$stamp" 2>/dev/null)" = "$commit" ]; then
        echo "==> $repo (WebAssembly): built at ${commit:0:7}"
    else
        command -v emcmake &>/dev/null || die "'emcmake' not found: install and activate Emscripten 4.0.20 (emsdk)"
        command -v cmake &>/dev/null || die "'cmake' not found"
        echo ""; echo "==> $repo (WebAssembly)"
        emcmake cmake -S "$src" -B "$src/build-web" -DCMAKE_BUILD_TYPE=Release \
            -DGODOTCPP_TARGET=template_release -DGODOTCPP_THREADS=OFF \
            -D"$platform_opt"=web -DCMAKE_SHARED_LINKER_FLAGS="-sSIDE_MODULE=1" \
            -DCMAKE_CXX_VISIBILITY_PRESET=hidden -DCMAKE_VISIBILITY_INLINES_HIDDEN=ON \
            -DCMAKE_PROJECT_INCLUDE="$ROOT/web/side_module.cmake"
        cmake --build "$src/build-web" --parallel ${BUILD_JOBS:-}

        # The library's CMake names the file for the host's architecture and Emscripten's suffix;
        # Godot looks it up by the name the .gdextension gives it, so give it Godot's web name.
        built="$(find "$bin" -maxdepth 1 -type f -name "$lib.web.template_release.*" ! -name "*.$WASM_SUFFIX" ! -name "*.commit" | head -n 1)"
        [ -n "$built" ] || die "no $lib.web.template_release.* built in $bin"
        mv -f "$built" "$bin/$lib.$WASM_SUFFIX"
        echo "$commit" > "$stamp"
        echo "    wrote $bin/$lib.$WASM_SUFFIX"
    fi

    # Name it in the .gdextension, for this run (restore_named puts it back).
    ext="$(find "$src/addons/$addon" -maxdepth 1 -name '*.gdextension' | head -n 1)"
    [ -n "$ext" ] || die "no .gdextension in $src/addons/$addon"
    if ! grep -q '^web\.' "$ext"; then
        cp -f "$ext" "$ext.orig"
        NAMED+=("$ext")
        awk -v lib="res://addons/$addon/bin/$lib.$WASM_SUFFIX" '
            { print }
            /^\[libraries\]/ {
                print "web.debug.wasm32.nothreads = \"" lib "\""
                print "web.release.wasm32.nothreads = \"" lib "\""
            }' "$ext" > "$ext.tmp" && mv "$ext.tmp" "$ext"
        echo "    named it in $ext"
    fi
done

[ "${1:-}" = "--libs" ] && exit 0

GODOT="${GODOT:-$(command -v godot 2>/dev/null || true)}"
[ -n "$GODOT" ] || die "Godot not found: set GODOT"

# Stamped as build.sh does, so the lobby and a bug report name the commit the page was built from.
BUILD_ID="$(git rev-parse --short HEAD 2>/dev/null || echo unknown)"
[ -n "$(git status --porcelain --ignore-submodules 2>/dev/null)" ] && BUILD_ID="$BUILD_ID-dirty"
echo "$BUILD_ID" > build_id.txt
rm -f default_server.txt   # the page cannot join a server yet

mkdir -p build/web
touch build/.gdignore   # keep the export out of the project's import

# The map sources the page downloads one map at a time (godot/systems/web_maps.gd), packed outside the
# project so the run neither imports it nor starts its autoloads; the list of them rides in the
# page's own pack as res://web_maps.txt.
rm -rf build/web/maps
packdir="$(mktemp -d)"
(cd "$packdir" && "$GODOT" --headless --script "$ROOT/web/pack_maps.gd" -- "$ROOT" "$ROOT/build/web/maps") \
    || die "packing the map sources failed"
rmdir "$packdir"
cp build/web/maps/index.txt web_maps.txt
"$GODOT" --headless --path "$ROOT" --import > /dev/null 2>&1 || die "import failed: run $GODOT --headless --path . --import"
"$GODOT" --headless --path "$ROOT" --export-release "Web" build/web/index.html
test -s build/web/index.pck || die "the export made no index.pck"
echo ""; echo "Exported to build/web ($(du -sh build/web | cut -f1)): serve it over http, e.g. python3 -m http.server -d build/web"
