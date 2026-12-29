# Ideas
New ideas, whimsy, the future: features to do, by module. The near queue is in [next.md](next.md).

## New
New modules and features, each its own module.

## Quadpeds
- Four legged npcs past the wolf ([current.md](current.md) 0.3 item 23)

## Turrets
Placed, aiming and shooting ([design](../design/turrets.md)). Left:
- Monsters going for turrets, by choice and not only the one that hit them. Shots led ahead of one that runs
- One made from its metal, once there is crafting. Its level kept in the item as it is broken and picked up
- A sample, once a realm with a few blocks is a few calls ([voxels](../../sam/terrain/voxels/_.c) is 89 lines for its ground alone)
- Other attacks later: a beam, an area, one that slows

## Crafting
- Crafting with slots: an output slot to pick up from only, its item updated as the other slots change, matched to
  recipe data

## Pets
- Mr penguin: a penguin module, a penguin on the taskbar, a render scene of him with 3 buttons to change his hat

## Genetics
- DNA per unique npc (an array of bytes), linked in its body parts too: its seed, so all its parts use it
- A population per region, with data for its whole count
- Npcs breed, crossing their dna for their kids

## Affection
- Npcs have affection or hostility for others: it shifts clan alignment and raises the chance of breeding

## Whimsy
- An "unknown" debuff: the npc shifts between resolutions
- An npc from the void dimension: its death animation lowers its resolution
- An npc that dies when you talk to it (a death node in dialogue)
- Cracked bricks: a weaker brick, 1 in 8 of a wall's
- Two windows dragged at once with two fingers
- A mushroom thrown on the ground that does disease damage to the npc it hits
- Jingles: a few sounds in sequence, spawned from events like sounds (a new ui opening..)
- Stress test mode: a slime that multiplies and dies fast

## Future
Bigger ideas for later.
- From the Unity version's list, not built yet: chests as storage (placed by a player, saved contents), shields, planets, merchant npcs, monsters
  respawning, a more animated main menu

## Alien Languages
- npcs speak their own languages, not english, for the alien world feeling (like Hyper Light Drifter)
	- the dialogue box is a translator, what they say is translated, not spoken
	- major cities speak a common tongue, the wilds their own languages
- each language its own sounds: a set of phonemes, syllable shapes and rhythm
	- voices already babble syllables (sounds/bop/voice.c, dialogues/fun/voice.c)
	- a language could pick which consonants and vowels it uses, and how syllables are built (cv, cvc, ccv)
	- the babble would follow the language, not the english letters
- the translator could be imperfect: untranslated words shown in glyphs, learning a language translates more
- what's written in the world is in glyphs too, signs first (2026-12-29): signposts, shop signs, a town's name. Look at one and a 3D ui fades in over it with the
  words, as a shop's price does (`WareLook`, vodes/wares), the same on a screen and in VR. Signposts are made in plain letters till then

## Multi Chunk Models
- if models grow past what a frame can mesh (a depth 5 mesh is ~5ms): models split into chunks, like Teardown
	- cap a model chunk at depth 4 (16^3), bigger models are several chunks
	- each chunk meshes on its own, so the mesh budget splits a model across frames
	- an edit only rebuilds its chunk, how chunked voxel engines keep rebuilds small
	- bones / skeleton meshes per chunk, lods per chunk

## Zixel
- A tilemap (chunks2): a mesh from its solid tiles, textured
- Smooth terrain meshes by 2D marching squares
- Grass painted over soils
- A simple main menu: play and exit
- The start cube only in zoxel (spawned from its boot event)
