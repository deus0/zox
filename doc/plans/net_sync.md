# Sharing like saving

Agreed 2026-12-29, built a step at a time, each looked over before the next. Steps 1 ([journals](../modules/networking.md#journals)), 2 ([trees](../engine/trees.md)), 3 ([sharing](../modules/sharing.md)), 4 ([near](../modules/sharing.md#whos-near)), 5 ([what moves](../modules/sharing.md#what-moves)) and 6 ([npcs](../modules/npcs.md#in-a-room)) are done. What it's for is in [design/networking.md](../design/networking.md), how [saves](../modules/saves.md) do it is what it follows.

**In short**
- A feature marks a component `Shared`, as it marks one `Saved` today, and a thing `Shared`. The engine sends it, keeps it up to date and removes it
- No feature writes a packet again. Npcs are the first to use it
- Saves already write a thing from memory. So a peer is one more place its journal goes, by the same code, moved to where both use it. The journals on disk stay as they are
- Every shared thing has an owner that simulates it. The others' copies lack what makes it run, a brain or gravity, so no system has to ask whose it is
- Each player is told only of what's near them. Someone who joins late is told in the same way, there's no second path
- If the host drops, a player it had already chosen takes over. The first host's save holds when they're back
- Only what changed is sent, block edits too. What changes a lot, a place, has a small packet of its own, sent only when the copy would guess wrong: about 11 bytes a second for an npc walking, 1 kB for a town
- Eleven steps, each landing alone with its test. No change to the core is needed to start
- What was decided is at the end

## What a feature writes

```c
zox_add(zox_id(StatValue), Shared);         // its definition: this value goes over the network
zox_add(zox_id(Position3D), Shared);
zox_add(zox_id(Position3D), SharedOften);   // it changes a lot: a small packet of its own

share(world, npc);                          // in its spawn: this one is shared, and its children that hold shared values
```

Systems aren't told of sharing at all: see [what only the owner's copy has](#what-only-the-owners-copy-has).

## Where it lives

A game's saves are written from memory: only the frames, the sync, compaction and the look back at what's committed touch a file. So a peer is **another place a tree's journal goes to**,
beside its file.

- **`src/_/trees`**, in core beside the IDs, as it belongs to neither (2026-12-29): writing and reading a tree, component values, IDs, links, structure and the notes of what changed. It was a move of saves' files
  (component.c, eligibility.c, tree/ but for compact.c, structure.c, the notes in journal.c), and what they write didn't change by a byte
- **`saves`** keeps the files: frames, sync, compaction, comparing with what's committed. It uses `trees`
- **`sharing`**, always built, new: the tags, the owner, copies, near, the numbers. It uses `trees` too, and knows nothing of files
- **`networking`** carries its bytes, and stays out of a build without net

Saves' own tests (tree, delta, structure, schema, component, prefab_remove, prefab_stress, eligibility) go on through files, so they cover what both use. Before the move one more: a fixed tree with fixed IDs
writes the same bytes as it did.

**What is opened up**: by step 2, but for the last two rows, which step 3 does. The names are what they were in saves, most are `trees_` now

| Before | Becomes |
|---|---|
| `Saved` asked for in `save_component_schema`, `save_tree_encode_node`, `save_tree_take_field`, `save_journal_dirty` | the tag is said by who writes: `Saved` for a file, `Shared` for a peer |
| `save_tree_put_path` and `save_tree_take_path_lookup`: a name of up to 255 bytes each time | a file as now, a peer a number (below) |
| `save_tree_put_id` and `save_tree_take_id`: 8 bytes, found by `resolve_entity_id` looking through every ID | a file as now, a peer the thing's number, found in an array. The ID goes once, as it comes |
| `save_journal_write_pending` encodes and writes to a file in one | encodes to memory. Who asked writes it |
| one journal is one tree, and its root can't be removed by an entry | a peer's has many: each entry says whose tree it's for, and a root can go |
| a tree is loaded with no parent, then `setup_character3` puts it in its realm (`pal_restore`) | the same for a shared one. This a kind still writes: an npc's few lines as its copy is `Loaded` |

**What trusts its input now, and can't from a peer**
- a link whose target is missing fails the whole load: here it waits. A target that never comes is dropped with its thing
- any prefab can be named and any `Saved` value set: here only shared ones, and only by the owner
- a fixed string is copied as it is, with nothing to say it ends: here it's ended. A place that isn't a number is refused
- a patch that fails half way leaves what it did, as the load then throws the tree away: here a journal that can't be read ends that connection
- the search for a prefab by its former name is for old files, and logs each one it misses: not for a peer.

Sizes, record codes and value lengths are checked already.

**Names as numbers** serve both. The first time a name is written it goes with a number, `name 12 is zoxel.realm_5.slime`, and from then on it's 12. No list has to be agreed on before,
so it works before a realm is made and for one made late. Every peer gets the names it hasn't had. The same entry would shrink saves' files, the component dictionary of
[saves.md](saves.md): not in this plan, as their format needn't change.

**Where it still differs from saves**
- No comparing with what was committed: a peer has no file to read back. A value set and set back is sent again, which is harmless
- One list of notes a thing for the file and one for the peers, as they're written at different times and a failed write keeps its own. Encoded once, then given to every peer that has the thing
- A peer that falls far behind has its waiting entries dropped and its things told again as they are

## The journal

Each connection has one, `NetJournal`, kept in order. Its entries are changes, and nothing is sent whole again once it's there.

| Entry | From saves | Holds |
|---|---|---|
| a tree comes | `trees_encode` | its number and ID, its owner, its prefab, what differs from it, slots it lacks, its members the same way |
| members come, move, go | `trees_encode_changes` | their numbers, their parent's |
| values, tags, links | `trees_encode_changes` | the thing's number, then the definition's number and its bytes, or the other thing |
| a tree goes | new | its number |
| a name | new | its number and the name |
| a block edit | new | its chunk's number, where in it, what it is now, its block data (0 to 255 bytes), if it's on |
| something said or asked | new | who by, what kind, its bytes. It happened once and leaves nothing to keep: a line of chat, a hit |

- A change is only noted as it's made and written once a send, so a value set five times between goes once, the last
- A thing is a whole tree from the start: an npc comes with its children and links, not in later steps
- saves' frame of 20 bytes is for a file cut short. A datagram has a length and a checksum already, so here it's a type and which byte of the whole its first is, as an entry can be bigger than a packet
- An entry goes once the other side has it, as there's no file to replay: a late joiner is told what is, not what was
- An entry about something not here yet waits for it and holds up nothing else
- The price of one order: a lost packet holds back what's behind it until it's sent again, 0.2 seconds or so. On a lan that's rare. It's why a big join goes a piece at a time

**Applying it** makes and parents things, which needs the world writable, so one immediate system at the frame's end (`zoxp_writable`), switched off until an entry arrives, as
`save_identify_system` is. While things only move none arrive, it stays off and there's no merge for it. A frame that has entries pays for one, step 3 measures it.

Finding rooms, joining, leaving and the realm's seed stay packets of `networking`, as the journal starts once both are in and have a world.

## What changes a lot

A place has a small packet of its own, outside the journal. It's asked for the same way, by a tag, and says which other component carries it on:

```c
zox_add(zox_id(Position3D), SharedOften);                           // only the newest counts, nothing is resent
zox_setv(zox_id(Position3D), SharedPack, shared_pack_place);
zox_set_link(world, zox_id(Position3D), SharedGuess, zox_id(Velocity3D));   // between two of them it goes on by this
```

**When one is sent.** The copy walks on by itself at the speed and heading it was last told. The owner keeps what it last sent (`SharedSent`: place, velocity, when), works out where that puts the copy, and
sends only when the real one is more than 25 cm or 20 degrees off it. Ten a second is the most, never the usual. So one that turned, stopped or was pushed is sent, and one that walks straight isn't.
As nothing is resent, one that moves is sent every 2 seconds even so. As it stops, that goes by the journal, and then nothing until it moves: physics' jitter stays inside the band, as with `SavedPlace`.
A thing with no `Velocity3D` (a door, a sign) has no guess: it's where it was last told. One that has it, a boat, needs nothing written for it.

**What's in it.** The packet says a chunk once, the one the player is in. A chunk is 16 blocks of a metre.

| Part | Bytes | |
|---|---|---|
| its number | 1 | each connection gives its own, the lowest free: a player has some 100 things near. 2 past 127. One is free again once the other side has heard that its thing went |
| which values are here | 1 | |
| its place | 3 | its chunk from the player's, 7 either way, in 1. Then x and z in a byte each: 6 cm |
| its velocity along the ground | 2 | heading to 1.4 degrees, speed to 10 cm a second |
| **walking** | **7** | |
| its height | 2 more | in the air, on landing, and in the one every 2 seconds. Else the copy's own feet find the ground, as its land is the same |
| the way it faces | 1 more | only when that isn't the way it goes: backing off in a fight |

A number inside its chunk's group was tried on paper and is worse: with so few sent, a group is mostly one thing, so the 6 bytes that say its chunk are paid each time, and walking into the next chunk needs a new number.

A packet costs 28 bytes before anything's in it, and 9 for its type, tick and chunk. So all of a peer's go in one each tenth of a second, a second one only past 1,200 bytes, and the tenth with nothing to say has none.

**Bytes a second for one npc**, worked out from the code and not measured. A villager strolls at 0.8 metres a second and goes straight half of the time, then bends its way for 2.6 seconds at up to half a
radian a second (`npc_look_around`): one is sent a second or so, with the 2 second one counted. Chased it runs at 2.4 and turns three times as hard: about 4 a second, which is a guess.

| | Its own | With its share of the packets, 100 near | Alone near a player |
|---|---|---|---|
| standing | 0 | 0 | 0 |
| walking a street | 7 | **11** | 44 |
| chased about | 28 | **32** | 180 |

A town of 100 all walking is **1.1 kB a second** for one client, where ten a second for each was 10. Alone it's the packet that costs, not the npc. The player beside it has one going out anyway
for the other player's place, and then it's 7.

**Where it's worse**
- **A jump** isn't on the ground, so height goes with it ten times a second: 90 bytes for that second. If many jump, the copy could fly the arc by itself from how it took off
- **Knocked back**: the copy hears of it a tenth of a second late, having walked on by then, and is eased back over about as long. It never shows a hit it wasn't told of
- **A crowd pushing**: small pushes stay in the band. A crush sends each up to ten times a second, 74 bytes, about what it was. Copies don't push each other, or they'd be pushed twice
- **A lost packet**: the copy walks on the old way until the next, 2 seconds at worst: 1.6 metres for a stroll, 5 for a run. Its own land stops it at a wall
- **Another height**: on a bridge where the way under it is as near, the feet could find the wrong floor. The one every 2 seconds puts it right
- 25 cm and 20 degrees are to be tried by eye. Half of that is sent about one and a half times as often

## Block edits in it

A block needn't be an entity: its chunk is one, and an edit is a change of that chunk. A chunk needs no ID, its place says which it is on every machine.

- **What differs from the seed** is kept with the chunk, `ChunkEdits`, one for each block, the last one only. A chunk that comes near is sent those. They're written in
  a file of their own beside its chunk's: that one has the whole octree now, and which of its blocks were edited can't be told from it without making the chunk again.
  Those of a realm saved before that aren't told
- **What goes** from chunks3/net: its packet, `NetVoxelOutbox`, `NetVoxelLog` (one list for the whole realm, searched through for each edit and each chunk made), and
  `NetVoxelsSent` for a late joiner
- **What stays**: water and dungeons aren't shared, as every machine makes them alike. A client sees its own edit at once, and sends it as an ask. The owner of the
  chunk decides, and its answer goes to everyone, who made it too, so two edits of one block end alike. They go in by the chunk's `VoxelNodeQueue`, marked as from the room. A chunk made again gets its
  edits again
- An edit of a block this build doesn't have is dropped, as it would crash
- **An edit for a chunk not there yet** waits for it by its place. The same place keeps a chunk's edits once it unloads in a realm with no
  file to write them to, as a client's, or they'd be lost there
- Doors go the same way: a switch is an edit too

## Who a thing is, and whose

- **Identity**: the `ID` saves give, 64 random bits. Any machine makes one without asking, and it stays the same through a change of owner and a save. An owner's
  number and a count would do too, but then a thing has two identities. With a million things the chance that any two match is about 1 in 37 million
- **Owner**: `OwnerLink`, from the thing to the peer that runs it. Today it's the
  host, or the player for their own character
- **Whose word counts**: a value is taken only from its thing's owner, asked in one place, `share_takes` (below, Cheating)

## What only the owner's copy has

A system runs on what its query matches. So what makes a thing simulated is a component, marked once on its definition as `OwnerOnly`:

```c
zox_add(zox_id(Npc), OwnerOnly);            // in ai, beside its definition: a brain is only where the npc is owned
```

`sharing` leaves those out as it makes another machine's copy, and nothing else. A system that never heard of sharing asks for `Npc` and doesn't find the copy. A copy has
`SteerTo` instead, what it was last told, and one system in `sharing` walks it on from there and moves it to that, as peers' bodies move now.

**When the owner changes**, `sharing` takes them off the old copy and puts them on the new one, as its prefab has them. An npc looks round afresh, its place, home, health and level
go on. One whose value matters (a shot's `Damage`) is sent with the handover, by the same writer asked for what's `OwnerOnly`: it's never marked `Shared` too, as then every copy would be told of it. An owner that vanished can't send it, so its shots are gone.

| Kind | Only its owner's copy has | Already right | Systems to change |
|---|---|---|---|
| Npc | `Npc`, `Jumper`, `Gravity3D` | all 12 systems of ai ask for one of the first two, and despawning asks for `Npc` | `ghost_hover_system` would pull against the steering: it asks for a new `Hovers`. The map's markers and villagers' clothes ask for `Npc` and should show on a copy: they ask for the kind |
| Which npcs there are | `NpcSpawnZone`, on the chunks of land owned here | a chunk without it spawns none | none |
| Shot | `Damage`, `DestroyInTime`, `Gravity3D` | `projectile_hit_system` asks for `Damage` | none |
| Item lying about | `OverlapEvent`, `Gravity3D` | nothing picks up a copy, it only turns | none. Its owner gives it to who touched it, an ask as hits are |
| Health | `StatRegen`, a new `Mortal` on health, `Damage` on what burns | regeneration and burning ask for theirs | `pre_death_system` asks for `Mortal`: a copy at 0 would die a second time, with its own drops and experience. `Dead` is shared, and `death_animation_system` follows that and not `DeathDirty` |
| Clock | nothing | every machine's runs on, and is set by the owner's | none |

A pal is an npc whose owner is its player. Its two systems that write its brain ask for `PalSummoned`, so that is `OwnerOnly` as well.

So no system needs a term that says "not shared". Five ask for something truer than they do now, and those are changed once, in the step that brings their kind.

**What a query doesn't cover** is a function called from elsewhere that writes to a copy: a sword here that lowers the health of an npc the host runs. The query matched the sword's
skill, which is ours. Harm goes through `change_stat_state`, so that's where a hit on a copy becomes an ask. Other writers of `StatValue` (a potion, a level) act on one's own character.

**Finding one that forgot**
- The note a change makes says who set it: `sharing` is applying what it was told, or it isn't. A shared value of a copy set at any other time was set here. It logs an error with the component and the
  thing, at the moment it's done, and counts it, in builds with tests. One error alone fails no test today, so `zox_tst_add_machines` has its tests fail on this count: every test of
  several programs then checks every shared component, those added later too. Place and turn are left out, as a copy is moved to them
- A value written in place without telling flecs isn't heard by that. The owner wouldn't send it either, nor a save keep it, so it's a bug already. For those, `network_lan_copies`: a copy of every kind
  the realm has, its owner silent, time run on, and its values read before and after. The kinds come from the realm's lists, so a new one is in it without being added
- No lint: most of these values are written through a function, which the registered query doesn't show

## What's sent, when, to whom

| On the definition | Meaning |
|---|---|
| nothing more | reliable and in order, sent when it changes |
| `SharedOften` | packed small and not resent, sent when the copy would guess it wrong, `SharedRate` a second at most (10 if not set). Once it stops changing its last value goes reliably |
| `SharedAll` | to everyone, near or not |

- **Near** is by chunk, as npcs spawn, with a chunk more before it's dropped so nothing flickers at the edge. A link from the peer to the thing says it has been told.
  Coming near sends the thing once, as an entry, then only its changes. Going away removes it. Joining is only that, with no links yet
- To whom is asked of the peers near the thing. Today a client knows only the host's address, so the host passes things on, inside `networking` and nowhere else
- A big join is spread out: only so many bytes wait for an answer at a time, the nearest first

**How far a thing is told** is what `SaveLod` does for a file: what's over the level is left waiting, and raising it sends what's newly wanted. There the level is the root's. Here each peer has
its own for each thing, so it'd be on the link from the peer to it, one link a level. One level is enough to start, there or not: npcs only live 2 chunks from a player, so there's none far away to tell
less of. Players would be the first with two, their name and place from anywhere and the rest from near.

**How a change is noticed**

| Way | Cost | For |
|---|---|---|
| `Dirty` of each component | nothing extra, but not every value has one, and each needs its own system | not used |
| an observer on set, as saves | runs on every set of that component, shared or not. Misses a value written in place without `zox_modified` | reliable values: health, a count, a link |
| compare with what was sent | 100 npcs, 2 values, 10 times a second: 2,000 small compares a second | `SharedOften` values, which physics writes in place |

**One observer** serves file and peers. It finds the tree's root by going up its parents, which is most of its work, then notes the change in the file's list, the peers', or both, by the tags on the
definition. Two observers would go up twice for each value that's both. Only `SharedOften` values keep a copy of what was sent. Comparing goes on the workers. The costs are worked out, steps 3 and 5
measure them.

## How each would look

| What | Under it |
|---|---|
| Transforms | `Position3D` and `Rotation3D`, `SharedOften`. A body here is steered to them, as peers' are now |
| Npcs | kind (its prefab), seed, home, level, place. The body is made again from its seed, as a loaded pal's is |
| Items lying about | the item's link, its count, its place. Its owner decides who picked it up |
| Health | `StatValue`, a child of its character |
| The realm's time | `ClockTime` on the realm, `SharedAll`, `SharedOften`, once in 5 seconds. Each clock runs on between |
| Block edits, doors | entries of their chunk, above |
| Chat | an entry said once. The journal already has the order and the resending, and a line is no longer cut to what a 64 byte packet holds. Its log, its cleaning and its limit on how often stay in logs/net |

A hit on something another machine runs is an ask, the same kind of entry. That's for the combat step, and until then it does nothing.
An item is asked for the same way: the first to ask its owner gets it, the owner says so once and the item goes, so two friends don't both have it. A player owns their own health, so a hit on one is asked of them.

## Steps

Each lands alone, with a headless test of several programs seen to fail first.

1. **The journal's way there**, done. In order, resent until it arrives, up to 1,200 bytes a packet. Reliable packets today can arrive in any order, are 64 bytes at most and are given up on after 25
   tries. Test: 1,000 numbered entries with some packets dropped on purpose. Chat moves to it, the first small user
2. **`src/_/trees`**, moved and opened up, done. Nothing sent yet. Test: saves' own, the same bytes for a file, and a tree written with numbers, taken away and read back from memory. Broken and cut
   ones are refused
3. **A tree comes, changes and goes**, done ([what differs from this plan](#step-3-as-built)): `share`, names, children, links, one observer, joining late, only its owner's word. Test: a bare tree on three machines, one of them late, a link that comes
   before its target, a value from a machine that isn't the owner refused, and one written to a copy caught
4. **Near**, done ([what differs](#step-4-as-built)). The host has land only round its own player now, so it keeps some round each peer too, which costs it memory and time for each. Test: a thing far from one client isn't there, and is once it comes near
5. **What changes a lot, and `OwnerOnly`**, done ([what differs](#step-5-as-built)): the small packet, the band, copies steered. Test: a thing that moves is where it should be on all, to within the band and how far it goes in a tenth of a second, and exactly there once it stops. One that walks
   straight is sent once in 2 seconds, counted
6. **Npcs**, done ([what differs](#step-6-as-built)). A client's chunks spawn none, the host's spawn round every player. Test: all agree who's there and where. A town measured. Its test is `network_lan_npcs`.
   A thing that comes goes through every link that waits for something: 55 ms for 1,000 things with 1,000 waiting. It's to be found by the ID it waits for
7. **Block edits**, done ([what differs](#step-7-as-built)), with `ChunkEdits` in a file of their own. Before the host drops, as who takes over must have them. Test: `network_lan_voxels` as it is, one joining late, a realm saved with the new file and opened again, and a door
8. **The host drops**, [below](#the-host-drops-step-8), done. Tests: `network_lan_host_left`, `network_lan_host_killed`, `network_lan_host_split`, `network_lan_host_npcs`, `network_edits_host`, `network_lan_host_unready`, `network_not_ready`, `network_edits_kept`
9. **Players' transforms move over**, and `zox_packet_transform` and the peer's own fields go. After npcs, so what works is replaced by what's proven
10. **The realm's time, items lying about**
11. **Health and hits**, with asks

`network_lan_chat` and `network_lan_voxels` are there already, so what moves over is held to what works today.

## Step 3 as built

What was found better on the way (2026-12-29), the rest of this page is as it was agreed:
- A thing's root is `SharedRoot`, not `Shared`: who writes a member goes through every definition marked `Shared`, and would go through a thousand things with them
- `share_kind` marks the prefabs a peer may have things made from
- An owner is the connection a copy came by. A client isn't told which client runs a thing, only that it's not its own: that's for step 8, the first to need it
- A peer asks to be told (`share_open`) once it has a world. Before, a realm's names would be nothing to it
- Sharing has observers of its own, not saves': 0.17 microseconds a value set, only once someone has joined. One for both would have either module know the other
- A tree's changes are one entry, members and values together, as `trees_encode_changes` writes them. Each peer's are written apart, as its numbers are its own
- Told on workers, a peer each, the frame after it's noted, not on the main thread: a main thread system there cost two merges a frame (tst `pipeline_syncs`)
- A number is free as soon as its thing's end is written, as what comes after it in the journal is read after it. Step 5's packets aren't in that order, so they need more
- A peer far behind keeps what's on its way, and is told the rest after it
- One mistake on a copy fails any test, not only those of several machines
- Not done: many members with an ID hold nothing shared and go all the same, and an ID given for sharing puts a member in its saved tree. Step 6 is the first to meet either

## Step 4 as built

- What a peer has been told is its numbers, as in step 3, not a link from it to each thing
- A peer looks itself, on its worker, and only as it comes to another column. No system goes through every thing for it
- Near is Euclid by columns, 3, and 4 for what it has already. A thing is in the chunk its `ChunkLink` says, there's no list of our own
- `SharedAll` is on the definition, as here, and it's the thing that goes to all: one with a `SharedAll` value goes whole, not that value alone. One level, as said above
- Not done: a copy a client sent has no chunk on the host, so it isn't passed on to other clients once they've a place. The step that brings players' things (9) gives it one, or marks it `SharedAll`

## Step 5 as built

- Only a place and a turn can be `SharedOften`, and a place goes on by `Velocity3D`. `SharedPack` and `SharedGuess` aren't there: nothing else moves, and one tag says it
- What was last said is kept once for a thing (`ShareOften`), not for each peer. One newly told of it has it said again, to everyone who has it
- A place is 4 bytes to 1.6 cm, from a point every 64 metres near the peer, not 3 from its chunk: it needs no chunk, so a thing in none can move too. Walking is 8 bytes, not 7
- A packet has no tick. It has a number of its own and where the journal was, as a stop goes by the journal and the two can overtake each other
- A copy goes on by itself for 5 seconds, not 2: with 3, one lost packet stood it still for a second (tst `sharing_moves_lost`)
- Networking has a kind of packet for it, of 1,200 bytes and never sent again. No change in the core
- Taking off what's `OwnerOnly` goes through a copy as it comes, and again as a member comes to it
- Measured, 30 npcs near 3 peers: [the cost](../modules/sharing.md#cost)
- Not done: npcs' copies are pushed there, and don't walk by the move every character has (`MoveDirection`, `FaceDirection`), so what asks for those doesn't know they walk. Step 6 has the first ones to try it on

**What players' own stream has already**, for step 9. It's 34 bytes ten times a second whether they move or not, 340 a second for each player, to each of the others (`zox_packet_transform`, `NetTick`, `NetPosition`, `NetRotation`)
- the same: a newest one that counts, a speed cap of 24 metres a second, closing 8 times a second on what's off, a jump at 16 metres. Those three numbers are in both and one goes with it
- its tick, its packet, those two components and `net_body_follow_system` go: `ShareOften`, `SteerTo` and `share_steer_system` do what they do. That one sets a body's velocity, sharing's pushes it
- a peer's place says who's near it (`share_place_system`), and is heard of by that stream alone. It'd come from its player's thing instead: a link from the peer to it
- the other way it's a client's thing that goes to the host and on to the others, which `SharedOften` does as it is: a copy is looked at as any thing is
- a player's body is `NoClip` there as two machines' land can differ. A copy keeps what its prefab has

## Step 6 as built

**What of an npc is shared** (2026-12-29), four definitions and nothing under it:

| What it is there | How it's known |
|---|---|
| its kind | the prefab it's made from, by a name that's the same on every machine (`npc_kind_named`) |
| its seed, its level | `NpcMade`, its seed and the levels it is over its kind's. Its town or region gives those as it spawns, so a copy needn't have either |
| its place and turn | `Position3D`, `Rotation3D`, as anything that moves |
| that it's dead | `Dead` |
| its name, its size and look, its clothes, what it holds, its greeting, its quest | worked out from its kind and its seed. None is sent |
| asleep, sitting | no npc is either yet: at night one stands by its bed. `Sleeping` is a player's. It gets `Shared` beside its definition the day an npc lies down |
| its brain, path, home, bed | never sent. `Npc` and `Jumper` are `OwnerOnly`, the rest isn't marked |
| its health, a swing, what it says | steps 11 and after: a copy is as healthy as its kind |

- `Seed` isn't shared itself: chunks, models, towns and much else have one, and `Shared` is said of a definition, not of who has it
- Another npc of a kind that was told of already is 78 bytes, the first 170 with the names it brings (tst `npc_copies`)
- **Saved trees don't grow**: an npc gets an `ID` and nothing under it does. It's in nobody's saved tree, its home chunk only links to it, so a realm's files are as they were. Tst `npc_copies` checks both
- One that's caught is there no more for the others: a pal goes with its player, step 9

**Where they live** (2026-12-29):
- A client's land spawns none: its chunks are never a `NpcSpawnZone` while its realm is `RunElsewhere` (`characters_can_spawn_system`, the one check, towns' elders and merchants come after it). Its room says that (`net_realm_elsewhere_system`)
- The host's land round each peer (step 4) is as good as its own player's: its chunks are zones by the nearest of any of them
- Each asks to be told as its land is there (`net_share_open_system`), so npcs are the first a game shares
- A copy hides past the near distance as an npc does, and is gone as its owner's is: at once, not faded
- A hit on a copy does nothing yet, nor does a ball: `damage_character`, `change_stat_state` and `capture_refusal` ask `share_is_copy`. Step 11 makes them asks
- Found on the way: one that settled by less than the band as it spawned was never said to rest, and its copies hung 30 cm up. At rest a centimetre off is said now

**How they walk** (2026-12-29):
- A character's copy is `WalksItself`: where it's to be by now is sharing's to say, `character3_steer_system` asks for it by `MoveDirection` and `FaceDirection`, no more than a stick can. Its own move does the rest,
  so its legs, its steps' sounds and its balance are as any other's (tst `npc_copies_walk`)
- It's `Running` as its owner's goes faster than a walk, and when it's a metre late, till it isn't
- One that floats, a jelly or a ghost, is `HeightItself`: it beats or hovers for itself, and its height is neither told nor corrected
- More than 3 metres late it's put there. Something is in its way that isn't in its owner's

**Doors**: a copy waited at a door its host's npc had opened, till step 7 shared them.

**Measured** (2026-12-29), an optimised build, a host and three clients, each on a network of its own on this machine. 70 npcs with bodies of boxes near them all, about 53 walking or fighting:

| | |
|---|---|
| joining, all 70 there | 0.5 seconds, 7 kB to each. The longest frame 52 to 67 ms |
| bytes a second to each, packets' headers too | 3.8 kB. 2.2 of it is its players', as before: npcs are 1.5 to 1.6 |
| a frame of the host | all threads together 28 to 32 ms of processor, 29 to 30 with nothing shared: the runs differ by more than sharing does |
| a frame of a client | 29 to 34 ms, 7 to 8 with none there: their bodies cost what they cost the host |

All ran at the 30 frames a second such a test has, so whether a full frame rate holds isn't said by this.
- About 10 fewer counted as moving on a client than on the host. Measured again the day after, with npcs going home at dusk, it wasn't so: 29.1 moving on the host and 29.4 on each client. 36 npcs came that time, not 70, so what it was isn't known
- **The waiting links' index isn't needed yet**: 70 came at once in one frame of 67 ms at most
- A saved realm was compared with npcs shared and not (zoxel, `player_game_saves_npcs`): no npc is in its files either way
- It crashed the host at first, 4 times of 4: `net_journal_receive_system` read a room's packets while another worker still put them in. It's after a barrier now, 3 runs of 3 went well (tst `network_journal`)

## Step 7 as built

In `chunks3/edits` (what's kept, and its file) and `chunks3/net` (what's told). What it holds is in [saves.md](../modules/saves.md#edits-files), how it's told in [networking.md](../modules/networking.md#whats-shared).

- **What an edit is** (2026-12-29): an act. A block placed or broken by anyone, a player, an npc, a turret or a blast, and a switch turned (a door, a gravity cube, a chest), with the block data the act sets.
  What only follows by a rule isn't told: water flowing, a fall, a door's other half. Each machine makes that for itself
- Acts of the world's own things are told by the host alone. On a client only a hit of a player of that machine breaks a block, in `block_damage_queue_system`
- **Kept by its place, not in the chunk**: an entity a place (`prefab_chunk_edits`), a child of the terrain, found by the place. So it's there while its chunk isn't, on a client too, which has no files
- **A chunk isn't asked for as it comes near**. The plan had it so, and it changed: who takes over from a host that drops must have every edit, and nobody can ask a host that's gone. So one who joins is told every place's, the nearest first,
  as the journal has room (agreed 2026-12-30)
- **A block is told by its ID**, as text, a map of those used at the head of each message. That stays right when a voxel is two bytes and the realms' orders differ ([unlimited_blocks.md](unlimited_blocks.md)). Numbering them once a
  connection would save some 15 bytes a message, and needs `trees_numbers` for things that aren't shared
- One of a block that's not in the realm here is left out and logged
- **Doors**: a switch is an edit of its base. It's done on the other machine by what switches it there, so its parts, light and sound come with it. A copy walks through it as its npc did (tst `network_lan_door`)
- A block broken on another machine takes its other parts here too, and drops nothing. Before, half a door stayed
- What two machines say of one block at once ends as the host's last word

**Measured** (2026-12-29 and 30), on this machine:

| | |
|---|---|
| an edit, alone in the file | 44 bytes, its block's ID and a checksum with it |
| 5,000 edits in a place | 25 kB, 5 bytes each. Written in 0.7 ms and read in 0.7 to 0.8 |
| one who joins a realm edited in 1,000 places | has them all in 0.04 seconds, over loopback |
| a block edited 200 times, with 2 others | never over 38 edits in the file, 22 at the end |
| merges a frame | 10, as before |

**Not carried**, each in the [todo](../todo/engine.md#networking): what a turret has learned, a sign's words, wares put in a shop, and who placed a block. That goes with step 9, with a player's identity that's the same on every machine: their number is another's on another

## The host drops (step 8)

Worked out and built 2026-12-30, on one lan only. How it works is in [networking.md](../modules/networking.md#when-the-host-drops).

- **Who**: the lowest peer number still there. Numbers count up, each who joins gets one more than the highest there, so the lowest has been in the room longest.
  Everyone has the same list already, the peers they're told of, so nothing is voted on
- **What each knows before**: the address of every other, as the host sees it. It comes with the peer (`zox_packet_peer`). One on the host's own machine
  is told as that, and each puts the address they know the host by. They ping each other every 5 seconds, so firewalls between them are open both ways by then. The room's id and its
  number come with the welcome
- **When**: at once if the host says it's leaving, after 15 seconds of silence if it vanished. The lowest takes over. The next waits 4 seconds more for its word, then does it itself, and so on.
  One left alone takes over too, so nobody is ever without a host
- **How the others go on with it**: it keeps its socket, a client's is on a host port from the start, so everyone knows where it is and the menu finds the room there. It tells each of the
  list once a second, who join it as one joins any host, and keep their numbers and bodies
- **Two hosts at once**: one who took over keeps telling those it doesn't hear, the old host too. Of two the earlier one goes on, so the first
  host always does while it runs, as it has the save. A room's number says which host is earlier, `[how many before][who took over]`, so no two are the same. Any other member tells a later host too. The later one:
	- tells its own players where the room is, and joins it with them
	- asks the earlier host for what was built since the split, so it isn't lost
	- so a lan that splits goes on as two, and is one again when it's joined (tst `network_lan_host_split`)
- **The old host is back**: it joins from the menu as anyone does, or hosts its save again, which is another room
- **What the new host has**: its own player, every block edit, and the npcs it had copies of. Those get their brain back, and their home, so their chunk doesn't make them a second
  time. One whose home isn't loaded goes and is made there again
- **What's lost**: what the host did in its last moments and nobody heard. The npcs that were near others only, and those killed before, are made from the seed again. Npcs' health and who
  they were after. How things were in between is as each last heard of it
- **What it saves**: a realm of its own in `<seed>_<room id>`, from the takeover on, beginning with all it has then (decided and built 2026-12-30). Never the player's own realm of that seed, never joined to the first host's save.
  Players' characters saved on their own machines is a piece of work of its own
- **Not ready**: one whose game is still loading is passed over
- Tests, three machines: the host killed, the host leaving and joining again, a lan split in two and joined, and the npcs of a host that's gone

## Several hosts, later

Not planned here, only not shut out. Changing owner is changing `OwnerLink`.
- **A region handed over**: the old owner sends the last values reliably, then the new owner and a count of how often it has changed hands. The new one starts only then, so
  nothing is run twice
- **An owner that vanishes**: the next for that region takes it, as in step 8. What it did in its last moments is lost
- **Two that disagree**: the higher count holds. If it's the same, the first host's word

**Players host the areas they're in, the main host alone has the save files** (2026-12-29, later). Nobody then has to keep land round anyone else.
- An area's owner sends the main host each `Saved` change of its things and each edit of its chunks, whoever is near. It keeps each until the host says it's written, which isn't the same as heard
- Those changes are written as for a file, with full names and IDs. The host adds them to the thing's journal without having the thing in its world
- It writes a chunk's edits without having the chunk, so they're in a file of their own, added to like a journal (step 7)
- **In the way of it in steps 1 to 4**: nothing, if three things are kept to. A journal is between any two machines, on the peer and never "the host's" (1). Who writes a tree says for which tag and in which
  form (2). The land kept round a peer is one component on the peer, that nothing else counts on, so it can be taken off (4)

## Cheating, later

It's friends' games for now, so nothing is built against it and none of the steps are for it. There's room: whether a received change is taken is asked in **one place**, `share_takes(world, from, thing, definition)`.
Today it takes what comes from the thing's owner and nothing else, which is what keeps two machines from disagreeing. These would go in there, with no feature or packet touched:
- **Trust is a level**, not a yes or no: `TrustLevel` on a player, and on a definition the least it needs, as `SaveLod` is on a root and on a definition. None on a definition needs none. The two are compared.
  A change from someone below it isn't thrown away: it's an ask to a host trusted enough, which decides. Items, money, health, experience and who won would need the most. Friends start with full trust
- a block edit in reach of who made it, and a player's part looked over by a host trusted enough
- how much one may make or ask for in a second

## The core

Nothing in flecs. One thing in src/_ may be needed, and would be asked for with numbers: `resolve_entity_id` looks through every ID in the world. It's used once for each member
made, an npc's children too, and everything after goes by number. If step 6 shows it's slow, it needs an index.

## Decided 2026-12-29

- Saves' random `ID` is the shared identity
- A split lan is two worlds. The first host's save holds after
- Players' transforms move over after npcs
