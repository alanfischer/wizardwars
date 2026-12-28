# Wizard Wars Advance: a 3D port to the Game Boy Advance

> **Status: PROPOSAL.** Nothing here is built. Phase 0 is a set of spikes that decide whether
> the rest is worth doing; read its exit criteria before committing to anything after it.
>
> Target: a real Game Boy Micro (and so every GBA), from a flash cart. Real 3D, first person,
> not a top-down demake.

## The machine

| | GBA / Game Boy Micro |
|---|---|
| CPU | ARM7TDMI at 16.78 MHz. No FPU, no divide instruction (BIOS `Div` is ~100 cycles) |
| Fast RAM (IWRAM) | 32 KB, 32-bit bus, no wait states. Hot code and hot data live here |
| Main RAM (EWRAM) | 256 KB, 16-bit bus, 2 wait states |
| VRAM | 96 KB. Mode 4 is 240×160 at 8 bits, two pages. **VRAM takes no 8-bit writes** |
| ROM | Up to 32 MB, memory-mapped, read in place (16-bit bus, prefetch helps sequential reads) |
| Sprites (OBJ) | 128 hardware sprites; in bitmap modes only the upper half of OBJ VRAM is usable |
| Sound | 2 Direct Sound PCM channels + 4 legacy channels |
| Input | D-pad, A, B, L, R, Start, Select |
| Link | Serial port: Multi-player (≤4, 115 kbit/s), Normal (32-bit, 256 kHz or 2 MHz clock), UART |

Budget: at 20 fps there are ~840K cycles a frame for everything.

## What carries over, what doesn't

| Piece | Fate |
|---|---|
| Godot, GDScript, scenes | Gone. New engine in C++17 (no exceptions, no RTTI) on devkitARM + libtonc |
| BSP maps (`maps/*.bsp`) | **Kept, converted.** Their BSP tree, PVS and clip hulls are exactly what a 90s software renderer and Quake-style collision want |
| WAD textures | Kept, downsampled and quantised to one palette. They're 8-bit already |
| MDL models | Rendered offline to 8-angle sprites. No 3D characters on device |
| hop | **Kept**, in `fixed16`, rotation off. See *Physics* |
| hop-godot's BSP traceable | Kept but **ported to fixed point**. Today it's `double` throughout |
| pmove (GDScript) | Re-implemented in fixed-point C++: **done**, in pmove-godot's `src/` (`extern/pmove-godot`), moved there from Wanderyn's GBA port. `src/pmove.h` is the move; `src/pmove_world.h` traces it through a `hop::lite::simulator` or full hop's `hop::simulator`, the same code over either |
| Bots | Simplified port of `bot_brain.gd` over the baked `maps/waypoints` |
| goldnet | Not on device. A "lite client" protocol instead, with the server speaking it |
| overcast weather, sky, ragdolls, gibs piles, VR, voice | Dropped |

## Architecture

```
wizardwars-gba/                (new repo)
  extern/hop                   submodule, header-only, fixed16
  src/
    render/                    BSP walk, span buffer, textured spans (ARM, IWRAM), sprites
    world/                     map loader (reads ROM in place), entities, triggers
    phys/                      hop simulator + fixed-point BSP hull traceable, pmove
    game/                      classes, spells, CTF rules, bots, HUD
    net/                       link cable / wireless / bridge transports, lite protocol
    audio/                     maxmod
  data/                        converter output, packed into the ROM

wizardwars/tools/gba/          the converter (Python), next to bsp.py / wad.py / mdl.py / spr.py
```

Units: everything on the device is in **GoldSrc space** (inches, Z-up) as Q16.16. Maps fit in
±4096 units and `fixed16` holds ±32768, so there is headroom, and Quake's `DIST_EPSILON`
(1/32) is exact.

## Rendering

- **Resolution:** mode 4, page flipped. Draw 120×160 and write each pixel as a 16-bit pair.
  That's double-wide pixels, and it fits VRAM's no-byte-writes rule for free. Full 240 wide
  is a later option for small rooms only.
