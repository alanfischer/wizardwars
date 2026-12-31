# Wizard Wars

Team-based wizard combat, ported from the Half-Life mod of the same name to Godot 4. Nine
wizard classes (fire, ice, lightning, earth, wind, nature, life, death and the archmage) fight
over flags, control points and siege objectives on the original mod's maps, with bots to fill
the teams. It runs on macOS, Windows, Linux, Meta Quest (VR) and, against bots, in the browser.

![Wizards fighting across the rope bridge on ww_2fort](docs/screenshots/bridge_battle.jpg)

<p>
  <img src="docs/screenshots/bridge_melee.jpg" width="49%" alt="A melee on the bridge, ice and fire spells mid-flight">
  <img src="docs/screenshots/bridge_blue_fort.jpg" width="49%" alt="Wizards pushing toward the blue fort">
</p>

![The same bridge at night in heavy rain, a lightning spell arcing across it](docs/screenshots/bridge_night_rain.jpg)

## How to play

- [The Wizards](docs/wizards.md): every class, its spells, satchel and tips.
- [Combo Spells](docs/combo_spells.md): the eight two-element spells, and how to earn one by
  clashing staves with a teammate.

A game controller works too, on the desktop and in the browser (`godot/systems/gamepad.gd`). The
layout is fixed; the keys stay rebindable from the Controls menu.

| Controller | | Controller | |
|---|---|---|---|
| Left stick | Move | Right stick | Look |
| RT (ZR) | Cast | LT (ZL) | Last spell |
| A | Jump | B | Duck |
| X | Use | Y | Satchel (hold, let go to throw) |
| LB / RB (L / R) | Previous / next spell | L3 | Walk slowly |
| D-pad up | Second mode | D-pad down | Call for help |
| D-pad left | Team menu | D-pad right | Class menu |
| Back | Scoreboard | Start | Pause menu |

In the menus the d-pad or left stick moves, A presses and B backs out.

## Libraries

The engine-side work lives in five libraries, each its own MIT-licensed repo, pulled in as
submodules under `extern/` and linked into `addons/`. goldsrc, hop and goldnet are GDExtensions
(C++, built by `build_extension.sh`); pmove and overcast are plain GDScript:

