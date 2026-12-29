# Sharing like saving

Proposed 2026-12-29, not agreed yet, nothing of it is built. What it's for is in [design/networking.md](../design/networking.md), how [saves](../modules/saves.md) do it is what it follows.

**In short**
- A feature marks a component `Shared`, as it marks one `Saved` today, and a thing `Shared`. The engine sends it, keeps it up to date and removes it
- No feature writes a packet again. Npcs are the first to use it
- Saves already write a thing from memory. So a peer is one more place its journal goes, by the same code, moved to where both use it. The journals on disk stay as they are
- Every shared thing has an owner that simulates it. The others' copies lack what makes it run, a brain or gravity, so no system has to ask whose it is
- Each player is told only of what's near them. Someone who joins late is told in the same way, there's no second path
- If the host drops, a player it had already chosen takes over. The first host's save holds when they're back
- Only what changed is sent, block edits too. What changes a lot, a place, has a small packet of its own: 8 bytes for an npc walking, 10 kB a second for a whole town
- Eleven steps, each landing alone with its test. No change to the core is needed to start
- To decide: the three questions at the end

## What a feature writes

```c
zox_add(zox_id(StatValue), Shared);         // its definition: this value goes over the network
zox_add(zox_id(StatValue), SharedTrusted);  // only a trusted host's word counts for it
zox_add(zox_id(Position3D), Shared);
zox_add(zox_id(Position3D), SharedOften);   // it changes a lot: a small packet of its own

share(world, npc);                          // in its spawn: this one is shared, and its children that hold shared values
```

