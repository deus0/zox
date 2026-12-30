# Time

How a world gets older, and how big a step it takes. What's simulated is [simulation.md](simulation.md), what came of it is [history.md](history.md), how it's built is
[its plan](../plans/world_simulation.md).

## One clock

- a realm has one time, from its first year to now. Days, seasons, towns, plants and people all go by it, and it stops while a game played alone is paused
- a world begins with years nobody plays: land first, then the old people, then land over what they left, then settlers, towns, roads and wars. How many years is chosen as it's made: few for
  a young wild world, many for an old one with ruins
- then you wake in it, and it goes on
- **a life of 60 years is about 200 hours of play** (decided 2026-12-30): a year is 10 days, a day 20 minutes. So a year is 3 hours 20 and a child is grown after about 50 hours. It's a number of
  the realm, so another world can go slower or faster

## Steps

Big things change slowly, so each takes a step of its own size. Nothing far off is worked out more often than it changes.

| What | Its step | In a step |
|---|---|---|
| land, the old world | an age | ranges rise, rivers cut, ruins sink under grass |
| peoples, wars, plagues | a year | a town's founded, grows, trades, is raided or lost |
| a town | a season | a house built or left, a road worn wider, who's born, wed, moved or dead |
| people out of sight | a day | worked, ate, slept, fell ill, had a row with someone |
| people near you | every moment | in full |

- **A step is a list of causes**, each asking what's there and changing a little: food feeds people, people build, building wants wood, wood is cut. A new cause is added beside the others
- **Nearer is finer, never different:** a town told by the season says how many died, and as you come near it says who. What was said stays true
- **Catching up:** a place you left is brought to now as you return, by the biggest steps that fit. Away a year, a town takes four seasons and not a year of moments
- **It's kept short:** what mattered is a line with its time, who and where. Those lines are what elders tell, quests are made from, and signs and ruins show

## What it's for

- old parts of a town are crooked and its edges new ([towns.md](towns.md#each-its-own)), as they were built in that order
- a plague ([virus.md](virus.md)) comes on some year, and its lost town is there for you to find
- people have parents and grandparents, by whose genes they look as they do ([genetics.md](genetics.md))
- people you know grow old and die as you play (2026-12-30), and their children take over the shop, the farm, the guard's post. Elders are who's oldest
- the same seed lives the same years, so a world can be made again and looked into year by year

## Watching it

A map from above that's seen changing as the years go by (2026-12-30), made along with the simulation and not after.

- play, pause, a year at a time, faster, and back to any year that was
- layers laid over the land, each on or off: towns and their size, roads and how worn they are, peoples, trade, food, sickness, danger, what's under the ground
- a town, a road or a ruin is pointed at and tells its lines: founded, by whom, what happened since
- **an event is put in by hand** and the world goes on from there: a plague here, a dragon there, a good harvest, a mine found. So a cause is tried before anything makes it by itself
- new causes and events are data of the game, as items and blocks are: added in a file, seen on the map at once
- two runs side by side from the same year, one with a change, to see what it did
- who sits here is the world's [director](director.md), a user now and a system of the game later

## Where we learn it from

- **Dwarf Fortress**, Tarn Adams with Tanya X. Short of Moon Hunters: [Practices in Procedural Generation](https://www.youtube.com/watch?v=v8zwPdPvN10), GDC 2016. His four rules, from
  [Simulation Principles from Dwarf Fortress](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter41_Simulation_Principles_from_Dwarf_Fortress.pdf) (Game AI Pro 2):
	1. don't plan it all first, get something running and grow it
	2. take a thing apart into what makes it: rain, heat and height make a biome, nobody places one
	3. no more detail than what's seen, or one layer under it
	4. go by how the real world does it. When it looks wrong, that says what's missing
- **Caves of Qud**, Jason Grinblat: [Procedurally Generating History](https://www.youtube.com/watch?v=H0sLa1y3BW4), GDC 2018. History as it's told: events are made first and reasons found for them
  after, then they show up as shrines, relics and stories that don't quite agree. That's for our old world beneath, which nobody remembers rightly
- so both: near years are lived, by causes. The oldest ones are legends

## Open questions

- how much of what's far goes on as you play, and how fast
