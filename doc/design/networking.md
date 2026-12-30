# Networking

Playing one world together (2026-12-29). How it works today is in [modules/networking.md](../modules/networking.md), what's left in the
[todo](../todo/engine.md#networking).

## Together in a room

- One hosts their world and it's a room. The others find it in the Multiplayer menu and join. With friends on one network nothing has to be
  typed or set up
- Everyone is in the same world: the same land, npcs, blocks, items on the ground, doors, time of day and weather. What one does the others see
- A player keeps their own character, inventory and skills
- Chat: a line typed in the game, and a log of what was said
- Tab held shows who's in the room, the host and yourself marked. Let go and it's gone
- Joining late is no different: what was built, dropped or opened before is there
- Someone leaving or losing their connection takes nobody else with them. If it's the host, one of
  the players takes over and the world goes on (2026-12-29). If the host was only out of reach for a while, everyone is back with it once it's heard, with what they built. What the next host's world becomes is saved with them, as a realm of its own (2026-12-30)

## Marked as shared, as things are marked as saved

Sharing follows the design of [saves](../modules/saves.md). A thing says it's shared and the engine does the rest:

- only what changed is sent, as a journal writes it (2026-12-29), to those near enough to need it. The whole of a thing goes once, as it comes near.
  Blocks too: an edit is a change of its chunk
- it appears on the other machines, is the same thing there, and goes when it goes
- who joins late gets it the same way
- a new feature says what of it is shared, and sends nothing by itself

So a new kind of npc, block or item plays together with nothing more written for it.

## Who runs what

- Everything shared has an owner, the one machine that simulates it. The others show what it says
- Today that's the host, and each player for their own character
- A feature never asks whether it's on the host. It works for whoever owns the thing, so owners can change without the feature knowing

## Whose save holds

- The world is the first host's: their save is the one that counts
- Who took over keeps a save of their own from then on. When the first host is back their save holds over it (for now, 2026-12-29), so what was
  done to the world while they were gone isn't in it. Players are told so when someone takes over
- Characters aren't part of it: each player's own is saved on their own machine, with what they got
- Later the two could be put together, block by block, by what changed last

## Larger worlds, later

- Several hosts run one world, each a part of it, so it holds more players than one machine could
- Players run the areas they're in: the more who play, the more of the world is alive at once, and no one machine keeps land round everybody
- The first host alone owns the save (2026-12-29). Whoever runs an area sends it what's to be kept, wherever that is, and holds on to it till the
  host says it's written. So the world has one save, whole, with nothing to put together after
- Walking from one part to the next isn't noticed. What's there is handed over as it is
- An owner that vanishes loses nothing: another takes its part
- Cheating comes last, as it's friends playing together for now (2026-12-29). Trust is
  a level then, not a yes or no: each player has one, and a thing says how much it takes. A place takes little, money and who won take a lot. From
  someone with less it's an ask, that a host trusted enough decides. Friends start with all of it