| Library | What it does |
|---|---|
| [goldsrc-godot](https://github.com/alanfischer/goldsrc-godot) | Loads GoldSrc assets: BSP maps (lightmaps, clip hulls, entities), MDL models, SPR sprites, WAD textures |
| [hop-godot](https://github.com/alanfischer/hop-godot) | The [hop](https://github.com/alanfischer/hop) physics engine as Godot's `PhysicsServer3D`, with exact BSP hull traces |
| [goldnet-godot](https://github.com/alanfischer/goldnet-godot) | GoldSrc/Quake-style netcode as a drop-in `MultiplayerAPI`: delta snapshots against acked baselines, input as a command stream. Core protocol in [goldnet](https://github.com/alanfischer/goldnet) |
| [pmove-godot](https://github.com/alanfischer/pmove-godot) | GoldSrc player movement plus client-side prediction |
| [overcast-godot](https://github.com/alanfischer/overcast-godot) | Sky, clouds and weather: the procedural sky and time of day, rain, snow, lightning, wet and snowy ground, cloud shadows. See [Weather](#weather) |

Vendored in `addons/`:

- [TwoVoIP](https://github.com/goatchurchprime/two-voip-godot-4) (MIT): voice chat, Opus + RNNoise. See [Voice chat](#voice-chat).
- [Godot OpenXR Vendors](https://github.com/GodotVR/godot_openxr_vendors) 5.1.0 (MIT): Quest and other headsets.

## Getting started

You need **Godot 4.7** (the standard build, not .NET), plus **git**, **cmake** and
**[zig](https://ziglang.org)** to compile the extensions (zig is the cross-compiler for every
platform; `brew install cmake zig` on macOS).

```bash
git clone --recursive https://github.com/alanfischer/wizardwars
cd wizardwars
./build_extension.sh macos       # or linux / windows; no argument builds every platform
```

Open the project in the Godot editor once so it imports the assets and registers the
`class_name`s, then press Play. The lobby can host a game or join one by address.

The scripts look for Godot at `/Applications/Godot.app` or `~/Applications/Godot.app`; set
`GODOT=/path/to/godot` anywhere else (Linux, Windows, a pinned engine).

### Playing from source

```bash
./run.sh --map ww_hunt                                      # dedicated server (UDP 9050, HTTP 8080)
"$GODOT" --path . -- --connect 127.0.0.1 --name Alan        # a client that joins it
"$GODOT" --path . -- --host --map ww_2fort --bots 4         # listen server: host and play in one process
```

`tools/ascii_view/play.sh` plays a listen-server match as text in the terminal, and
`tools/ascii_view/watch.sh` watches a bot match there. See [tools/ascii_view](tools/ascii_view/README.md).

Game flags go after the `--`. The useful ones: `--map`, `--bots <n>`, `--botskill`, `--name`,
`--team`, `--class`, `--timelimit`, `--scorelimit`, `--fraglimit`, `--mapcycle <file>`,
`--admin-password` and `--bsp-hulls on|off`. `godot/main.gd`'s `_flag_handlers()` is the full
list, and a mistyped flag is reported rather than ignored.

Maps convert from `.bsp` to a cached `.scn` the first time they load; `./convert.sh` does all
of them ahead of time. The cache is keyed on `CACHE_VERSION` in `godot/systems/map_converter.gd`
(and `MDL_CACHE_VERSION` in `resource_converter.gd` for models) — bump it when a change alters
what conversion produces, or stale caches win. Maps are also keyed on a hash of goldsrc-godot's
source, so a change there reconverts them on its own. `./clean_cache.sh` wipes them.

### Maps

The rotation is the nine maps in `maps/mapcycle.txt`: ww_2fort, ww_ravine, ww_storm, ww_hunt,
ww_chasm, ww_roc2, ww_wstland4, ww_golem and ww_monoliths. The other `.bsp`s in `maps/` load and
can be played (`--map`, `/map`), but releases ship only the rotation unless built with
`--all-maps`. Bot navigation is baked per map into `maps/waypoints/` (`tools/bake_waypoints.sh`).

### VR

`./deploy_quest.sh` builds an APK and installs it on a Quest over ADB (developer mode on, USB
connected). It needs the Android export templates and SDK set up in the editor.

### In the browser

`web/build.sh` exports the game for the web into `build/web`, and `.github/workflows/pages.yml`
does the same on each push to `main` and serves it from GitHub Pages (Settings, Pages, Source:
GitHub Actions). goldsrc, hop and goldnet are compiled to WebAssembly side modules with
Emscripten 4.0.20 (the version Godot 4.7's web templates are built with) and the export uses the
web template for extensions, without threads, so the page needs no special headers.

The browser plays against bots only, for now. A page can open no UDP socket and listen on nothing,
so it cannot join a server or be one that others join: "Play vs Bots" hosts a listen server nobody
can reach (`godot/systems/local_only_peer.gd`), with five bots, or as many as `?bots=<n>` on the
page's address asks for. The LAN list, the address box and the renderer choice are hidden.

The page's pack leaves out the maps. `web/pack_maps.gd` writes each map's `.bsp` (or a Blender map's `.glb`) and sidecars to
`maps/<name>.pck` beside the page, and the WADs to `maps/wads.pck`; when a map is picked the game
downloads its pack (`godot/systems/web_maps.gd`) and converts it in the browser, as any host does.
That takes about a minute the first time, during which the page does not respond. The browser
keeps the pack and the converted map, so the next visit starts it at once.

On a phone or tablet the game draws touch controls over the view (`godot/systems/touch_controls.gd`,
taken from Wanderyn's): a stick at the bottom left walks, dragging anywhere else turns, and buttons
cast, alt-cast, jump, throw a satchel and use; Prev and Next along the top switch spells, beside
Class and Menu. They show while playing and hide when a menu that joins the `touch_menu` group is
open. On a computer they come up the first time the screen is touched.

To export it yourself, with Emscripten 4.0.20's `emcmake` on the path, the Godot 4.7 web export
templates installed and the project imported once: `web/build.sh`, then serve `build/web` over
http (`python3 -m http.server -d build/web`).

## Repository layout

| Path | Contents |
|---|---|
| `src/` | The rules, in GDScript that every build runs ([src/README.md](src/README.md)): what each spell, door and flag does when, and its numbers |
| `godot/` | The game in Godot. `main.gd` is the entry point; `systems/` holds the autoloads (networking, goals, spawning, sound, bots…), `wizards/` the classes, `weapons/`, `projectiles/`, `entities/` (GoldSrc entity behaviours), `bot/`, `tests/` |
| `extern/` | The five library submodules, and two for the GBA build: [lite-godot](https://github.com/alanfischer/lite-godot) and the hop-godot it needs |
| `addons/` | Godot plugins: symlinks into `extern/`, plus TwoVoIP and OpenXR |
| `maps/`, `models/`, `sounds/`, `sprites/`, `sky/`, `*.wad` | Game assets in their GoldSrc formats |
| `tools/` | Asset tools (`mdl.py`, `spr.py`, `wad.py`, `bsp.py`), the `*_art.py` generators that made the replacement art, one-off map patches (`ww_*.py`), `probe_*.gd` debug scenes, the terminal renderer (`ascii_view`), and the screenshot scenes behind the README (`readme_shots`) and the player docs (`doc_shots`) |
| `native/`, `gba/` | The Game Boy Advance build ([gba/README.md](gba/README.md)): the wizards' bodies in C++, running the scripts in `src/`, which the game runs too |
| `web/` | The browser build: `build.sh`, the page (`shell.html`) and the map packer (`pack_maps.gd`) |
| `plans/`, `TODO.md` | Design notes and open work |

The Python tools need a venv with `numpy`, `scipy` and `pillow`; the sound generator also uses
`onnxruntime` and `kokoro-onnx`.

## Scripts

| Script | What it does |
|---|---|
| `build_extension.sh` | Build every GDExtension (`macos`, `linux`, `windows`, or all) |
| `run.sh` | Dedicated server from source |
| `run_tests.sh` | The test suite, headless |
| `convert.sh` | Convert GoldSrc assets (BSP/MDL/SPR/WAD) to Godot format |
| `clean_cache.sh` | Delete converted maps and resources so they rebuild |
| `clean_logs.sh` | Empty the local `client.log` and `server.log` |
| `test_network.sh` | A dedicated server plus several clients, with optional simulated latency and loss |
| `deploy_quest.sh` | Build the Quest APK and install it over ADB |
| `build.sh` | Export client and/or server binaries |
| `web/build.sh` | Export the browser build into `build/web` (see [In the browser](#in-the-browser)) |
| `package.sh` | Bundle converted assets into the Linux server package |
| `release.sh` | Full pipeline: convert → build → package → upload to the release server |
| `release_gba.sh` | Build the GBA ROM and put it on a flashcart's SD card |
| `launcher.sh` | Player-facing (macOS/Linux): auto-updates and launches the game |
| `launcher.bat` | Player-facing (Windows): auto-updates and launches the game |

### build.sh flags

```
./build.sh                  macOS client (default)
./build.sh --windows        + Windows client
./build.sh --linux-client   + Linux client
./build.sh --linux-server   + Linux server binary
./build.sh --zip            Zip all outputs
```

## Doing a release (maintainers)

```bash
./release.sh                     # full release (converts assets, builds all, uploads, restarts server)
./release.sh --map ww_hunt       # restart server on a specific map (default: ww_2fort)
./release.sh --no-restart        # upload without restarting the server
./release.sh --all-maps          # ship every BSP, not just the rotation
./release.sh --rebuild-ext       # rebuild the GDExtensions even if their sources look unchanged
```

This converts assets, builds macOS/Windows/Linux clients and the Linux server, packages everything, rsyncs to the release server, and restarts the game server. Only the maps in `maps/mapcycle.txt` ship by default, and any other map on the server is deleted.

Where it ships comes from `release.env` in the project root, which is gitignored so the source never names the server:

```bash
WW_SERVER_HOST=game.example.com      # baked into the shipped launchers and the lobby's Address box
WW_REMOTE=user@game.example.com      # ssh/rsync target
WW_SSH_PORT=22
```

`build.sh` stamps `WW_SERVER_HOST` into the `.pck` as `default_server.txt` (like `build_id.txt`, never committed), and `release.sh` writes it into the copies of `launcher.sh`/`launcher.bat` it uploads. Builds made without it leave the Address box empty, and the source launchers ask for `WW_UPDATE_SERVER`.

## Running tests

```bash
# godot/tests runs as a scene so the project's autoloads (GoalSystem, NetworkManager, …)
# are registered for the tests; a `-s` script main-loop skips autoload setup.
/Applications/Godot.app/Contents/MacOS/Godot --headless --path . res://godot/tests/run_tests.tscn
```

Or set `GODOT` to override the binary path:

```bash
GODOT=/path/to/Godot ./run_tests.sh
```

`native/tests/run.sh` checks that the scripts in `src/` do the same in GDScript and in the C++ the
GBA build makes of them. After changing one, run `native/tools/gen.sh`, then it and `make -C gba check`.

Each `extern/*-godot` submodule is its own project and tests itself, so its suite runs in its
own repo (`extern/pmove-godot/run_tests.sh`, and likewise for hop, goldnet, goldsrc and overcast) rather
than on every WizardWars test pass.

## class_name and preload

Some scripts deliberately have no `class_name` and are reached with `preload` instead:

```gdscript
const GameVersion = preload("res://godot/systems/game_version.gd")
```

A `class_name` only resolves once it is in Godot's global class cache (`.godot/global_script_class_cache.cfg`),
which only an editor run regenerates. Adding one therefore breaks every headless-from-source run —
the test suites, the server, CI — until somebody opens the editor, and the failure is a parse error
in whatever loaded the script, not in the script that named itself. Scripts that must load in those
runs take the `preload` instead; files saying "no `class_name`" point here.

## Match flow and map rotation

A match ends when a limit is reached, the final scoreboard goes up for a few seconds, and the
server loads the next map in the rotation. Everyone keeps the team and class they were playing,
and the bots come back — nobody is dropped into the team menu between maps.

The limits are server vars, so they can be set from the console or on the command line
(a dedicated server has no console). `0` turns any of them off:

```
/timelimit 20        # minutes; 0 = no clock
/scorelimit 5        # team points; 0 = off
/fraglimit 30        # one player's frags (kills + objective points); 0 = off
./run.sh --map ww_2fort --timelimit 20 --scorelimit 5
```

A time or score limit is won by a team; a frag limit is won by the player who reached it, and the
banner names them. The clock is on screen at the top, and turns red for the last minute.

The rotation is `maps/mapcycle.txt` — one map name per line, `#` starts a comment. Names that
aren't installed are skipped with a warning. A server operator can override it with a copy at
`user://mapcycle.txt`, or point at any file with `--mapcycle <path>`. With no cycle file at all
the rotation is every installed map, alphabetically.

```
/maplist             # the rotation, marking what's playing and what's next
/nextmap             # what loads after this match
/nextmap ww_hunt     # admin: jump the queue (/nextmap clear hands it back)
/timeleft
```

Between matches the next three maps in the rotation go to a vote — `/vote 1`, `/vote 2`, `/vote 3`,
one each and changeable while the intermission lasts. Most votes wins; a tie goes to the first
option, which is the map the rotation was going to play anyway, so an intermission nobody votes in
changes nothing. An admin who names the map with `/nextmap` takes the ballot down.

## Time of day

The `time` server var is the hour, `0` to `24`, noon by default. The sun's light warms toward
sunset at 18:00 and gives way to moonlight, full from 20:00 to 4:00, then dawn at 6:00, and the
map's own lights burn throughout. The sun itself stays where the map's `light_environment` put it,
because it is baked into the lightmaps. The time replicates and takes effect live. Past dusk the
sky swaps for `fullmoon`, unless the map's own sky already reads as night. Under dynamic weather
the procedural sky does its own sunset, stars and moon instead (overcast-godot's `time_of_day`).
It is also the **Map** row's Time slider on the pause panel (Escape), which sends the same admin
command:

The `moon` server var is the moon's phase, `0` new through `0.5` full (the default) and back to
new at `1`. Under dynamic weather the moon trails the sun across the sky by that share of a day and
shows the crescent or disc that goes with it; on every sky-lit map the night is darker the less of
it is lit or up.

```
/time 18:30          # or hours (/time 21), or noon, dusk, night, dawn
/moon crescent       # or new, half, gibbous, full, or a phase 0 to 1
./run.sh --map ww_2fort --time dusk
```

GoldSrc bakes the sun and a map's lights into the same lightmap, so map conversion works out how
much of each luxel the sky put there (`compute_sun_fractions` in goldsrc-godot) and the time of day
tints and dims only that share. A map with no `light_environment` has nothing to turn down and is left as it was.
The same share is what a lightstyle on the `light_environment` fades — ww_chasm's PotatoC dusk
(`SetLightStyle('sky', ...)`) — so a map that names its `light_environment` can fade its sun that
way whether or not it was compiled onto a style of its own. The dusk and moonlight colours are
Overcast's (`OvercastSky.scene_light_at`); the night sky swap is in `godot/systems/night_mode.gd`.

## Weather

Rain is the `rain` server var, from 0.01 (light) to 1 (a downpour) on any map, and denser rain past
that; `0` leaves the weather to the map, which is how ww_chasm's PotatoC rains as its points fall
(`SetWeather`). Lightning strikes while it rains, more often the harder it rains, unless
`lightning` is off. Both replicate, take effect live, and sit on the pause panel's **Weather** row
next to the time slider:

```
/rain 0.6
/lightning off
./run.sh --map ww_2fort --rain 0.6 --time night
```

Snow comes with the cold: the `temperature` server var is degrees C at the ground (10 by
default). What falls is snow below -1, rain above 3, sleet between; how much falls is still `rain`
(or the map's, or dynamic weather's showers). Snow lies on open ground and drifts in the wind
while it is freezing (0 and below), stays when the fall stops, and melts once it is warmer.

```
/temperature -5
./run.sh --map ww_2fort --rain 0.6 --temperature -5
```

The wind (`wind` m/s, toward `wind_dir` degrees) rises, falls and turns on its own, a breeze at
most, while `dynamic_wind` is on (the default), and blows harder in dynamic weather's showers. It
slants the rain, drifts lying snow into the lee of walls, and is heard once it blows hard. `/wind 8
90` sets it by hand, which turns `dynamic_wind` off; `/wind auto` hands it back.

The air carries what is in it: players (in the air, and on the ground in a gale, against their
footing), walking monsters, spells in flight, every moving rigid body (satchels, gibs, corpses
and their ragdoll bones) and particles. Particles go by each peer's own gusts, since they are only
drawn. The push grows with the square of the air's speed, so a breeze hardly moves anyone and a
gale (15 m/s) throws a jump a metre or two and bends a fireball several metres off its line. It
pushes only until the body moves along with the air as fast as the air does. A roof shelters you
from the wind (the rain floor stands above you), and so does a wall upwind, for three times its
height above you, opening up across that. `/windpush 2` doubles it, `/windpush 0` turns it off
(`wind_push` server var). It goes by the steady `wind` the server sends, not each peer's gusts,
so a client predicts its own jump.

A tornado is more of the same air (`WeatherSystem.airflow`, any node in the `wind_source` group):
in along the ground, round, up its core and out over the top, roof or no roof. Whatever the wind
moves, it moves the same way.

The host times each strike and sends a seed, so every player sees the same bolt. The bolt is drawn
above the map, past its sky brushes, so it shows wherever the sky does. Its flash lights the sky
around it and the sky's share of the world's light (the same baked share the time of day turns down), so the
open map flashes and a torch-lit room does not. Thunder follows at the speed of sound. Rain stops
at the first surface under the sky, so it does not fall indoors (GoldSrc traced up from each drop;
conversion bakes that trace per column, `bake_surface_below_sky`). The same floor says how much rain is
around you, which sets how loud and how muffled the rain sounds, and how much rain-filled air each
view ray crosses, which hazes the distance out in a downpour (`shaders/rain_haze.gdshader`) while a
room under a roof stays clear. Under dynamic weather the procedural sky closes over as the rain
sets in — a grey overcast in light rain, a dark storm deck in a downpour, black at night until the
lightning lights it from inside.

Rain-soaked ground out in the open is a little slick: up to 15% less ground friction, by the
`wet_friction` server var (`1` turns it off). The server sends how wet the ground is, so a client
predicts the same slide.

## Holidays

`/holiday thanksgiving` sets little harvest groups (pumpkins, gourds, Indian corn and cornucopias
spilling fruit) along the walls of every map; `/holiday christmas` sets trees hung with baubles,
lights and a star, wrapped presents, candy canes and snowmen; `/holiday off` clears them. It is the
`holiday` server var, so it lasts across map changes, and `--holiday christmas` sets it at launch.
The tree lights and stars light themselves, so they still shine at night. Nobody bumps into a
prop, but any blow (a shot, a spell, a blast, a swing) pops it in a burst of confetti, and it is
back 20-35 s later. Nothing aims at them: they are `unhunted`, so bots, homing spells and monsters
look past them.

The server picks the spots, along walls on the bot nav's floor points (`godot/systems/holiday_decor.gd`),
and spawns each group as an ordinary dynamic entity (`holiday_group.gd`) that carries its props'
recipe; every peer builds the props from that, in code (`holiday_props.gd`), coloured over detail
layers drawn by `tools/holiday_art.py` and lit by the map's light grid like any model, each with a
soft blob shadow baked into the group's mesh. Which props are popped rides the entity's snapshot,
and the groups stay through round resets.

## BSP hull collision

World collision traces the map's GoldSrc BSP clip hulls (exact plane normals, real
18-unit steps) rather than the trimesh/convex colliders. It is **on by default** and
needs nothing enabled per map — but a map has to be converted with a current
goldsrc-godot for the clip hulls to be in its `.scn`, so run `./convert.sh` (or
`./release.sh`) after pulling an `extern/` bump.

Toggle it with the `bsp_hulls` server var, which replicates — the host decides what
everyone collides against, since a client disagreeing mispredicts every step:

```
/bsp_hulls off          # in-game console, admin only
./run.sh --bsp-hulls off --map ww_2fort    # dedicated server, which has no console
```

Turning it off falls back to the trimesh/convex colliders. Details of the metadata
contract and the engine-side toggle are in `extern/goldsrc-godot/README.md` and
`extern/hop-godot/README.md`.

## Voice chat

Push-to-talk on two keys: **V** talks to everyone, **B** to your own team (both
rebindable, under Talking). The channel is latched when a stream opens, so letting go
of one key and grabbing the other mid-sentence cannot redirect audio already in
flight. `/voice` reports the state and switches it off or changes the volume;
`/mute <player>` and `/unmute` last for the session.

The audio is [TwoVoIP](https://github.com/goatchurchprime/two-voip-godot-4) (MIT) —
Opus at 24 kbit/s, RNNoise and a per-speaker jitter buffer — vendored into
`addons/twovoip` by `tools/vendor_twovoip.sh`, which pins the release tag, prunes the
libs to the platforms we export, and quiets the helpers' per-stream `print`s. Run it
to move to a newer TwoVoIP. `libtwovoip` is optional the way `libgoldnet` is: a client
without it logs a line and plays on in silence.

Everything rides the **unreliable** channel, which is what TwoVoIP is built for — a
lost frame is a click, not retransmit pressure on the stream goldnet exists to keep
clear. One talker costs a listener about 2.5 KB/s. The server never decodes voice: it
relays bytes to the channel's listeners (`ServerRequests.voice`, on the same team test
chat uses) under a per-sender token bucket, so no client can push more voice at it
than it could be speaking.

Capture needs `audio/driver/enable_input` (set in `project.godot`), the macOS
`audio_input` entitlement and Android's `RECORD_AUDIO` — all three are in the export
presets. The microphone is only opened once you are a player in a live session, and
TwoVoIP asks Android for the permission at that point. Quest has no binding yet: the
two controls are keyboard actions, so voice there needs a button on the OpenXR action
map first.

## Testing locally (LAN)

```bash
./release.sh --serve      # builds clients and packages dist/; prints player instructions
```

Then start the game, host a server with:
```
--http-downloads-dir <path-to-dist/>
```

Players connect with:
```bash
WW_UPDATE_SERVER=http://<your-ip>:8080 ./launcher.sh
```

## Server-side setup (one time)

SSH into the release server and run the game server — it handles both game traffic (port 9050) and client downloads (port 8080) in one process:

```bash
cd ~/wizardwars/server
./run.sh --map <mapname>
```

Keep it alive with `screen` or `tmux`.

### Status endpoint

The same HTTP server answers `GET /status.json` with what is running right now — the build, map,
human and bot counts, names, and the match clock:

```bash
curl http://<server>:8080/status.json
{"game":"WizardWars","version":"1.0.0 (1ae53e54)","map":"ww_2fort","players":2,"bots":4,
 "max":8,"port":9050,"player_names":["Alan","Ben"],"bot_names":["BOT fire", ...],
 "time_left":1193,"intermission":false,"uptime":1408}
```

Refreshed once a second, so anything that polls HTTP (a server browser, Home Assistant's `rest`
sensor) can show whether the server is worth joining.

## Versioning

A build identifies itself as `1.0.0 (1ae53e54)` — a semantic version and the commit it was
exported from. It is the last line of the lobby menu and the `version` field of `/status.json`,
so a bug report can say what it came from.

The semantic version lives in **one** place, `application/config/version` in `project.godot`.
Bump it there, and match it in `export_presets.cfg` — the Windows `file_version`/`product_version`
and the Android `version/name`, which stamp the `.exe` and the manifest and cannot read the
project setting themselves.

The commit half is stamped by `build.sh` into `build_id.txt`, which is bundled into the `.pck`
(via each preset's `include_filter`) and is never committed. Running from source or in the editor
finds no stamp and reports `1.0.0 (dev)`; a build made with uncommitted changes is marked
`-dirty`, because the sha alone will not reproduce it.

This is separate from the launcher's own `version.txt` (`<sha>-<timestamp>`), which only decides
whether there is an update to download.

## Player setup

**macOS / Linux** — download the launcher once; it auto-updates on each launch:

```bash
curl -fO http://<server>:8080/launcher.sh
chmod +x launcher.sh
./launcher.sh
```

**Windows** — download `launcher.bat` from `http://<server>:8080/launcher.bat` and run it.
