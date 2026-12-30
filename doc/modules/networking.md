# Networking

Players in one room on a lan, a host and those who joined, over udp. What playing together should be is in
[design/networking.md](../design/networking.md), what's left to build in the [todo](../todo/engine.md#networking).

## Modules

`networking` carries packets and knows rooms and who's in them, no game code. What a module shares is in a `net/` sub module of its own, built on
it. `bash bsh/build.sh <game> --nonet` builds without any (`zox_disable_net`).

| Module | Holds |
|---|---|
| [networking](../../src/networking) | sockets, packets, reliable packets, registered packet types, rooms, finding, joining and leaving them, peers and where each is |
| [games/net](../../src/games/net) | a hosting player's room opens as its game plays, each who joins is sent the realm's seed and height, a client's game loads it, the game's end leaves |
| [huds/net](../../src/huds/net) | the Multiplayer menu, the host pick, the pause menu's room label, the players in the room |
| [chunks3/net](../../src/chunks/chunks3/net) | block edits, those [chunks3/edits](../../src/chunks/chunks3/edits) keeps |
| [controllers/net](../../src/controllers/net) | a player's character streamed, where one who joins spawns, the peers' bodies, land round each peer in a host's room |
| [logs/net](../../src/logs/net) | chat |
| [sharing/net](../../src/sharing/net) | what [sharing](sharing.md) tells and hears, in each connection's journal |

## Entities

