# goldnet owns its socket

**Status: in progress.**

goldnet-godot stops riding SceneMultiplayer. It talks to its MultiplayerPeer as a plain datagram
pipe, and a new `GoldNetPeer` is a MultiplayerPeer over raw UDP with GoldSrc's connectionless
handshake. WW uses `GoldNetPeer` under goldnet and keeps `ENetMultiplayerPeer` + stock
SceneMultiplayer as its fallback.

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

- `host()` / `join()` ask the transport for the peer: `GoldNetPeer` under goldnet,
  `ENetMultiplayerPeer` under stock.
- `announce_transport` goes: the handshake checks the version, and a stock/goldnet mix can't
  connect at all. A failed connection shows the peer's reason, or a hint that the server may run
  a different version.
- With no relay, clients no longer hear `peer_disconnected` for other clients, so the server
  broadcasts `forget_peer` for every departure, as it already does for bots.
- `pop_bandwidth` reads `GoldNetPeer`'s totals under goldnet.
- Voice and the kick reason ride the netchan unchanged.

## Order

1. goldnet: `connection.h`, tests, protocol.md (Carriage, Connection), `WIRE_VERSION` 12.
2. goldnet-godot: drop the inner, `GoldNetPeer`, cases on both carriages, README.
3. WW: the transport seam, `forget_peer`, `announce_transport` removal, submodule bump.
4. Measure: idle snapshot and uplink sizes on the wire on `modem28`, before and after.

Library PRs (goldnet, goldnet-godot) wait for review before merging.

## Not in this change

- shove keeps its own `'H'`/`'U'`/`'D'` sessions; moving it onto `connection.h` is a follow-up.
- No qport: a client whose NAT rebinds mid-session drops, as it does under ENet.
- No encryption, as before.
