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
- npcs in towns, marked by `!`; the adventurers guild gives general quests for coin ([towns.md](towns.md))
