# MVP

What zoxel needs for its first Steam release, an early access one (decided 2026-12-30). The goals only, mostly the big ones: how each is made is in the designs, its work in
[current.md](current.md), [next.md](next.md) and the lists by area. What zoxel is: [overview](https://github.com/deus0/zoxel/blob/master/doc/overview.md).

## The game

| | Goal | Done when |
|---|---|---|
| 1 | **It can be trusted** | a character and its world are always there again, and going on takes seconds. Nothing a player does loses work |
| 2 | **A whole loop** | explore, fight, loot, sell, buy better, go deeper, and each round is a reason for the next. A new player finds it without being told |
| 3 | **A character of your own** | made at the start on a simple screen: the character turning, its race, class and name, and a random button. The full one, body and face, comes in early access. Each class plays its own way, with skills enough to choose between and grow into ([classes.md](../design/classes.md)). The dark mage is one of them, with skeletons to raise |
| 4 | **Many peoples** | several races, each with its own body, land and towns, played or met. More body types within each, and no two people look the same, their DNA to look at in a mirror or a pal's viewer |
| 5 | **Quests to follow** | a town always has one, and they lead from the first morning out to the dungeons. The main story comes in early access |
| 6 | **Towns that live** | everyone has a home, a job and a way there. They trade, sleep, talk, give quests and remember you |
| 7 | **Places worth going** | caves, towers and dungeons with a boss, monsters that belong to their land, and no two realms look alike |
| 8 | **Pals** | caught, called on, and grown fond of: the catalogue is worth filling |
| 9 | **Bodies you feel** | arms, legs and balance by muscles, clothes that fit, hits with weight |
| 10 | **Playing together** | friends share a realm, over a lan and then through a server: they build, fight, trade and talk, and see the same world |
| 11 | **VR as good as the screen** | the whole loop in a headset by itself, under 8 ms a frame and no dips |
| 12 | **It looks and sounds like itself** | its own colours, music and voices in every place, menus that read well from a couch |
| 13 | **On Steam** | the page and a trailer, builds that go up by themselves, achievements, played through from a clean install on each system it's sold for |

## The engine under it

- A game is data and rules in a project of its own: a new block, item, skill or npc is made from its how-to page alone
- A new task fits in one module, and what exists is written down
- Tests are bare and run without a screen, each under 3 seconds, all from one build
- Modules load as the program runs, so only what changed is built
- All of a game's data can be written to files and read back

## The order

1. What a player can lose or get stuck on: goals 1 and 2
2. What everything else stands on, while it's cheap to change: bodies, unlimited blocks, npcs finding their way
3. What makes it yours and a world: goals 3 to 8: skills, monsters and races, then classes, with the simple creation screen early so the way into a game is whole. Then 10
4. What gets it out: 11 to 13. A small release with the loop whole is better than a big one with holes

## In early access, after the release

Decided 2026-12-30:

- the main story: a main quest from the first morning to an ending, through the towns and the deepest dungeon
- the full character creation: body, face and hair by their genes

## Not in it

To agree on. Proposed, so they don't hold it up: raids and wars between towns, guild ranks past the first, farm animals and breeding, brains that learn
for life, alien languages, cube worlds.
