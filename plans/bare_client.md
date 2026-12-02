# Bare client: a non-Godot Wizard Wars client

**Status: plan.** Nothing built yet.

A minimal client, without Godot, that joins a stock WW dedicated server and plays against Godot
players. The goal is the barest thing that works: the map drawn flat, players as team-coloured
boxes, missiles as dots, walking and casting. Godot players see it as an ordinary wizard.

## Why it's feasible

- **The server decides everything that matters.** Damage, spells, mana, statuses, monsters,
  triggers, movers and match flow are all server-side. Even firing is: the client sends buttons
  in its input command, and the server steps that command on the player's body puppet and fires
  the real shot (`FireControl`, `local_player.gd` `_step_fire` / `_dispatch_fire`). A client
  that sends commands and draws snapshots is a complete player.
- **goldnet's core is engine-free.** It is header-only C++17 (`extern/goldnet-godot/extern/goldnet/include/goldnet/`),
  and `docs/protocol.md` is written for a second implementation.
- **shove already exists.** `goldnet/examples/shove` is goldnet + hop + raylib with a client,
  interpolation and prediction. The bare client is shove's shape with WW's wire.

## What ties the wire to Godot

These are the parts the bare client has to reproduce by hand.

1. **Carriage.** `ENetMultiplayerPeer` under `SceneMultiplayer`. goldnet's two packets are RPCs
   (`_gn_recv`, `_gn_up`) on `/root/__GoldNetLink`, so they come with SceneMultiplayer's framing,
   its node-path cache and ENet's peer-ID handshake.
2. **Slot coding** (moves to core in M0.5). The binding codes each slot by a kind it derives from the GDScript property
   type plus its `gn_quant` / `gn_grid` hint (`put_slot` / `get_slot` and the tag codec in
   `goldnet_multiplayer.cpp`). Slot order is the scene's `SceneReplicationConfig` order, **not**
   the order of the `SPEC` dict. For example, `remote_player.tscn` puts `net_seq` sixth, while
   `PLAYER_SPEC` lists it second.
3. **Messages.** Every channel-0 `@rpc` rides goldnet's netchan, registered by node path + method
   name, with arguments as tagged values plus the binding's own tags (64 nil, 65 String,
   66 StringName, 67 PackedByteArray, 68 double). Anything else falls back to `var_to_bytes`.
4. **Spawn data.** Spawner spawns carry `var_to_bytes` of their data. Dynamic entities go through
   `SpawnCodec`.
5. **The command stream.** `submit_input` is a goldnet command stream. Its id is Godot's
   `String.hash()` of `"<node path>::submit_input" + sig` (`make_command_signature`; M0.5 can swap it for a documented hash). Its schema
   is `InputCommand.FIELDS` merged with `FireControl.FIELDS`, in that order.

## Shape

- **Where it lives:** `tools/bare_client/` in this repo. It decodes WW's wire, so it has to
  change in the same PR as anything that changes that wire. It also reads the map `.bsp` files
  straight from `maps/`.
- **Stack:** C++17, raylib for window, input, 3D and audio, vanilla ENet, and the goldnet core
  from the submodule. Take shove's `view.h` / `app.h` as the template.
- **Units:** snapshots are Godot metres, Y up. BSPs are GoldSrc units, Z up.
  `GameConsts.SCALE_FACTOR` = 0.025. Copy the axis swap from goldsrc's converter rather than
  re-deriving it.

## Milestones

### M0: carriage spike (decides the framing)

Build a vanilla ENet client that connects to a dedicated server (see the dev-workflow notes for
starting one) and dumps every packet by channel. Use the Godot 4.7 source to work out:

- the ENetMultiplayerPeer handshake: how the client learns its peer ID, which channels are system
  channels, and whether Godot's ENet adds compression or a checksum;
- SceneMultiplayer's RPC framing for `_gn_recv` / `_gn_up`: the path-cache exchange for
  `/root/__GoldNetLink`, the method index and the PackedByteArray argument;
- the server-relay "peer added" system messages, which the client ignores.

**Decision at the end of M0:** if emulating the RPC framing for those two calls is more than a
page of code, change goldnet-godot to carry its packets with `SceneMultiplayer.send_bytes` (the
raw command: one byte, then the payload) instead of RPCs. That would be a goldnet-godot PR plus
a WW bump, and it changes the wire for every client. Otherwise leave the server untouched.

**Exit:** the bare client feeds received bytes to `goldnet::Client` and logs `seq` and
`server_time` counting up. No WW changes yet.

### M0.5: value codec into goldnet core

The value coding exists twice today: `goldnet/examples/value_tags.h` (shove, the terminal demo)
and a copy inside `goldnet_multiplayer.cpp`. Only the binding has the slot kinds (int step,
angle8/16 shortest step, grid, half, time delta) and `kinds_check`. The bare client would be a
third copy, so move the coding into core first, as `goldnet/values.h`, templated on a plain value
type:

- the slot kinds, `put_slot` / `get_slot` against a base, and the `kinds_check` hash;
- the tagged values (tags 0–9), with `OPAQUE` left to the host as raw bytes;
- the netchan message coding: registration (target 0, path + method), calls, and the argument
  tags 64–68.