- **Visibility:** find the camera's leaf, decompress its PVS row, mark visible leaves, walk
  the BSP front to back with frustum culling of nodes.
- **Zero overdraw:** a per-scanline span-coverage buffer. Faces arrive nearest first, and each
  one only fills the parts of its scanlines that nothing nearer has covered. When every line
  is full, stop walking. (Quake's edge-sorted spans are the fancier alternative if this is
  slow.)
- **Texturing:** affine within 16-pixel runs, perspective correct at each run's ends (one
  reciprocal from a table per run). Textures are 32×32 or 64×64, power of two, so wrapping
  is a mask.
- **Lighting:** one light level per face, baked from the lightmaps, applied through a
  Quake-style colormap (256 colours × 32 levels = 8 KB). Distance fade through the same
  table doubles as fog, and it hides a draw-distance cut-off on big open maps.
- **Sky:** sky faces aren't drawn as geometry. The spans they leave get a gradient keyed to
  view pitch.
- **Characters and spells:** software-drawn sprites, Doom-style column "posts", clipped
  against a per-column depth bound from the span pass. Team colour via a palette remap, not
  duplicate art.
- **HUD and staff (view model):** hardware OBJ sprites, so they cost no CPU.
- Hot loops in ARM mode in IWRAM; everything else Thumb in ROM.

Frame-rate expectation: 15–20 fps textured at 120×160 on a simplified map; 25–30 flat shaded.

## Physics

**hop stays.** It's header-only C++17, templated on its scalar, allocates nothing per tick
once warm, and already runs in fixed point on a 68020 and a 6502 (`hop/examples/amiga`,
`hop/examples/c64`). The ARM7's 32×32→64 multiply makes `fixed16` cheap.

1. **Port the BSP hull traceable to fixed point.** `hop-godot/src/hop_bsp_traceable.h`
   (~1,900 lines) holds planes, fractions, endpoints and epsilons in `double`; on the GBA
   that's software float in the hottest path in the game. Template it on the scalar like
   hop's core, upstream in hop-godot, so the game and the GBA share one file.
2. **Rotation off for every body.** On the 68020, the bounce scene ran ~3× faster with no
   spin (43 ms vs 119 ms a tick). No ragdolls, no stacking solver. Corpses are a sprite
   that falls.
3. **Tick physics at 20–30 Hz** and keep a handful of dynamic bodies, mostly projectiles.
4. Point hop's multiply/divide/sqrt hooks at ARM `smull` and the BIOS divide.
5. **pmove** runs player movement against the same fixed-point hull trace (hull 1 standing,
   hull 3 crouched). pmove-godot's `src/pmove.h` has it standing (no ducking yet), and
   `src/pmove_world.h` puts the player in a hop simulator, `hop::lite`'s or the full one,
   whose traceable is the level.
   The level is hop-godot's: `src/hop_bsp_lite_traceable.h` makes a map's hulls a lite
   traceable, and `src/hop_lite_level.h` adds ground to it if a map has any. Wanderyn's GBA port
   runs ww_chasm and ww_2fort on them (`gba/WALK.md` there; its `native/src/lite_world.h` wires
   them up). They need a hop-godot newer than this repo's pin, and a hop with `lite::traceable`.

**Option: bit-exact prediction.** `hop-godot/src/hop_conversions.h:39` already has the switch
for `hop_scalar = hop::fixed16`. If the server ran hop and the BSP trace in `fixed16`, a GBA's
own movement would match the server bit for bit, as the C64 matches the PC. pmove on the
server is GDScript float, though, so full bit-exactness means pmove in fixed point there too.
Treat this as a stretch goal; plan on tolerance-based correction first.

## The converter (`tools/gba/`)

Per map, BSP + WADs in, one binary blob out (target ≤ 1 MB a map):

