# Genetics

What makes each living thing one of a kind, and what its young take after it in.

## What it's for

- everyone near you is one of a kind, as every tree, vine and flower is ([blocks.md](blocks.md), [trees.md](trees.md)). No twins in a crowd
- an npc has DNA of its own, an array of bytes. All its parts are grown from it, so they belong together
- it decides its build, face, skin, hair and voice
- a family shares some of it, so they look alike
- a region has a population, with data for its whole count
- npcs breed, crossing their DNA for their kids, with mutations
- pals later: breeding, mutations, evolution, personalities ([zoxemon.md](zoxemon.md))

## Genes

- **A gene** is one byte that says how much of one thing: how tall, how long its legs are, which nose (decided 2026-12-30). A kind (villager, wolf)
  has a list of its genes, each with a name, a least and a most
- **A race** or a kind narrows them: orcs are wide, a wolf's legs are long. What it leaves alone is free
- **Height is everyone's own**, most near the middle and few at the ends: women 150 to 175 cm, most of them 155 to 165, men 165 to 190, most of them 175 to 185. So a man is
  about a head taller, and a tall woman is taller than a short man
- **Proportions are a race's, round a human middle:** how long its legs are, how wide its shoulders, how big its head. A person's is the middle all of them are
  measured from, as it's what our eyes know best, and most races stay close enough to it to feel for. The further off, the stranger or the more
  dangerous it looks, so far off is kept for what should ([art.md](art.md))
- **What marks a race is genes too:** its ears (pointed, a cat's, others from fantasy), a tail, horns for demons and more. Someone of mixed blood shows it, half an elf has ears
  between the two. Drawn with the races, so until then people have round ears
- **Nobody is the right shape:** real bodies differ widely, so there's no one body the others stray from. A body is made of big shapes (jaw, shoulders, hips, belly, thighs, arms) and each has its own
  gene, from one shape to another. The body leans to whichever its genes say, bone first, then muscle and fat over it ([art.md](art.md#a-body-from-the-inside-out)).
- **A modifier gene** makes nothing itself: it changes what others come to. It names some genes and for each a range to move it into, or how much to add. Modifiers go one after the
  other, so a race's, a woman's and an age's all act on the same shoulders
- **A woman and a man differ a lot**, by a modifier gene that moves many others at once, each to a range of its own: shoulders, hips, jaw, brow, height, how thick
  the bones are, how much muscle and where, where fat sits, hair. The ranges hardly meet in shoulders, hips and jaw, so it's told at a glance in silhouette, and women differ among
  themselves as widely as men do. Both are made by the same graphs. A child gets it from one parent, and the rest from both
- **At birth** without parents each gene comes from the seed. With two, each comes from one or the other, and now and then one is changed a little
- **From genes to a body**: the graphs that draw its parts take them as inputs. No model is made by hand for it
- **They change the body first** (decided 2026-12-30). Then they pick which stats an npc raises as it gains a level, and may give some more for the
  same level ([simulation.md](simulation.md#levels-and-genes)). Later they say how its brain grows: how many neurons it's born with, their first weights, how fast it learns ([neurals.md](neurals.md), [the plan for it](../plans/neurals.md#what-a-child-inherits))
- **A player's character** has them too, so character creation is choosing them, and its random button makes new ones
- **Families** are made with the world at first. Kids born during play come after

## Close up and further off

How closely a thing is simulated (`SimulationLod`, 0 in full) says which level of it is generated, the same rule for all that lives (decided 2026-12-30).
It's there for crowds and long views, mostly for what they cost to draw:

- in full, it's grown from its own genes. A step further off it wears a body its kind shares, the one nearest to its genes
- so there's one answer to how near is near, not one for blocks, one for bodies and one for brains
- it changes from one to the other without it being seen
- its genes are there all along, a few bytes, so it's the same one when it's met again

## Seeing them

A DNA viewer: one character's genes as a turning double helix, a rung for each gene, its colour by which part of the body it's for and
how bright by its value. It's seen through a render texture in a window, as the character viewer is, with the character beside it.

- a rung pointed at says its gene and its value, and the part it grows lights up on the character
- it's one ui for the game and the editor. In the editor a gene can be changed there and the body grows by it
- the pal viewer has two tabs, Body as it is now and DNA, the same helix of that pal
- a player's mirror has the same two tabs, of their own character. How it looks isn't settled, for the first release it only has to work, as it shows off that
  everyone is grown from their genes
- parent and child side by side show which rungs came from whom

## Races evolve

A race is a tree, and one of it moves along its branches by meeting their conditions (decided 2026-12-30).

- a tree starts from one race and branches: each branch takes its parent's genes, narrowed or pushed further, and may add skills and stats
- so a branch is data: a race with a parent, what differs, and its conditions. A new one is made by saying those
- **conditions** are things done or lived through, not only a level: a boss beaten, a place reached, an item used, a class kept to, years in the dark. Several together, and some
  are found out and not told
- **it happens in a cocoon** (2026-12-30): once the conditions are met light wraps round you, thread by thread, and closes. It rests a while, glowing and breathing, a shape moving in it.
  Then it cracks open and you step out changed. Pals and npcs do it too, so finding one in the wild is something to stop for. The new body is made while nobody can see it
- **its light hints at what's coming** (2026-12-30): the hue is the element of the branch, warm for fire, pale blue for ice, violet for dark. How rare it is shows in how much light
  there is and how it moves: a common one glows softly and evenly, a rare one pulses, throws sparks and lights the ground around it. A hint and never a name, so two branches of one
  element look alike till it opens
- evolved, you're still yourself: your own genes stay, the branch's modifier goes over them (above), so your face is still yours under the horns
- the tree is a race's history as well: whole peoples took a branch long ago, and their towns are its places ([history.md](history.md))

Proposed, not agreed yet:
- npcs evolve by the same conditions, seldom, so an old hermit in a cave may have become something
- one way only: a branch taken is kept, and a child is born of the branch its parents are on
- being turned into a ghoul ([undead.md](undead.md)) is a branch too, one nobody asked for
- the DNA viewer shows the tree, the branches near you and what's known of their conditions

## Wolves

- the same from the start: a pack is a family, alike in fur and build, and each still its own
- fur's colours and marks, size, ears, muzzle, tail and howl are its genes

## In order

1. Genes for a villager's body, with a tool that shows a crowd of them side by side
2. Families that look alike
3. Wolves, by the same genes
4. Races, then character creation
   - evolution trees on the races, once a few are in
5. Strength and speed, then breeding, pals first
6. The brain's

## References

- Daniel Shiffman, [The Nature of Code](https://natureofcode.com): [genetic algorithms](https://natureofcode.com/genetic-algorithms/), DNA as an array, picking
  parents, crossing two and mutation, and [neuroevolution](https://natureofcode.com/neuroevolution/), creatures whose DNA is their brain's weights
