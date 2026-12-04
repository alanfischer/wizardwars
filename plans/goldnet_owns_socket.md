# goldnet owns its socket

**Status: in progress.** Works end to end; measured below.

goldnet-godot stops riding SceneMultiplayer. It talks to its MultiplayerPeer as a plain datagram
pipe, and a new `GoldNetPeer` is a MultiplayerPeer over raw UDP with GoldSrc's connectionless
handshake. WW uses `GoldNetPeer`, and goldnet is now its only transport: the stock fallback
(SceneMultiplayer over ENet) is gone.

## Why

- **Traffic.** Every goldnet packet carries ENet's header and an RPC envelope (`_gn_recv` /
  `_gn_up` on `/root/__GoldNetLink`) on top of UDP/IP. The rate budget counts that as 50 B per
  snapshot, 28 of it UDP/IP. On slow links per-packet overhead is the limit (an idle snapshot is
  ~66–70 B on the wire, an uplink packet ~55 B), and the update-rate grant is
  `rate × 0.3 / idle snapshot size`, so cutting the overhead buys snapshots directly.
- **Hidden behaviour.** ENet throttles unreliable packets on its own; it once threw away nearly
  every snapshot after a join, and goldnet now pins it (`hold_enet_throttle`). ENet also sends its
  own pings and acks, which goldnet's keepalive snapshots and uplink already cover.
- **Two pipelines.** RPCs on channels other than 0 (voice, the kick reason, `announce_transport`)
  bypass the netchan through the inner SceneMultiplayer, as do client-to-client calls.
- **Other clients.** With no SceneMultiplayer framing on the wire, a non-Godot client (see
  `bare_client.md`) needs only UDP and the goldnet core.
- **GoldSrc.** Raw UDP, connectionless challenge/connect/reject packets, the netchan on every
  connected packet, a disconnect reason, a silence timeout. goldnet already has the netchan.

## Design

### goldnet core: `connection.h`

Engine-free and socket-free, like the rest of the core. The host passes datagrams in and gets
datagrams out.

- `Listener<Addr>` (server): answers challenges, admits connects, assigns peer ids, times out
  silent peers, sends keepalives and disconnects.
- `Connector` (client): challenge → connect → connected, or failed with a reason; keepalive,
  timeout, disconnect.

Control packets start with `0xFF`. Data packets are goldnet's own snapshot and uplink packets,
which start with `WIRE_VERSION`, so they need no framing at all. The challenge is stateless (a
keyed hash of the address and a time window), so an unverified address costs the server nothing
and can't be made to receive snapshots. A version mismatch or a full server is a reject with a
reason. `WIRE_VERSION` goes to 12: the carriage changes for every peer type.

### goldnet-godot

- `GoldNetMultiplayer` drops the inner SceneMultiplayer and `GoldNetLink`. It polls its
  MultiplayerPeer, reads every packet as a goldnet packet, and sends unreliable datagrams. Any
  MultiplayerPeer works as the pipe: `GoldNetPeer`, ENet (its payloads carry no Godot header),
  WebSocket, WebRTC.
- Peer lifecycle comes from the peer's own signals and status. `connected_to_server`,
  `connection_failed` and `server_disconnected` are emitted on the same transitions
  SceneMultiplayer uses.
- Every RPC rides the netchan, whatever its channel. An unreliable call too big for the datagram
  is dropped with a warning, as GoldSrc dropped a message that didn't fit.
- Client-to-client calls aren't relayed: a client talks to the server only. A client's peer list
  is `[1]`.
- `call_local` runs the local copy directly, with the sender set to this end's id.
- The send-side sim delays and drops raw packets; RPCs no longer need their own sim path,
  `_charge_rpc`, `_rpc_is_unreliable` or `RPC_WIRE_OVERHEAD`.
- The rate budget's per-packet overhead comes from the peer type: 28 B for `GoldNetPeer`, 40 B for
  ENet or anything else.
- `GoldNetPeer`: a MultiplayerPeerExtension on PacketPeerUDP and `connection.h`.
  `create_server(port, max_clients)`, `create_client(address, port)`, a reject or disconnect
  reason, and totals for a bandwidth meter.
- The integration cases run on both carriages: `GoldNetPeer` and ENet.

### WW

- `host()` / `join()` ask the transport for a `GoldNetPeer`. Without libgoldnet the game plays
  offline and refuses to host or join.
- Stock is dropped, and with it everything it needed: `StockTransport` and `--stock`, the presence
  timeout and `sync_entity_relevance` RPC (goldnet sends PVS leaves), the server-time beacon (the
  snapshot header carries the clock), and the channel-2 kick-reason RPC (the disconnect carries it).
- `announce_transport` goes: the handshake checks the version, and a stock/goldnet mix can't
  connect at all. A failed connection shows the peer's reason, or a hint that the server may run
  a different version.
- With no relay, clients no longer hear `peer_disconnected` for other clients, so the server
  broadcasts `forget_peer` for every departure, as it already does for bots.
- `pop_bandwidth` reads `GoldNetPeer`'s totals under goldnet.
- Voice rides the netchan unchanged.

## Order

1. goldnet: `connection.h`, tests, protocol.md (Carriage, Connection), `WIRE_VERSION` 12.
2. goldnet-godot: drop the inner, `GoldNetPeer`, cases on both carriages, README.
3. WW: the transport seam, `forget_peer`, `announce_transport` removal, submodule bump.
4. Measure: idle snapshot and uplink sizes on the wire on `modem28`, before and after.

Library PRs (goldnet, goldnet-godot) wait for review before merging.

## Measured (2026-12-03)

ww_2fort, dedicated server with 4 bots, one headless auto-walking client, 75 s, two runs each.
Bytes on the socket, UDP/IP headers not counted (ENet's host statistics before, GoldNetPeer's totals
after), averaged over 5 s windows after the join.

| Loopback, per client | Before (ENet + RPC) | After (GoldNetPeer) | Change |
|---|---|---|---|
| Server → client | 3.6–4.0 KB/s, 60–66 B/packet | 2.7–3.1 KB/s, 47–53 B/packet | −13 B/packet, about −23% |
| Client → server | 3.0 KB/s, 50 B/packet | 2.2–2.3 KB/s, 38 B/packet | −12 B/packet, about −25% |

The saving is about 12–13 B per packet each way, a little under the ~16 B estimate. With UDP/IP's
28 B counted, this scene's average snapshot goes from ~91 B to ~78 B on the wire.

On `modem28` (client-side sim, auto rates) the picture is noisier than two runs can settle. Uplink
packets were 55 → 45 B, and auto `cl_cmdrate` spent the room on more of them (24 → 35 packets/s).
Snapshot rate held at the same cap in one run and fell in the other, where auto rate cut lower;
judging the downlink grant needs paired runs, n ≥ 3.

## Not in this change

- shove keeps its own `'H'`/`'U'`/`'D'` sessions; moving it onto `connection.h` is a follow-up.
- No qport: a client whose NAT rebinds mid-session drops, as it does under ENet.
- No encryption, as before.
