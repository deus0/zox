# Quests

## The loop

1. An npc shows `!`, it has a quest.
2. Talk to them: the dialogue offers it, with a choice to accept or decline. The npc replies by your choice: thanks
   and the quest given on accepting, a reply and no quest on declining (offered again next time you talk).
3. Accepted, the marker turns to a gray `?` and the quest shows in the tracker.
4. Do it. The `?` turns yellow once it's done: return and talk to them.
5. Hand it in: a jingle, particles, xp, money and the quest's reward. With no room for it, it drops at your feet.

## Objectives

- slay: kill a number of a kind (slimes)
- collect: hold a number of an item (5 cookies), counted from your inventory as it changes ("cookies 2/5"); done
  while you hold enough, not done again if you drop below; handing in takes the items
- find: walk into a town, any town. What you start with: your tracker then names the town and says to talk to its elder,
  who has their own welcome and your reward
- a collect quest's icon is the item it wants, a slay quest's a slime
- several people can offer the same quest: taken from one, all of them show how far along it is

## Givers

- a town's elder takes in the quest to find a town, from whoever comes, wherever they first found one ([towns.md](towns.md#elders))
- npcs in towns, marked by `!`; the adventurers guild has hunts on a board ([guilds.md](guilds.md))

## The first quests

They lead a new player from a village out to a dungeon, each a little further and harder than the last (2026-12-30). They're the start of the main quest,
which goes on from there in early access ([mvp.md](../todo/mvp.md)).

1. rats round the village: kill a few, close to home
2. from the village to a town, down the road: found, its elder welcomes you
3. flowers for the elder, and your first pal
4. wolves, out in the wilds near the town
5. a dungeon, the first one, down to its boss

## Out of the world

Most quests come from what's going on where their giver lives, not from a list (2026-12-30).

- a giver asks for what's truly wrong: rats are in the village's stores, wolves are on the road, someone's out of food. No wolves near, no wolf quest
- what you do is done: the wolves you killed are gone and the road's safe, till others move in
- who asks has a reason you can see, and knows only what they've seen or been told. Another who saw the same can ask for it too
- one thing leads to another: the wolves come down to the road because something in the dungeon drove them out
- so the first quests are picked by the world too: their order is set, which village, which town and which dungeon are the ones really near you

## What's said depends on who you are

A line, a choice in a dialogue or a whole quest can have conditions (2026-12-30). Those who don't meet them never see it, so two players hear different things from the same person.

- **Your class** ([classes.md](classes.md)): a dark mage can tell a frightened town what the plague is and isn't ([virus.md](virus.md#not-dark-magic)), a priest is asked to see to the sick, a ranger
  knows the tracks. It opens a way of its own through a quest, never the only one: each quest can be done by anyone
- **How they feel about it:** some won't talk to a dark mage at first, or ask more for their wares, till they know you
- the same way by anything true of you: your race, a level, what you wear or hold, what you've done, a quest done or refused, if you're sick
- or true of the place: night, rain, a town that's afraid
- a choice that's there by your class shows its icon, so it's seen to be yours
- conditions add up: all of them, or any of them, and the opposite of one

It's in the dialogue's graph as a node: what it asks for, a way on if so and a way on if not ([graphs.md](graphs.md)). A quest's giver asks the same way before it offers it.

### Quests for it

- **The blamed mage** (proposed): a plague comes to a town and its dark mage is locked up for it. Find who brought it in. As a dark mage you're under suspicion yourself, as a priest you can see who's
  sick, as anyone else you ask around and follow the marks