1. **Faces:** drop sky and tool faces, merge coplanar same-texture neighbours, drop slivers,
   then cut detail until the worst PVS set in the map is under the face budget (start at
   ~400 drawn faces). Remap `marksurfaces`; keep the original nodes, leaves and PVS.
2. **Textures:** downsample to 32 or 64 square, quantise to the **global** 256-colour palette
   (reserve entries for team colours and the HUD), and emit the colormap.
3. **Light:** average each face's lightmap to a level 0–31.
4. **Collision:** planes and clipnodes for hulls 1 and 3 as Q16.16. (ww_2fort: 17K clipnodes,
   about 140 KB.)
5. **Entities:** spawns, flags, capture zones, items, doors/plats, trigger_push, in a compact
   table. Anything unsupported is logged, not silently dropped.
6. **Waypoints** from `maps/waypoints`.

Characters: render each class's MDL from 8 angles across idle, run (4), cast (2), death (3).
About 64 px tall, quantised, column-RLE. Roughly 1 MB for all nine classes. Spells and
effects are small looping sprites. Sounds go to 8-bit ~10.5 kHz PCM for maxmod.

ROM budget (32 MB): engine ~300 KB, sprites ~1.5 MB, sound ~3 MB, leaving room for 20+ maps.

Map sizes measured today:

| Map | Faces | Clip nodes | Lightmaps |
|---|---|---|---|
| ww_skytower | 1,604 | 2,655 | 345 KB |
| ww_2fort | 9,843 | 17,148 | 1.4 MB |
| ww_chasm | 11,464 | 16,170 | 3.9 MB |
| ww_varrock | 14,566 | 30,748 | 1.2 MB |

## Controls

| Input | Action |
|---|---|
| D-pad up/down | Move forward/back |
| D-pad left/right | Turn |
| L / R | Strafe |
| A | Cast |
| B | Jump |
| Select + D-pad up/down | Look up/down (plus Doom-style vertical auto-aim, so you rarely need it) |
| Select + D-pad left/right | Change spell |
| Start | Menu and scoreboard |

Settings save to the cart's SRAM.

## Networking

Snapshot budget: about 9 bytes per visible entity (16-bit position at 1/8 unit, yaw, state).
10 entities plus projectiles at 20 Hz is about 3 KB/s. That fits every transport below.

1. **Link cable, up to 4:** one GBA hosts and runs the game; the others send inputs and get
   snapshots. Use `gba-link-connection` (LinkCable / LinkUniversal). On a Micro this needs the
   Micro-specific cable; see *Shopping list*.
