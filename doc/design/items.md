# Items

- Cookies: Eatable, Findable, Everyone has a cookie stash
- Bombs: can light with fireball on left arm and throw with right (or reverse)
    - throw or place
    - can light and run away
    - blows up cracked walls which are semi hiding in dungeons or around moutnains
- Keys: Open locked doors, like zelda, the chains unlock animation
    - a key fits the one lock it's made for, and locks it as well. Npcs carry and use theirs as a player does, i.e. a merchant their shop's
- Weapons: they are attached to hand, but are not combined, in order to do things like throw them
- Throwing Weapons: They are released and thrown, the character will do a animation, like grabbing another from their backpack

## Coins

- made from metals: the realm's ores forged into metals, each metal a level of coin worth more (bronze, silver,
  gold levels), coloured by the realm's own ores so every realm's coins look its own
- one global currency to start; later local ones, each bank's coins stamped with its own sigil
- dropped coins fall to the ground with physics: they bounce, roll and settle, never hover; they turn as they fall
- picked up like any item, with a generated coin sound (a bright metallic clink, its pitch by the metal)

## Potions

- glass jars with a liquid inside, see-through, the liquid seen through the glass
- several types, one a stat state each restores (health, energy, mana..), the liquid that stat's colour (the realm's)
- drinking: a sip at a time, the liquid's level falls in the jar as you drink, an empty jar left (to refill later)
- a drinking sound (generated: gulps, a glassy clink as it's lowered)
- restoring shows: particles in the stat's colour rising round the drinker, and its bar filling

## Zoxballs

- decided 2026-12-25: a ball is an item, not a skill: a stack that runs out, one a throw, bought at stores (to make)
- thrown it's gone, whether it catches or not
- a few kinds, each better at catching
- decided 2026-12-25: a kind's tier, name and colour are a metal's, the realm's own as its coins' are, the basest metal's
  the plainest ball; later they're invented in the realm's [history](history.md), and named by it
- a healthy creature's hardly ever caught, one nearly down mostly is: a fight comes first

## Armour

- worn in the body's gear slots (parts.md): a helm on the head (where a hat goes, down over the head's sides, open at the face), a
  cuirass over the chest (over the shirt), pauldrons over the shoulders, rerebraces over the upper arms, vambraces over
  the forearms, gauntlets over the hands, cuisses over the thighs, greaves over the calves, sabatons on the feet (where
  shoes go)
- plate: a metal shell fitted to its part, rounded edges, a darker rim and a ridge down its front
- a set is made of a metal: the same pieces from any of the realm's ores, coloured by it (an iron set, a copper set)

## Swords

- one of each of the realm's metals: a sword from every ore it has, named after it (an iron sword, a copper sword)
- its blade the metal's colour, its guard and pommel the metal darker, its grip the realm's wood
- a blade to a point, a guard across, a grip, a pommel; the same shape whatever its metal
- equipped in a hand's held slot ([parts.md](parts.md) Held), seen on the back: down its middle, hilt up between the
  shoulders and the blade down; given a sword, it goes there, and its skill, Slash, goes on the action bar
- one a slot, as all worn gear is: two swords of a kind take two slots
- taken out of its held slot it stays where it's put, the action bar too, until it's put in one again by hand
- Slash picked: the hand reaches over the shoulder and draws the sword (a moment's pause, no attack till it's out), then
  holds it by its grip, the blade up from the hand
- another picked (punch): the hand puts it back over the shoulder, the sword in the hand till then; an item picked
  (food, a block) puts it back at once, the hand free for it
- each Slash used is a cut or a stab at random: a cut raised by the head, then down and across; a stab drawn back by
  the hip, then straight out, the point ahead; either hits what's aimed at, harder and further than a punch
- the moves are made from poses (where the hand goes, the body's turn, the wrist's roll and tip, their timing), not
  fixed frames, so other weapons' skills reuse them

## Skillbooks

- a book for a skill: read it and the skill is learnt for good, the book used up
- its cover says which: the skill's icon on it, in the skill's colour
- read, it's held open in both hands and its pages flip over by themselves, slow, then faster and faster, each page fading out as it turns,
  till only the cover is left and that fades too. The flipping has to feel right: pages bend as they turn, never two at the same
  pace, each with its own rustle
- let go or hit before the last page, nothing's learnt and the book's whole again
- learnt: a beam of warm light falls on the reader from the sky, wide, then thin, light rising round their feet, a swelling chord, and
  the skill's name. Seen from far off, so others know someone learnt something
- a skill already known can't be read again: sell the book or give it away
- found in dungeons' better chests, and dear in shops ([shops.md](shops.md))

## Held items

- small things (coins, food, potions) are half the size of other items in the hand: fewer voxels, not smaller ones
- a held item is at its holder's scale: its voxels the size of the body's, so the cubes line up (a block in hand stays a
  small block)
- an item can say how wide it's held instead (a zoxball, a little under the size it's thrown at)
- an item says where it's held: its own offset, a point in its shape (a sword's grip); without one, its middle
- the same offset places it worn: a piece moved from its slot's place (a helm down over the head's sides)

## Worth
Decided 2026-12-29. Every item is worth some coins, by what it does and how rare what it's made of is. A shop's prices start from it.

People see their own worth in things. It's what the item is worth, by how much money impresses them, and a little of their own taste, so
no two choose quite alike. An npc picks what it wears by it: of what it can afford, what it sees most in, and nothing where nothing is
worth it to them. Nobody is made to wear a thing by their job:

- a merchant likes what's dear. In a city that's mostly a top hat, in a village a plain hat or none
- a villager hardly cares what a thing is worth
- later the same choice is made at a shop's shelf, over what's found, and over gifts