goldnet-godot then wraps this for `Variant`, and the examples drop `value_tags.h`. **The wire
bytes don't change**, so it needs no `WIRE_VERSION` bump. This is a goldnet PR plus a
goldnet-godot PR to adopt it (ask before merging either: they're library repos), then a WW
submodule bump.

**Exit:** goldnet-godot's tests and the WW suite pass unchanged, and shove still plays.

Optional, and a wire bump if done: derive the command stream id from a documented hash (FNV-1a
over the same string) instead of Godot's `String.hash()`, so a non-Godot client can compute it
without copying Godot's hash.

### M1: watch

Use the core codec from M0.5 for slots and messages. Write a `var_to_bytes` decoder covering nil, bool, int, float, String, StringName,
Vector3, Array, Dictionary and PackedByteArray. On an unknown type, give up on that one entity,
not the session.

Join handshake. Everything here goes over the netchan to autoloads at `/root/<Name>`:

1. `MapTransfer._send_map_info(map, hash, url)` arrives. Load `maps/<map>.bsp` and reply
   `MapTransfer._map_cache_hit`. The server only logs it. The hash is ignored because the bare
   client uses its own checkout, so build it from the same commit as the server.
2. `_send_resource_manifest` arrives. Reply `_resources_cache_hit`.
3. Send `NetworkManager._request_entity_state`, `request_player_name(name)` and
   `request_player_states()`. The last one marks the peer map-ready, which opens map-entity
   visibility.

Entities:

- **Players.** The player spawner's spawn entry names the `NetSync` synchronizer. Decode its
  slots in scene order (`peer_id, net_pos, net_yaw, net_pitch, net_vel, net_flags, net_seq,
  net_weapon_idx, net_stamp_ms, element, team`) and check its `kinds_check`. Draw a box at
  `net_pos`, `server_time` − 100 ms behind, interpolated as shove does.
- **Missiles.** The `SpawnCodec` data carries `script_path`, `position`, `direction`, `speed` and
  `born_ms`. Draw a dot extrapolated along a straight line, coloured by script.
- **Everything else** (map entities, doors, monsters) is stepped over by its length. Don't
  register those with the core, so the client doesn't hold acks for them.

World: draw the BSP's faces flat-shaded. Lightmaps are optional.

**Exit:** with a dedicated server, one Godot client and some bots, the bare client shows the map
with boxes moving where the players are, and the server log shows nothing amiss.

### M2: play

- **Join:** send `request_join_team(team, element)`. Handle `assign_spawn(pos, yaw, team,
  element)` and `reject_team_join(team, reason)`.
- **Own state:** `OwnerState_<id>` under NetworkManager comes as a bind entry, not a spawn. Its
  slots are `seq`, `pos` (grid 1/128 unit), `vel`, `flags` and `queue_depth`. Put the camera at
  `pos` plus eye height. There is **no prediction** in M2, so movement lags by the ping.
- **Commands:** at 60 Hz, push `submit_input` rows through the core's command uplink, using the
  stream id and schema from §5 above. Port the quantizers from `input_command.gd` (`_angle_to`,
  `_move_to`, `_ms_to`). Set `buttons` for primary fire, `weapon` for selection, and leave the aim
  fields zero (no hand aiming).
- **HUD:** text only. Health from `sync_player_damage` / `sync_player_heal`, mana from
  `sync_mana`, plus death and respawn. After death, send `request_join_team` again, as
  `LocalPlayer`'s respawn does.

**Exit:** a Godot player and the bare client fight to a kill each way. The Godot side sees an
ordinary wizard moving and casting.

## After the barest thing

In rough order of value:

1. **Schema export + drift test.** A WW tool dumps every synchronizer's slots and kinds, every
   channel-0 RPC's path, method and argument types, the `SpawnCodec` keys and the command
   schema. A test fails when that dump is stale, and the bare client generates its decoders from
   it. Until this exists, a WW refactor can break the bare client silently; `kinds_check` only
   catches the slots it decodes.
2. **Prediction.** Port pmove's plain walk, jump, crouch and gravity against the BSP clip hulls,
   reconciling on `OwnerState.seq`. Add movement modifiers (ladders, water, statuses, weapon
   contributions, wind, wet footing) as their corrections start to annoy. A missing modifier
   causes a rubber-band, not a desync.
3. MDL models, sprites, sounds from the sound RPCs, lightmaps.
4. The own-shot projectile stand-in (`shot_seq`), so your missile appears without waiting a
   round trip.

Out of scope: weather, sky, VR, voice, ragdolls, gibs, decals, map download (use the checkout's
maps), and `announce_transport` (channel 2, which the server doesn't require).

## Risks

- **M0 framing is Godot internals.** It can change between Godot versions. The `send_bytes`
  option shrinks that surface to one byte.
- **Wire drift before the schema export exists.** Keep the bare client in this repo, and run it
  headless against a dedicated server in the test suite once M1 works.
- **Command schema mismatch.** The server drops a packet's commands when it has no schema for a
  stream id. A wrong hash fails silently (the player stands still), so log the id and compare it
  against the server's `command_targets` early.