| Entity | Prefab | What it is |
|---|---|---|
| Room | `net_room` | a host's: its socket, a random `NetRoomId`, its `ZoxName` (the realm's) |
| Net player | `net_player` | a client's: its socket, a host connection child, the rooms it found (`NetRoomsFound`), `NetJoined` once welcomed |
| Peer | `net_peer` | another player in the room, a child of the room or net player: `NetPeerId` (0 the host's), its `Seed`, `NetPosition`, `NetRotation`. It has the address the host knows it by |
| Body | `net_body` | a character standing in for a peer (`NetBodyLink`, `NetPeerLink` back: it goes with its peer) |

A player and its room or net player link each other with `NetLink`, and what it streams is `NetTransformLink`. In a game the room or net player is a
child of the realm, so it goes with it. `net_room_of(world, player)` is the room a player is in, a split screen's second player too, who has no
`NetLink`. `net_peers` lists its peers.

## Finding a room

The Multiplayer menu's net player asks who's hosting once a second (`net_send_discover`), at each of the 8 host ports from 12346. A host answers with its
room's id, name and how many are in it. One not heard from for 3.5 seconds leaves the list.

It asks at 255.255.255.255, at each network's own broadcast address ([broadcast.c](../../src/networking/fun/broadcast.c)) and on loopback. The first
alone isn't enough: the system sends it out of one network only, the one with the way out, so with a vpn on it never reached the lan. A host heard
at two addresses is one room by its id, and the first address is kept.

The host's port is udp, the first free of 12346 to 12353: a firewall there has to let those in, or nobody finds the room.

## Joining and leaving

1. A room's row sends a join with a character seed of the player's own
2. The host makes a peer of it and welcomes it with its id, the room's id and a hash of the packet types: a client of another build doesn't join. It's told of the
   host and the others, they of it, and games/net sends it the realm
3. The client's game makes the realm from its seed, with no folder, so nothing of it is saved there unless it [takes the room over](#when-the-host-drops). Its character spawns where the host's is
4. A client leaving says so, and the host tells the rest. A host closing its room tells everyone, and the [next one hosts it](#when-the-host-drops). Both are said three times, as the socket closes after
5. One not heard from for 15 seconds has left (`zox_net_peer_timeout`), by `zox_net_clock`: a stalled frame moves that a quarter second at most, so a slow
   load drops nobody
6. One that joins again while the host still has it (its network was out, or its program ended and it's back at the same port) is a new peer there with the same id: each join has a number of its own, so the
   two sides' journals begin together. A client's journal with its next host begins as it's welcomed

**In a room time goes on** (2026-12-30), with a window minimised or the pause menu open: the host's npcs walk and its room is answered, who joined follows along. Alone both stop it, as before.
The menu is over a world that runs, and its player's character stands in it: npcs see it and it can be hit. A host with nobody in its room is in a room too. A leaving host's world runs on as it saves, all of
its journals written in one frame.
`net_keeps_time_system` ([keep_time.c](../../src/sharing/net/sys/keep_time.c)) is the one place that decides it, by there being a room (`NetRoom`) or one it's in (`NetJoined`): it puts
`KeepsTime` on the app and its realm or takes it off, so no way out of a room has to remember. Minimised, a program draws nothing and rests to 60 frames a second, alone too.

## When the host drops

The room goes on with one of its players ([takeover.c](../../src/networking/fun/takeover.c)), whether the host said it leaves or was silent for 15 seconds.

- **Who**: the peer with the lowest `NetPeerId`. One who joins gets one more than the highest there, so that's who has been in the room longest, and everyone knows it already. The next in line waits
  4 seconds for each one before it, then does it itself. One that's left alone does too
- **Where**: a peer is told with its address, so each client has everyone's. A client's socket is on a host port from the time it browses, and stays when it hosts, so the menu finds the room there.
  Clients send each other a packet every 5 seconds (`zox_packet_fellow`), so firewalls between them let the next host's in
- **How it says so**: `zox_packet_hosted`, once a second to everyone of the room it doesn't hear, the old host too. A client whose host is gone or quiet for 3 seconds joins it as one joins any host. Its peers, their bodies and
  its own number stay
- **In place**: the net player becomes the room, the same entity with the same `NetRoomId`. `NetRoomTurn` says which of the room's hosts it is, 0 the first
- The old host's connection is `NetHostGone` for a frame before it's deleted. [Sharing](sharing.md#when-the-owner-is-gone) takes what came by it on the new host, `RunElsewhere` goes from the realm, and it streams land round its
  peers as a host does
- An edit of a client's that the old host never said is asked of the new one (`chunk_edit_unheard`)

**Two hosts at once**, when some couldn't hear a host that's still there. They hear of each other by the same packet, and the earlier one goes on, so the first host
always does while it runs, and the world is its save's. Any other member tells a later one where its host is too. The later one tells its own players where the room is and is a client again: its npcs go,
and each block edit made with it since is asked of the earlier host.

So a player whose network was out for a while is back with the host, and a host that was out has everyone back, with what they built meanwhile. A host whose program ended joins from the menu as anyone does.

**Lost**: what the host did in its last moments and nobody heard. Npcs that weren't near the new host, and those killed before, are made from the seed again. Npcs' health, and who they were after.

**Whose save it is after** (2026-12-30): the first host's has all till it went. From then on the next host's realm has a folder of its own, `<saves>/<seed>_<room id>/` ([games/net](../../src/games/net/fun/_.c)). It's never the
player's own realm of that seed, and is never joined to the first host's save.

- It begins with what the new host has then: every block edit, the chunks they changed, the time of day, its character and its pals. So it has what was built before too
- The load menu has it as a realm of its own, "taken over" after its name (`taken` in realm.txt)
- If the room goes back to an earlier host, the folder is still written for as long as the player is in the room, and it goes on in it when they host again. Joining the same room later and taking it over goes on in it too:
  what was built there alone is put back in the world and told to everyone. The player's character is then the one they have, not the one saved there
- `FolderBegun` on the realm is what each module that saves begins by ([saves.md](saves.md#a-realm-that-gets-a-folder-as-it-runs))

A player is told by a toast (`NetNews` on them, huds/net) that they host and that it's saved, or that it couldn't be.

**One who isn't ready is passed over**: a client whose game is still loading has nothing to host (`NetNotReady`, games/net). It waits, the next one hosts 4 seconds later and it goes on with that one. If nobody does and it hasn't
heard of a realm yet, it's back at the rooms' menu. With a realm it's alone in, it hosts once its game plays.

**Addresses**: the players in a room know each other's, as the next host needs them. Fine among friends, to look at again before strangers can join (2026-12-30).

## Packets

A packet is 64 bytes at most (`zox_packet_max`), a journal's or a loose one 1,200, its first byte its type ([dat](../../src/networking/dat/_.c)). `PacketWriter` and `PacketReader` write and read it,
little endian. A read past its end gives 0 and clears `ok`, so a reader checks `ok` before it uses anything.

| | Reliable | The rest |
|---|---|---|
| Which | join, welcome, a peer came or left, the realm, block edits | transforms, asking for rooms and the answers, pings, goodbyes |
| Promise | arrives and is handled once | none: the next one replaces a lost one |
| Order | **none**, a later one can be handled first | an older transform than the last is dropped, by its tick |
| How | sent every 0.2 s till it's acked (`ReliableQueue`), a repeat dropped by its number (`NetReceived`, the last 64) | sent once |
| Given up | after 25 sends, 5 seconds, with a warning in the log. Whoever sent it isn't told | |

`packet_recieve_system` puts what comes in the room's or net player's `PacketQueue`. It's there to handle for one frame (`zox_packet_queue_process`), then gone.

## Journals

What has to come in order, whole and for certain goes in a connection's journal (`NetJournal`), [fun](../../src/networking/fun/journal.c) and [sys](../../src/networking/sys/journal.c). It's on the connection, a peer in a
room or a client's host connection, so any two machines can have one. A client's other peers have none: they're heard through the host.

- `net_say(world, connection, by, type, data, size)` puts in something said once: who by, a type registered like a packet's, and up to 64 kB of the module's own
- on the other side `net_next_entry` goes through the entries that came, in a system over `NetEntries` and `NetJournalHeard`. Each is there for one frame. The kinds
  are in [dat](../../src/networking/dat/_.c): `zox_net_entry_said`, and `zox_net_entry_shared` for [sharing's](sharing.md)
- what's put in within a frame goes together. It's one run of bytes, cut where a packet is full: many small entries share one and a big one takes several
- the other side answers with how many bytes it has. What's lost is sent again after 0.2 seconds, with all that came after it, for as long as the connection is there. So
  a lost packet holds up what's behind it
- 16 packets at most are out unanswered
- what came is taken out of the room in `zoxp_queue_process`, after a barrier: the room's packets are put in it by another worker than its connections'. A system in `zoxp_update` reads it the frame after

## Loose packets

What only counts as it is now, and is more than 64 bytes, goes in a [loose packet](../../src/networking/fun/loose.c) of a connection: once, never again, in any order. `net_put_loose` puts one in, up to 1,195 bytes, and on the other side
`net_next_loose` goes through those that came, there for one frame.

Each says where its connection's journal was as it was put in. `net_entry_place` says where an entry that came ended. So one that's older than what the journal has said since is known, and left. Only [sharing's](sharing.md#what-moves) go this way: another module's would need a kind first.

## What's shared

| What | Who says how it is | How |
|---|---|---|
| Where a player is, faces, and whether it stands on the ground | the machine that plays it | 10 a second, a client's to the host, who sends it on. A body closes on it by its velocity, goes through terrain (`NoClip`, as two machines' land can differ) and is put there if it's 16 metres off |
| A player's looks | everyone, from its character's seed | its body and name come out the same. It wears a new player's clothes, not what it has on |
| The land | everyone, from the realm's seed and height | nothing but those is sent |
| Block edits | the host | by journal. A block placed or broken and a switch turned (a door, a gravity cube, a chest). A client's goes to the host, who does it and tells everyone, the one who made it too: two of one block end as the host's |
| Chat | the host | by journal, sent on as the peer it came from, whoever it says it is. Its limit, cleaning and window are in [logs.md](logs.md#chat) |
| Who's in the room | the host | Tab held, or a gamepad's Select (`ActionPlayers`), lists them |

Every terrain keeps its edits, the last of each block, by its chunk's place (`ChunkEdits`, [saves.md](saves.md#edits-files)). One who joins is told them all, the nearest first, and a chunk made again has them put back.
- What an npc, a turret or a blast does to a block the host tells. On a client only its own player's hits break one
- What follows by a rule isn't told, each machine makes it: water flowing, what stood on a broken block, a door's other half
- Whether a peer's edit is taken is one function's to say, `edits_takes`: any is
- A realm saved before 2026-12-30 shows its old edits to the host only

Not shared, each machine has its own:
- npcs, fights, health and items, worn, carried or dropped
- the time of day and the weather
- a sign's words, what a turret has learned, the wares in a shop, and who placed a block
- the second player of a split screen: others see and hear only the first, and what the second says comes under the first's name

## Sharing something

A thing that's there for everyone: [sharing.md](sharing.md). Something said once, that's all of it: register a type, keep it on a tag of yours (`NetSaidType`) and `net_say` it, as [chat](../../src/logs/net/fun/say.c) does. With packets of its own:

1. `zox_packet_x = zox_net_register_packet("x", reliable)` as your module is imported. Its id is its order, so every program of a build has the same
2. Send: `packet_writer_reliable(zox_packet_x)`, `packet_write_*`, then `net_send_reliable_from(world, room, address, port, &w)`. A host sends to each of `net_peers`, a
   client to its `net_host_connection`
3. Receive: a system over `PacketQueue` takes the ones of your type in `zox_packet_queue_process`. Read the type, then the number if it's reliable, then yours, and check `ok`
4. Check who sent it before you believe it: `net_peer_at` on a host, `net_endpoint_is` with the host connection on a client. An id in a packet is only what the sender says
5. A host sends on what the others should have
6. One who joins late: mark each peer as sent with a tag, as `NetRealmSent` does

[The realm's](../../src/games/net/_.c) is the smallest.

## Good to know

- Two programs on one machine find each other over loopback, which hides what goes wrong between two machines. That's why a test's each have one of their own
- A reliable packet isn't ordered, a journal is, and neither waits for the other. What needs an order carries it, or doesn't depend on it: the realm can come before the welcome, a move before its peer
- A peer spawned this frame isn't a child of its room till the frame's end, so `net_peers` doesn't have it yet
- A packet handled in the wrong frame is lost for good, as it was acked when it came. A system that can't use it yet has to keep what it needs of it
- A host with no character yet, or a client that's loading, pings once a second. The 15 seconds run on otherwise
- Rooms are for 32 peers (`zox_net_peers_max`): a host lets more in, but what goes to each of `net_peers` goes to 32
- `net_drop(world, connection)` ends one from this side: a host's peer is told it's out and the others that it left, a client leaves
- `--net-lose <n>` loses n of 100 packets, `--net-port <n>` moves the ports, so two sets of programs on one machine don't meet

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

A test whose host dies has `killed` in its row: the host calls `zox_tst_host_killed`, and the others wait for each other with `zox_tst_meet_from("step", 1)`. `zox_tst_host_silent` spares a client the 15 seconds.

They check data only at 30 frames a second, so none draws or plays anything (`network_pair` has a window and no cap, as a game's menus come with its shaders). Each has the least of a world too, tiny, flat, its land past the player at the coarsest and
with no npcs (`machines_least` in machines.sh), so several fit on a PC. A test that needs one of those asks for it in its row, `npcs` or `hills`.

`network_pair` is the whole game, a host in a game and a client joining from the menus. It draws, so it's run by hand and in no suite. Both use seed 666 by default (`zox_tst_seed`
overrides it), so their terrain isn't another test variable. Each block placement waits for its target chunk and VoxelNodeQueue: advancing without
queueing an edit on a slow client left the host waiting for a packet that was never sent, and the client waiting for the host's answer.

`bash bsh/tst.sh network_*`: see the Networking row in [tests.md](../engine/tests.md). In the others one process plays a side; rooms, net
players and peers from their prefabs play the other.
