# Sharing

A thing shared is on every machine in a room: it comes, changes and goes as it does where it's run. [src/sharing](../../src/sharing/_.c) knows what's shared, whose it is and who has been told what.
It's in every build, and its [net](../../src/sharing/net/_.c) puts it in the [journals](networking.md#journals) of a room's connections. It's built a step at a time,
the plan is [net_sync.md](../plans/net_sync.md). Npcs are the first to use it ([npcs.md](npcs.md#in-a-room)).

## Sharing a thing

```c
zox_add(zox_id(StatValue), Shared);     // beside its definition: its value goes. A tag or a link too
zox_add(zox_id(PlayerName), SharedAll); // beside that: a thing with one goes to everyone, near or not
zox_add(zox_id(Position3D), SharedOften);  // beside Shared, a place or a turn: as it moves it goes in small packets
zox_add(zox_id(Npc), OwnerOnly);        // not Shared: only who runs it has it, a copy is made without
share_kind(world, prefab_npc);          // things may be made from this prefab, those of it and its children
share(world, npc);                      // in its spawn: it's shared, with the children that hold a shared value
share_open(world, connection);          // once there's a world to put them in: the other side tells what it shares
```

Nothing else is called. A value set, a tag, a link, a child that comes or goes is noted by an observer, and goes out once a frame, only as it is by then.

- A kind's prefab and its children need names, the same on every machine. One that isn't `share_kind` isn't told, and logs an error
- A value written in place without `zox_modified` isn't heard of, as saves don't
- What a link is isn't marked: who has it has a target. One to a prefab isn't said
- A thing a machine shares gets an `ID` at the frame's end, and its members and what they link to. **Saves see it**: a member with an ID in a saved tree is saved with it
- Every member with an ID goes, by its prefab, though it holds nothing shared
- A member with `ShareApart` is each machine's own: nothing of it is told, nor of what's under it (genes that come back from a seed). Taken off, it goes as any other

## Whose it is

A copy has an `OwnerLink` to the connection it came by, and goes with it. What's run here has none. A client's thing goes to the host, which tells the others, so for them it's
the host's: who runs it isn't said yet.

`share_takes(world, from, thing, what)` is the one place that decides if what came is taken: a change to a thing from its owner alone, a prefab if it's `share_kind`. How far a player is trusted
goes there later, as a level.

A feature that changes a thing by a call, not a query, asks `share_is_copy` first: a hit on one does nothing here. A realm another machine runs is `RunElsewhere`, so what would spawn in it doesn't.

**A copy set here** is a mistake, as only its owner sets it. In builds with tests it's logged as it's done, with the component and the thing, and fails the test that runs, whichever that is.

## Who's near

A room's peer is told only of what's near it, 3 chunk columns at most, as npcs live. [fun/near.c](../../src/sharing/fun/near.c) is the one place that says so, for one who joins late, one who comes near and one who goes away.

- A peer has a `Position3D`, where its player is, and a `TerrainLink`, the land that's in. A client's host has neither: it's told all the client has. With no land yet a peer is told only of what's for all
- A thing is where its `ChunkLink` says. **One in no chunk is near nobody**, a copy a client sent too: the host gives it one, or it goes to nobody else
- What a peer has it keeps for a column more, so one at the edge doesn't come and go
- As a peer comes to another column it goes through what the chunks round it hold (`ChunkEntities`), a ring of columns a frame, nearest first, and once through what was round the last place. In between it looks at nothing
- With 8 kB on its way nothing new comes to it, and it goes on from that ring once there's room
- Something that changes chunk is noted (`ShareDirty`), so it comes and goes as a peer that walks does
- Gone, it's deleted there. Its number is free once that's been heard. Near again, it comes whole, as it is then

A host keeps land round each peer, 5 columns, from the first place heard of it ([controllers/net/sys/land.c](../../src/controllers/net/sys/land.c)): without it there are no chunks there to be near in.

**A link to what went out of range** waits by its ID and is put on again as that comes back. Each costs whoever holds it 40 bytes, for as long as its own thing is there.

## What moves

A `Position3D` or `Rotation3D` marked `SharedOften` as well isn't noted each time it's set. A copy goes on by itself from what it was last told, and more is said only as that would be wrong
([fun/moves.c](../../src/sharing/fun/moves.c)). Its parts' places aren't said at all, they're its own body's doing.

- Ten times a second a thing is held against where a copy has it by now. More than 25 cm or 20 degrees off, how it goes is said: where it is, its speed along the ground, which way it faces. On the ground a metre off in height
- One that goes straight on is said every 2 seconds, as one may be lost. A copy goes on for 5 seconds by itself, so one lost of those doesn't show
- It's said to stop as it rolls out its last millimetres, so a copy stands 1 to 2 off. Once that's a centimetre it's said again, what only settles too
- It goes to who was told of the thing, so [near](#whos-near) decides that too. One just told of a thing that moves is told how at the next tenth
- All a peer is told in a tenth of a second goes together in [loose packets](networking.md#loose-packets), never sent again
- **Stopped, that goes by the journal**, so the last always arrives, and one that stands costs nothing
- A packet says where the journal was as it was made. One older than what the journal said of a thing, or than another packet, isn't taken for it, nor one that comes before its thing. A stop that comes once it's on its way again isn't either
- A number is a thing's until the other side has heard it went, so a late packet never moves another thing

A packet is 8 bytes, then for each thing its number (1, 2 past 127), what's there (1), its place to 1.6 cm (4), and only as needed its speed (2), the way it faces if that's not the way it goes (1) and its height (2). Walking on the ground that's 8.

**A copy is steered** ([fun/steer.c](../../src/sharing/fun/steer.c)) by `SteerTo`, what it was last told. One with a body is pushed (`Acceleration3D`) and turned by a torque, as [physics](physics.md) has it, no harder than its balance
takes for its own legs'. Its height on the ground is its own ground's. One without is moved. It's put there only if it's 16 metres off, on another floor, or within half a centimetre as it stops, and after a second if something's in its way.

- `WalksItself` on a prefab: its copies aren't pushed along or turned here, its own move does that by `SteerTo` (characters: [characters3/sys/steer.c](../../src/characters/characters3/sys/steer.c)). It can go no faster than it can, so it's put there from 3 metres off, not 16
- `HeightItself` on one: how high it is is its own doing (one that floats), neither told nor corrected
- Anything but those two marked `SharedOften` goes as any other, with an error in the log
- A place that isn't a number, or is past the world's end, isn't told: who's told can't read it, and takes nothing more from that peer (2026-12-30)
- One without a `Velocity3D` has no speed to say, so it's said each time it's 25 cm on
- A thing marked needs a `Position3D` of its own as it's shared

## What only its owner has

What makes a thing run, a brain or its gravity, is marked `OwnerOnly` on its definition. A copy is made as its prefab is and then those are taken off it and what's under it, before any system sees it. So a system that asks for one
finds only what's run here, and none has to ask whose a thing is. One that's marked `Shared` too is told to nobody, with an error in the log.

## When the owner is gone

A copy goes with the connection it came by, unless this machine is to run its things from then on: `share_take_all(world, connection)`. Each keeps its place and its `ID`, has no `OwnerLink` or `SteerTo` any more,
gets what's `OwnerOnly` on its kind back, and is told to who's near as any of this machine's. It has `ShareTaken` then, which is for the module that made the kind: an npc finds its home by it.

`share_drop_all` is the other way: this machine gives its things up, as another one runs them. Both are called as a room's host changes ([networking.md](networking.md#when-the-host-drops)).

## How it goes

| When | What |
|---|---|
| something of a thing was noted (`ShareDirty`) | `share_dirty_system` turns its notes to be read, `ShareUpdate` for the next frame |
| a thing's notes are there to read (`ShareUpdate`) | `share_tell_system` goes through them for each peer: its changes, whole if it hasn't got it, or that it's gone if it's too far. Then the peer looks round it. One who joins late, or was behind, goes through all there is the same way (`whole`) |
| it or a member has no ID yet (`ShareIdentify`) | `share_identify_system`, at the frame's end |
| a thing went where a copy wouldn't (`ShareMoved`) | `share_often_system` finds it, `share_moved_tell_system` writes it for each peer the frame after |
| a packet of those came | `share_moved_hear_system` sets `SteerTo`, and `share_steer_system` or `share_steer_bare_system` takes the copy there |
| something came (`ShareHearing`) | `share_hear_system` makes it, at the frame's end. Both are off until then |

All of it but those two is on workers, a peer to one of them. It's safe as each writes only its own peer, and what it reads of the things changes at merges alone, but for the last of these:

- notes are made by observers, as commands land at a merge, when no worker runs. They go in a list apart from the one that's read, so none is lost
- the world can be newer than the notes, or a peer told whole since they were made. What it has already is put on again as it is, and a note of what it never had can't be written, so it's told whole
- a value set in place by another worker can be read half done. It's right again two frames later: `zox_modified` notes it at the merge after, and what's told is what's there by then

Observers are there from the first peer on, so a game nobody joins pays nothing. The [entries](../../src/sharing/fun/entries.c) are asking to be told, names, a thing, its changes, and that it's gone.
The bytes of a thing and its changes are [trees](../engine/trees.md).

- A new root is `Loading` until all of it is here. A kind's own lines run as that goes
- **A link to what isn't here** waits, and is put on as that comes, from whoever. It's dropped with its thing, or as its owner changes it
- What was moved from one thing to another goes from the first and comes to the second. Links to it wait in between
- **Too much on its way**: a peer with more than 256 kB waiting is told no more till it has had it. What changed since is then told whole
- **Too big**: one entry is 64 kB at most. A bigger thing isn't told, with an error. The most in zoxel was 2.9 kB, a guard with all that's saved of it (2026-12-29)
- **What can't be read** ends that peer (`ShareBroken`): a host drops it, a client leaves. A string is ended, a number that isn't one is refused, a place too past 10,000 km. What it may not say is left
- A thing whose ID is here already is left, with a warning

## Cost

An optimised build, 2026-12-29, a thousand things of two members each:

| | |
|---|---|
| a shared value set | 0.17 microseconds more. On what isn't shared 0.09, where it's one of a shared definition |
| all told to one peer | 10 ms, 49 bytes each |
| 100 changes told | 0.16 ms, 23 bytes each |
| all of them made here | 32 ms, in one frame |
| 100 changes put on | 0.23 ms |
| a number looked up among 2,000 | 0.4 microseconds |

Near, the same things in 7 columns, all near each of 4 peers, all four on one thread (in a game each is on a worker):

| | |
|---|---|
| all of them joining at once | 13 frames, 8.9 ms the longest |
| a frame they stay in their column | 0.3 microseconds, nothing is looked at |
| all four a column on | 3.6 to 7.6 ms in the first frame, up to 1.2 in the three after |
| all four gone from all of it | 20 ms, 6 bytes a thing |
| 100 changes told | 0.7 ms |
| a thing put in another chunk | 1.3 microseconds, 0.2 for one that isn't shared |
| 1,000 links to what went | 40 kB, and 0.02 ms more for each thing that comes back, as those that wait are gone through |

Thirty npcs that walk 2 to 8 metres every 3 to 7 seconds, near each of 3 peers, a minute of it:

| | |
|---|---|
| packets to one peer | 9 a second, 307 bytes a second in them: 10 for each npc. 560 with what udp adds |
| its journal, as they stop | 202 bytes a second |
| the time to tell all three, on one thread | 3 microseconds a frame, 47 the longest |
| 30 copies steered, on one thread | 11 microseconds a frame |

## Tests

`sharing_copies`, `sharing_between`, `sharing_behind`, `sharing_broken`, `sharing_near`, `sharing_near_first`, `sharing_moves`, `sharing_moves_lost`, `sharing_moves_bare`, `sharing_moves_nowhere` and `sharing_moves_owner` in one world, `network_lan_sharing`, `network_lan_near` and `network_lan_moves` on three machines, in [tests.md](../engine/tests.md).
