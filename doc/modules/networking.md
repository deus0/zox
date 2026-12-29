# Networking

- Designed around ECS
- UDP is for most packets due to speed
- Small packets, lots of them
- Secure packets made for important stuff, like connecting to a server
- a player joins a room, and that room is someone hosting a realm/game
- players can join a lobby and see open rooms
- passwords can be added to rooms

## Modules

`networking` is a base module: transport and rooms, no game code. A game's net code is a `net/` sub module of the
module that owns it, built on `networking`, each self contained: `bash bsh/build.sh <game> --nonet` builds without
them (`zox_disable_net`).

| Module | Holds |
|---|---|
| [networking](../../src/networking) | sockets, packets, reliable packets, the packet queue, registered packet types; rooms, discovery, joining, leaving, peers, their streamed transforms (depth 1) |
| [games/net](../../src/games/net) | a hosting player's room opens as its game plays (named as its realm), each peer joining is sent the realm's seed and height (`realm`, reliable), a client's game loads it, the game's end leaves |
| [huds/net](../../src/huds/net) | the Multiplayer menu (a main menu button, `add_main_menu_button`), the host pick, the pause menu's room label |
| [chunks3/net](../../src/chunks/chunks3/net) | players' block edits (`zox_voxel_origin_player` on `VoxelNodeUpdate`) sent through the room (`voxels`, reliable), the host decides and sends them to every peer, edits from the room applied through each chunk's `VoxelNodeQueue` (`zox_voxel_origin_net`: no drops, not sent again), kept (`NetVoxelLog`), sent to peers joining, reapplied to chunks made again |
| [controllers/net](../../src/controllers/net) | a player's character streamed (`NetTransformLink`), a joined player's spawn at the host's (`SpawnPosition`), peers' bodies |

A module's own packets: `zox_net_register_packet(name, reliable)` as it's imported (its id is its order, the same in
each process of a build); it reads a room's or net player's `PacketQueue` for them. The welcome carries a hash of
the registered types: a client of another build doesn't join.

## Entities

| Entity | Prefab | What it is |
|---|---|---|
| Room | `net_room` | a host's: its socket on a host port (`SERVER_PORT` and the 7 after it), a random `NetRoomId`, its `ZoxName`; `NetLink` its host player, `NetTransformLink` what it streams |
| Net player | `net_player` | a client's: its socket (any free port), a host connection child, the rooms it found (`NetRoomsFound`, an array), `NetJoined` once welcomed |
| Peer | `net_peer` | another player in the room: on the host each client (its endpoint), on a client each one the host told it of; `NetPeerId`, its `Seed`, its streamed `NetPosition` and `NetRotation` |
| Body | `net_body` (controllers/net) | a skeleton character in the realm for each peer (`NetBodyLink`, `NetPeerLink` back: deleted with its peer) |

A player and its room or net player link each other with `NetLink`. In a game the room or net player is a child of
the realm (games/net), so it goes with it.

## Packets

A packet's first byte is its type (`src/networking/dat/_.c`). Written and read with `PacketWriter` and `PacketReader`
(`fun/packet.c`): little endian, bounds checked, a short packet is dropped by its reader.

- **Reliable** (`zox_packet_is_reliable`): join, welcome, peer, peer left, chat messages. A sequence number follows the
  type. The receiver acks it and drops a repeat (`NetReceived`), the sender keeps it in its `ReliableQueue` and
  resends it every 0.2s until it's acked, giving up after 25 sends.
- **Unreliable**: transforms (10 a second, `zox_net_transform_rate`, a tick each: an older one is stale and dropped),
  discover and room replies (asked again each second), pings, and leave and room closed (sent three times, the
  socket closes after).

`packet_recieve_system` reads each datagram whole, drops unknown types, answers acks, and queues the rest
(`PacketQueue`). The systems that handle a packet read it while it's processed (a frame), then it's removed.

## Joining

1. Multiplayer (main menu): the player's net player asks who's hosting (`zox_packet_discover`, broadcast and
   loopback, each host port). Hosts answer with their room's id, name and players; the menu lists them.
2. A room's row: a join (reliable, with a character seed of the player's own: its `Seed`).
3. The host spawns a peer for it, welcomes it (its peer id, the protocol hash), tells it of the host and the others
   (peer packets), and tells the others of it. games/net sends it the realm's seed and height.
4. The client's game loads the realm from its seed (no folder: nothing's saved), its character spawns where the
   host's is (`SpawnPosition`, set from the host's peer, `player_start_system`), from its own seed.
5. Playing: each sends its transform to the host, the host relays it to the others and sends its own. A body follows
   each peer: steered by its velocity (physics moves and collides it, its legs walk by it), turned to its rotation, put
   there if it's far (a teleport).
6. Leaving (the game ends): a client says so, the host tells the others; a host closes its room. A peer not heard from
   for 15 seconds has left (`zox_net_peer_timeout`), timed by `zox_net_clock`: a stalled frame (a load) moves it a
   quarter second at most, so a hitch drops nobody.

## Hosting

The Multiplayer menu's footer: Host, then New Realm or Continue. The player is tagged `NetHosting`; once its game
plays, games/net opens its room (`net_host`). The pause menu's label says `Hosting <name> :<port> [players]`, or
`Joined <name> [players]` on a client.

The port is UDP, the first free of 12346 to 12353: a firewall on the host has to let those in. Browsing asks on every network the machine is on
([broadcast.c](../../src/networking/fun/broadcast.c)), as 255.255.255.255 goes out of one only, the vpn's if there is one.

## Tests

A test of several programs is a host, `<name>`, and its clients, `<name>_client`, each on a machine of its own
([machines.sh](../../bsh/tests/machines.sh)): a Linux network namespace with an address on a private lan, so a broadcast reaches the others and
loopback doesn't. It needs no root and nothing of the PC's network is touched. All have to pass, one failing ends the others, and each keeps
its log in `tst/<module>/<name>/`. Where namespaces aren't allowed it's skipped and says so, `network_pair` alone runs on one machine there.

To add one ([lan.c](../../src/networking/tst/lan.c) is the example):

1. A ready and a check function, the same two for every program. `zox_tst_machine()` says which this one is, 0 the host
2. `zox_tst_room_ready` gets them all into the host's room, `zox_tst_meet("step")` waits till every one of them got to a step
3. `zox_tst_add_machines(name, ready, check, seconds)` in its module's `tst/_.c`
4. A row in `machine_tests` of [machines.sh](../../bsh/tests/machines.sh): how many clients

They check data only at 30 frames a second, so none draws or plays anything (`network_pair` has a window and no cap, as a game's menus come with its shaders). Each has the least of a world too, tiny, flat, its land past the player at the coarsest and
with no npcs (`machines_least` in machines.sh), so several fit on a PC. A test that needs one of those asks for it in its row, `npcs` or `hills`.

`network_pair` is the whole game, a host in a game and a client joining from the menus. It draws, so it's run by hand and in no suite. Both use seed 666 by default (`zox_tst_seed`
overrides it), so their terrain isn't another test variable. Each block placement waits for its target chunk and VoxelNodeQueue: advancing without
queueing an edit on a slow client left the host waiting for a packet that was never sent, and the client waiting for the host's answer.

`bash bsh/tst.sh network_*`: see the Networking row in [tests.md](../engine/tests.md). In the others one process plays a side; rooms, net
players and peers from their prefabs play the other.