2. **Wireless adapter, up to 5:** same protocol over `gba-link-connection`'s LinkWireless.
3. **Internet:** a Pico W or ESP32-S3 on the link port, as the clock master in Normal mode
   (the GBA is always the slave and can't speak first). Its firmware stays dumb: it frames
   bytes between the link port and one UDP socket. The server gains a **lite client** peer
   type in `network_manager.gd`. It takes the same input command stream goldnet already uses
   and sends that peer PVS-filtered, quantised snapshots at 10–20 Hz. A GBA player is then
   just a slow, laggy client of the real match, alongside PC and Quest players. The GBA
   predicts its own movement with fixed-point pmove against the real clip hulls and smooths
   out corrections.

Prior art to read first: CanoFlash, an ESP32-S3 link-port accessory that takes GBA homebrew
online, and Stacksmashing's Pico link adapter. (Neither checked in detail yet.)

## Phases

### Phase 0: spikes (go/no-go)

No hardware is needed; everything runs in mGBA, with its cycle counts used as the measure.

- **0a. Renderer.** Fly a camera through ww_skytower: converter v0 (faces and textures only),
  then flat shaded, then textured.
  *Exit:* textured at ≥ 15 fps in 90% of sampled positions.
- **0b. Fixed-point hull trace.** Template the traceable on the scalar in hop-godot. Record
  traces from a `bot_soak` match and replay them in `double` and `fixed16`.
  *Exit:* fractions and normals agree within tolerance, and the average trace is ≤ ~5K
  cycles on the ARM7.
- **0c. hop on the ARM7.** `demo_bounce` with rotation off, built for the GBA.
  *Exit:* a 20 Hz tick with 8 bodies takes ≤ 20% of the frame.

If 0a fails, try 160×128 (mode 5 scaled), then flat shading, before giving up.

### Phase 1: asset pipeline

The full converter (every step above), sprite baker, sound conversion and ROM packer. Runs in
CI over every map, with a per-map report of faces, the worst PVS set and blob size.

### Phase 2: engine

Renderer complete (sprites, HUD, colormap fog), pmove, hop world with projectiles, doors and
plats, triggers, audio, input, and a frame profiler overlay.
*Exit:* one player runs, jumps and casts around ww_2fort on a real Micro.

### Phase 3: game

CTF rules, the first four classes (fire, ice, lightning, earth), mana and health, satchels
later, bots (3–5), menus, SRAM settings, three or four maps chosen for frame rate.
*Exit:* a 4v4 match against bots is fun on the Micro.

### Phase 4: local multiplayer

Link cable, then wireless, with the host GBA as server.
*Exit:* a 2-player match on two real handhelds.

### Phase 5: online

Bridge firmware, the server's lite-client peer, prediction and correction on the GBA, and the
optional `fixed16` server experiment.
*Exit:* a Micro plays in a live match with PC players.

### Phase 6: ship

`release.sh` builds the `.gba`; CI runs headless mGBA smoke tests (boot, load each map, bot
match for N seconds, no crash, fps floor).

## Risks

- **Open maps.** ww_2fort's courtyard sees a lot of the map at once. Distance fog plus a
  draw-distance cut, and pick maps that suit the machine.
- **hop's heap use.** `shared_ptr` and growing scratch space in 256 KB of EWRAM. Build each
  scene once at map load, then cap capacities.
- **Controls.** No second stick. Auto-aim and turning acceleration matter more than any
  renderer trick. Playtest early, in Phase 2.
- **Micro link accessories** are 2005 hardware: second-hand only, scarce and priced
  accordingly.

## Shopping list for a Game Boy Micro

To play builds on the Micro (all you need through Phase 3):

| Item | Notes | Rough price |
|---|---|---|
| **EverDrive GBA X5 Mini** (Krikzz; e.g. Stone Age Gamer) | Sold as Micro-compatible, good battery life | ~$120 |
| *or* EZ-Flash Omega Definitive Edition | Cheaper, has an RTC; users report it on the Micro; drains battery faster | ~$75–80 |
| microSD card, 2–32 GB, FAT32 | Copy the `.gba` onto it | ~$10 |
| USB microSD reader | If your computer has no slot | ~$10 |

For local multiplayer (Phase 4), second-hand:

| Item | Notes |
|---|---|
| Game Boy Micro Game Link Cable (OXY-008) | Micro ↔ Micro. The Micro's link port is not the GBA's shape |
| Game Boy Micro Converter Connector (OXY-009) | On the end of an OXY-008, to reach a GBA or SP |
| Game Boy Micro Wireless Adapter (OXY-004) | Plugs into the Micro's EXT port; talks to GBA wireless adapters (AGB-015) |
| A second flash cart | Each handheld needs the ROM. Multiboot caps out at 256 KB, too small for this |

For the internet bridge (Phase 5):

| Item | Notes |
|---|---|
| Raspberry Pi Pico W (~$6) or an ESP32-S3 dev board | 3.3 V logic, same as the link port, so no level shifter |
| A sacrificial Micro link cable (OXY-008 or third party) | Cut it and splice the Micro end to the board: SO, SI, SC, SD, GND |
| Soldering iron, multimeter, jumper wires, USB power bank | Power the board from USB, not from the Micro |

Not needed: a GBxCart RW (only for flashing reproduction carts), a multiboot cable.