Systems aren't told of sharing at all: see [what only the owner's copy has](#what-only-the-owners-copy-has).

## Where it lives

A game's saves are written from memory: only the frames, the sync, compaction and the look back at what's committed touch a file. So a peer is **another place a tree's journal goes to**,
beside its file.

- **`saves/trees`**, a sub module of saves: writing and reading a tree, component values, IDs, links, structure and the notes of what changed. It's a move of files that are there
  (component.c, eligibility.c, tree/ but for compact.c, structure.c, the notes in journal.c), and what they write doesn't change by a byte
- **`saves`** keeps the files: frames, sync, compaction, comparing with what's committed. It uses `trees`
- **`sharing`**, always built, new: the tags, the owner, copies, near, the numbers. It uses `trees` too, and knows nothing of files
- **`networking`** carries its bytes, and stays out of a build without net

Saves' own tests (tree, delta, structure, schema, component, prefab_remove, prefab_stress, eligibility) go on through files, so they cover what both use. Before the move one more: a fixed tree with fixed IDs
writes the same bytes as it did.

**What has to be opened up**

| In the code now | Becomes |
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
- the search for a prefab by its former name is for old files, and logs each one it misses: not for a peer. How much one may make in a second has a limit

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
| a tree comes | `save_tree_encode` | its number and ID, its owner, its prefab, what differs from it, slots it lacks, its members the same way |
| members come, move, go | `save_journal_encode_structure` | their numbers, their parent's |
| values, tags, links | `save_journal_append_batch` | the thing's number, then the definition's number and its bytes, or the other thing |
| a tree goes | new | its number |
| a name | new | its number and the name |
| a block edit | new | its chunk's number, where in it, what it is now, its block data (0 to 255 bytes), if it's on |
| something said or asked | new | who by, what kind, its bytes. It happened once and leaves nothing to keep: a line of chat, a hit |

- A change is only noted as it's made and written once a send, so a value set five times between goes once, the last
- A thing is a whole tree from the start: an npc comes with its children and links, not in later steps
- saves' frame of 20 bytes is for a file cut short. A datagram has a length and a checksum already, so here it's a type and a sequence number
- An entry goes once the other side has it, as there's no file to replay: a late joiner is told what is, not what was
- An entry about something not here yet waits for it and holds up nothing else
- The price of one order: a lost packet holds back what's behind it until it's sent again, 0.2 seconds or so. On a lan that's rare. It's why a big join goes a piece at a time

**Applying it** makes and parents things, which needs the world writable, so one immediate system at the frame's end (`zoxp_writable`), switched off until an entry arrives, as
`save_identify_system` is. While things only move none arrive, it stays off and there's no merge for it. A frame that has entries pays for one, step 3 measures it.

Finding rooms, joining, leaving and the realm's seed stay packets of `networking`, as the journal starts once both are in and have a world.

## What changes a lot

A place or a turn has a small packet of its own, outside the journal. It's asked for the same way, by a tag:

```c
zox_add(zox_id(Position3D), SharedOften);           // only the newest counts, nothing is resent
zox_setv(zox_id(Position3D), SharedPack, shared_pack_place);
```

| `SharedPack` | Bytes | Exact to |
|---|---|---|
| a place | 4, within its chunk, 10 bits a side | a 1024th of the chunk's side: 3 cm if that's 32 m |
| a turn | 1, its heading | 1.4 degrees. One that tips over needs all of it, 4 |
| as it is | its size | |

- **A packet**: type 1, tick 2, then for each chunk its place 6 and how many 1, then for each thing its number 2, which of its values are here 1, and the values. Which value is which bit is the
  order of the thing's `SharedOften` definitions, the same on both sides. No names
- **An npc walking** is 2 + 1 + 4 + 1 = **8 bytes**, against 32 as it is in memory
- A UDP packet costs 28 bytes before anything's in it. So all of a peer's go together, and a new packet starts only past 1,200, which any network takes in one piece
- One that names a thing the journal hasn't brought yet is passed over: the next is a tenth of a second away
- **Standing still** isn't still: physics jitters. As `character_save_system` does with `SavedPlace`, a value goes only once it's moved past a band from what was last sent (`SharedSent`), here
  2 cm or 2 degrees, to be tried by eye. As it stops, its last one goes by the journal, so a lost packet leaves nothing wrong

**A town, worked out and not measured**: at most 4 npcs a chunk over 25 columns of chunks, 100 npcs, 10 times a second for one client.

| | A tick | A second |
|---|---|---|
| all walking, as in memory | 3,200 bytes and 3 packets | 33 kB |
| all walking, packed | 100 x 8, 25 chunks x 7, 3 and 28: 1,006 bytes, 1 packet | **10 kB** |
| none walking | nothing | nothing |

## Block edits in it

A block needn't be an entity: its chunk is one, and an edit is a change of that chunk. A chunk needs no ID, its place says which it is on every machine.

- **What differs from the seed** is kept with the chunk, `ChunkEdits`, one for each block, the last one only. A chunk that comes near is sent those. They're written into its
  chunk file as a section of their own: a file has the whole octree now, and which of its blocks were edited can't be told from it without making the chunk again. A saved realm's old edits
  then reach clients too, which they don't today
- **What goes** from chunks3/net: its packet, `NetVoxelOutbox`, `NetVoxelLog` (one list for the whole realm, searched through for each edit and each chunk made), and
  `NetVoxelsSent` for a late joiner
- **What stays**: only a player's edits are shared, as water and dungeons are made alike by every machine. A client sees its own edit at once, and sends it as an ask. The owner of the
  chunk decides, and its answer goes to everyone, who made it too, so two edits of one block end alike. They go in by the chunk's `VoxelNodeQueue`, marked as from the room. A chunk made again gets its
  edits again
- **New**: the owner checks an edit is in reach and its block exists. Nothing does today
- **An edit for a chunk not there yet** waits for it by its place. The same place keeps a chunk's edits once it unloads in a realm with no
  file to write them to, as a client's, or they'd be lost there
- Doors go the same way once opening one goes through the queue. Today it's set straight on the chunk, which nothing hears

## Who a thing is, and whose

- **Identity**: the `ID` saves give, 64 random bits. Any machine makes one without asking, and it stays the same through a change of owner and a save. An owner's
  number and a count would do too, but then a thing has two identities. With a million things the chance that any two match is about 1 in 37 million
- **Owner**: `OwnerLink`, from the thing to the peer that runs it. Today it's the
  host, or the player for their own character
- **Whose word counts**: a value is taken only from its thing's owner. A `SharedTrusted` one is taken only from a trusted host, whoever the owner is

## What only the owner's copy has

A system runs on what its query matches. So what makes a thing simulated is a component, marked once on its definition as `OwnerOnly`:

```c
zox_add(zox_id(Npc), OwnerOnly);            // in ai, beside its definition: a brain is only where the npc is owned
```

`sharing` leaves those out as it makes another machine's copy, and nothing else. A system that never heard of sharing asks for `Npc` and doesn't find the copy. A copy has
`SteerTo` instead, the place it was last told, and one system in `sharing` moves it there, as peers' bodies move now.

**When the owner changes**, `sharing` takes them off the old copy and puts them on the new one, as its prefab has them. An npc looks round afresh, its place, home, health and level
go on. One whose value matters (a shot's `Damage`) is marked `Shared` too and is sent with the handover. An owner that vanished can't send it, so its shots are gone.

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
| `SharedOften` | packed small and not resent, at `SharedRate` a second (10 if not set). Once it stops changing its last value goes reliably |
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
| Health | `StatValue`, `SharedTrusted`, a child of its character |
| The realm's time | `ClockTime` on the realm, `SharedAll`, `SharedOften`, once in 5 seconds. Each clock runs on between |
| Block edits, doors | entries of their chunk, above |
| Chat | an entry said once. The journal already has the order and the resending, and a line is no longer cut to what a 64 byte packet holds. Its log, its cleaning and its limit on how often stay in logs/net |

A hit on something another machine runs is an ask, the same kind of entry. That's for the combat step, and until then it does nothing.

## Steps

Each lands alone, with a headless test of several programs seen to fail first.

1. **The journal's way there.** In order, resent until it arrives, up to 1,200 bytes a packet. Reliable packets today can arrive in any order, are 64 bytes at most and are given up on after 25
   tries. Test: 1,000 numbered entries with some packets dropped on purpose. Chat moves to it, the first small user
2. **`saves/trees`**, moved and opened up, nothing sent yet. Test: saves' own, the same bytes for a file, and a tree written with numbers, taken away and read back from memory. Broken and cut
   ones are refused
3. **A tree comes, changes and goes**: `share`, names, children, links, one observer, joining late, only its owner's word. Test: a bare tree on three machines, one of them late, a link that comes
   before its target, a value from a machine that isn't the owner refused, and one written to a copy caught
4. **Near.** The host has land only round its own player now, so it keeps some round each peer too, which costs it memory and time for each. Test: a thing far from one client isn't there, and is once it comes near
5. **What changes a lot, and `OwnerOnly`**: the small packet, the band, copies steered. Test: a thing that moves is where it should be on all, to within what its bytes can say and how far it goes in a tenth of a second,
   and exactly there once it stops
6. **Npcs.** A client's chunks spawn none, the host's spawn round every player. Test: all agree who's there and where. A town measured. `network_lan_copies` starts here
7. **Block edits**, with `ChunkEdits` in the chunk's file. Before the host drops, as who takes over must have them. Test: `network_lan_voxels` as it is, one joining late, and a saved realm's old edits
8. **The host drops**, below
9. **Players' transforms move over**, and `zox_packet_transform` and the peer's own fields go. After npcs, so what works is replaced by what's proven
10. **The realm's time, items lying about**
11. **Health and hits**, with asks

`network_lan_chat` and `network_lan_voxels` are there already, so what moves over is held to what works today.

## The host drops (step 8)

- **Who**: the host keeps a list of who's next, the longest in the room first, and sends it whenever it changes. So everyone has the same list before it's needed, and
  nothing is voted on
- **Agreeing**: each client is sent the others' addresses and pings them now and then, so it's known early who can be reached, firewalls included. Once the host is
  silent for 15 seconds they turn to the next on the list, who takes over only if it can't hear the host either. Every takeover raises a number that goes in each packet, and
  the higher one holds. If the lan splits in two, each half goes on alone
- **What it must hold already**: the realm's seed and time, and every block edit, near or not, also those from before the room opened: each chunk's `ChunkEdits`. Also everything shared that a save would keep, so the next in line is told of those however far. Other npcs come back from
  their chunk's seed
- **What it saves**: today a client saves nothing. On taking over it writes the realm to a folder of its own, named by the room and not only the seed, so it
  can't write over a realm of its own with that seed. Each player's character is saved on their own machine, which is a piece of work of its own
- **The first host is back**: it hosts its save and the players join it. The other save is kept and not joined to it
- Test: three machines, the host stopped, the other two agree on a new owner for every thing, and an edit from before is still there

## Several hosts, later

Not planned here, only not shut out. Changing owner is changing `OwnerLink`.
- **A region handed over**: the old owner sends the last values reliably, then the new owner and a count of how often it has changed hands. The new one starts only then, so
  nothing is run twice
- **An owner that vanishes**: the next for that region takes it, as in step 8. What it did in its last moments is lost
- **Two that disagree**: the higher count holds. If it's the same, the trusted host's word
- **Cheating**: who owns a part can lie about it, where an npc stood or that it died. So items, money, health, experience and who won are `SharedTrusted`, and a player's part only
  asks for them. Block edits from a player's part are checked by a trusted host

## The core

Nothing in flecs. One thing in src/_ may be needed, and would be asked for with numbers: `resolve_entity_id` looks through every ID in the world. It's used once for each member
made, an npc's children too, and everything after goes by number. If step 6 shows it's slow, it needs an index.

## To decide

1. Saves' random `ID` as the shared identity (recommended), or an owner's number and a count beside it?
2. Is it right that a split lan becomes two worlds, with the first host's holding after?
3. Players' transforms move over after npcs (recommended), or before?
