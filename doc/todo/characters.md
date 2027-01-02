# Characters
Characters, bodies, physics, combat: features to do, by module. The near queue is in [next.md](next.md).

## Characters and Npcs
- A party (2026-12-27): npcs can join a player's party. With it, a character's icon and portrait made general from the pals'
  (src/pals/fun/icon.c, ui/portrait.c), so any character has one and pals just use it
- Npcs in towns wear random hats (a third none), hats generated per realm with node graphs
- More variation in town humanoids; female humanoids
- Eve's eyes, a polish pass of their own (2026-12-31, for later), Adam's after hers. How an anime eye is built is in [character_art.md](../design/character_art.md)
	- the inner side of the eyelids has a colour of its own: white shows there now and looks unnatural
	- the eyes are still a little flat: more of a curve, gently out, without popping as the round ones did
	- how they read at each Character Res, her head is about 10 voxels tall at 4 and 40 at 6
- The npc spawn settings into the realm itself (2026-12-31), as what people cost is decided there most now. `Npc Spawn` (how many) and `Npc Range` (how far)
  are the app's, in the settings' World tab (src/npcs/sys/settings.c, `character_spawn_rate_max`, `character_spawn_distance`): a component each on the realm, saved
  with it, as its `WorldHeight` is
- Age as part of how everyone is generated: hunch, skin and pace by their years (2026-12-28, an elder's kind sets its own now)
- Shirts and shorts look too samey: an art pass, more distinct silhouettes, trims and patterns, adding blueprint
  model nodes if the current boxes, bevels and paint can't make them
- Patrol paths and routines for npcs (by the time of day)
- A sphere collider under npcs that detects nearby characters: spawns and removes their name labels and markers
- Npcs' senses (2026-12-28), one module of its own (`senses`) for anyone, npc or player: what one sees, hears and smells, how far, which way,
  how clearly. Today an npc keeps one target, the closest player or monster in 8m of a cone before it (ai/sys/sight.c), and hears nothing
	- sight picks its target from what is sensed, no second pair of eyes: `npc_sight_system` picks the closest `Seen` that's
	  its prey (monsters first for a villager), its own search of the chunks and its lock gone. Measured with 28 npcs and 75
	  about: noticing 0.13ms a frame on one thread, keeping 0.15ms over all, where sight today takes 0.04ms, and it grows by
	  npcs times characters. Fights would change: a foe noticed from about 7.2m not 8, less at night, and kept 3s after it's
	  lost sight of. How well one sees goes by the light where the other stands
	  ([rendering.md](rendering.md), [the design](../design/lighting.md))
	- hearing: footsteps (louder running, nearer), fights, doors. Its glance (ai/sys/glance.c) and turning come after noticing
	- smell: a character drops its scent on the ground as it goes, and an npc with a nose follows it from old to fresh, round corners
	  and with no one in sight. Kinds of scent: a person, a beast, blood, food
	- a scent fades over time and is gone, faster the stronger the wind is there
	- wind by place, an octree a chunk (`WindOctree`): strong on a ridge, still indoors and in a cave. Not made yet, wind is one
	  for all today. It could carry a scent down its way later
- Npcs that feel alive (2026-12-29, a pillar of the game), small things anyone notices, by their brains and muscles once those are in ([neurals.md](../design/neurals.md)):
	- someone in their way is stepped round, a player too, and two who meet each give way a little
	- a push or a trip makes them stumble and catch themselves, then look at who did it
	- no two walk alike, and none in a straight line from corner to corner
- Npcs sleep (2026-12-29): at night a town's people go home and out again in the morning ([npcs.md](../modules/npcs.md#homes-and-nights)), standing
  by their beds till then. Lying in one is there for a player (vodes/beds, `Sleeping`), next for them
	- most have a home and a bed of their own in it; guards take the night in turns
	- woken by a noise, a hit, or someone talking to them; a sleeper sees nothing
	- they go back to where they sleep: a home with a bed first, else their village or camp
	- some are homeless (2026-12-29): they sleep rough, on the ground in a corner of town or at a camp outside it
- Stamina (2026-12-29), a stat of everyone, player and npc: with it run out, one falls asleep where they stand.
	- stamina is its own stat beside energy (decided 2026-12-29): energy is for short bursts and back in seconds, stamina goes down over a
	  day and comes back with sleep. Fatigue isn't a stat, it's stamina being low
	- the more tired, the more the eyes close, before sleep comes by itself
	- asleep on the ground, eyes closed. First pass: a count down of 30 seconds, then awake and rested. One can be killed while
	  asleep
	- later: time goes faster while a player sleeps, so a night isn't sat through. Not decided for several players in one world
- Boneless npcs (slimes, critters) turn their body to a player they notice (`FaceDirection`, modules/characters.md);
  check what rights them after a tumble or hop (`stay_upright_system` was off, it went 2027-01-02)
- Npcs remember where they were and walk back home: a despawned npc returns at its home now (NpcHome, its seed),
  it should come back where it was and path home. Needs pathfinding (doc/plans/pathfinding.md):
	- a NaviOctree a chunk, one for every npc: a heat map of how good it is to walk there, coarse nodes for long paths
	- A* over it, npcs follow the path; wandering and returning home use it
- Adding or removing a body part: its item slots go with it, the body ui refreshes, the pose stays (the camera and
  head where they were)
- Detachable body parts: a "detachable" line in the tooltip, a slightly different frame colour
- Monster spawn zones per kind, none round towns; npcs spawned from spawn maps in tunks
- Npc labels spawned and removed as npcs come near the player
- Npcs being baited by the player keep running round them, or run away
- An AOE skill npcs use at low health, with particles
- Npcs' skill range: their raycast range from their skill's range, ActiveAction on npcs (active_action_range_system) (queued: npc-skill-range)
- A death event for characters: xp to the killer, a sound: the xp is there (stats/sys/experience.c), its event left
- Player death: the camera taken off in the death state: it rides the dead head now (controllers3/sys/head_camera.c has no Dead check)
- A debug view of an npc's voxel positions (porcupine style)

## Bodies and Animations
- [ ] hair physics (2026-12-30), after the people's own hair is made ([art.md](../design/art.md#a-head)): each lock is a short chain of points from the head, that hangs, swings after it
  as it turns or runs, and settles. It lies on the head, neck and shoulders and never goes through them, and wind and water move it. The same thing carries a scarf, a coat's hem,
  a tail, long ears. By forces on the points, as bodies are ([physics.md](../design/physics.md)). Close up only, further off it's still. zixel's hair trails in its poses already, the look to
  match. First one long lock on a bare head that turns
- [ ] war paint (2026-12-31), once the new people are in the game: stripes, a band over the eyes, a handprint, painted on the skin by the same `mark` lines that paint eyes. A file each, worn over the skin
  as hair is, so it goes on anyone and shows where clothes don't. Its colours and shapes by a tribe, a guard's town or a player's own pick, and it washes off in water
- [ ] Eve's hair, parked 2026-12-31 until she's in the game. It sits close to her head now and its locks can be told apart, but it doesn't look good: pits, ragged edges, small holes. More numbers
  won't fix that. Each lock is stamped into the voxels over the ones before it. Next try: lay all locks out first and make one smooth shape of them, as her skin is made, so two locks meet in a clean crease
- [ ] Adam's polish (2026-12-31, for later, with her eyes, hair and the clothes): his short hair hangs to his shoulders, over his face, its locks thick as ropes. The backs of his
  thighs are too straight
- [ ] hair that grows by itself (2026-12-31), after today's locks look good: from roots over the scalp, each strand by its length, its weight, how curly it is and what it lies on, and strands near each other
  gather into locks. Then a haircut is a cut, the growing spell only adds length ([skills.md](../design/skills.md#hair-growth)), and genes set the rest
- Crouch polish (doc/modules/bones.md, tst crouch, bash bsh/tools/walk.sh)
	- the upper body leans a little ahead crouched (the spine's lean is XR's now and owns the root's place: share it)
	- a smaller collision body crouched (Bounds3D lower, stand up only with room above), to fit under low gaps
	- crouched you don't walk off a ledge (stop at the edge, as sneaking does)
	- first person: a setting for how much of the walk's bob the camera takes (`head_camera_bob`, 0.3)
- Feel like a AAA game: weight, readable motion, the body reacting to the world (each with a gif test, tst walk_views)
	- starts and stops: a lean into the first step, a settle when stopping, not the walk's blend alone
	- turning: turn in place stepping (the feet planted past an angle), lean into turns walking and running
	- running: its own gait (longer strides, lean ahead, arms bent 90 pumping), not the walk sped up
	- feet on slopes and stairs: each foot's ik to the ground under it, the hips down to the lower foot
	- landing: a squash on the knees by the fall's speed, a stumble past a height; a jump's crouch before it
	- hit reactions: the body flinches from where it was hit (an additive turn of the spine and head, eased off), a
	  stagger on a heavy hit, hit stop (a few frames held) on a landed punch for weight
	- anticipation and follow through on every swing: the body winds up, overshoots, settles (dat/swings.c poses)
	- look at: the head and then the spine turn to what the eyes look at (npcs to the player, the player to its aim)
	- hands on the world: a hand on a door it opens, on a wall it walks by close, on a ledge it climbs
	- idles: breathing (the chest's scale), weight shifts, a look around; each character kind its own
	- first person viewmodel: the arms sway with the look's speed (inertia), bob with the steps, a recoil kick
	- the camera: a small shake on hits and landings, a dip on landing, a kick on punching (settings to turn them down)
	- silhouettes readable from far: poses that say what a character's doing (a raised guard, a wind up)
	- additive layers: a breathing, a flinch, an aim on top of the walk, so they mix instead of fighting
	- a swing's speed from the walk's speed and state (WalkSpeed, a byte from the max speed)
	- dropped items in the world bob and turn (a sine)
- Taller characters, up to 3 blocks tall and 2 wide, with bigger doors, for other races
- Limbs' organic shape needs polish, and an art pass on shoulders against shirts (the poking was fixed: tst
  chest_weights)
- Equipment and body uis laid out from the body itself: project each slot's bone into 2D, then place it incrementally at
  the nearest free position without overlapping earlier slots, so a dog or an 8 armed being works too
- Slots on parts, not fixed:
	- slots belong to the item: a chest has a shirt slot, a backpack slot..
	- removing a foot removes its shoe slot, from the ui too; a shoe worn there goes to the inventory, or drops into
	  the world
	- gear comes off freely; parts only from the end of a limb inward
	- tooltips: slot names on body parts and gear; slots that can't be used greyed
	- a body part's tooltip shows its PartLinks and AttachLinks
- An animated ui overlay for the punch
- Switching actions: not while one is active, and a global cooldown after a switch
- Hands (doc/design/animations.md, Hands). Fingers bend already (bones/eve/finger.c), nothing curls them as one walks, so they stay flat open
	1. a resting curl, looser walking and closer running
	2. a fist for a punch, closed before it lands
	3. each finger closing till it meets what's held, one amount for all today
- Footprints on the ground
- Blueprints: a cylinder shape for fill nodes, used for biceps and forearms; the chest's shape from the old zoxel's
  chest data
- Colour combos: the head a different colour, picked from a lookup table when placing
- Export a character (mesh and bones) to Blender to make animations, and import them back

## Physics and Movement
- Voxel colliders (2026-12-27, [design](../design/physics.md#colliders)), in order:
	- [ ] what a voxel is to a collision, by its material: wood solid, leaves passed through, as `BlockCollider` says for a whole
	  block. A model's material holds it, so its trees, bodies and items all answer the same way
	- [ ] skeletons collide by their voxels: a bone's part of the model against the terrain and other bodies, turned with the bone.
	  Trees first (a trunk leaned on, a branch stood on), then people and doors. Today a bone has a box (`collision_parts`)
	- [ ] characters collide with each other by the voxels inside where their boxes meet: they do as upright round shapes
	  ([how](../modules/physics.md#those-that-stand)), too thin along a long body and too wide across it
- Faster flying (check the fly perf tests after: they fly at a set speed)
- Dust particles: jumping, landing, and little puffs walking on dirt
- Raycasts against a character's rotated voxels, as grass does, keeping the bounds as a sweep pass first
- Tumbling: rotational physics from collisions, cubes tip, rock and roll on their own (see doc/modules/physics.md)
	- for cube particles, dropped items, knocked over things, so they land and settle realistically
	- terrain collision pushes out and bounces but never makes spin, Rolling3D only spins like a ball
	- contact point: where the body touches the voxel face (lowest corner / face of the rotated box)
	- push out at an off centre point = torque, spin += (r x impulse) / inertia, as Alpha3D or straight into Omega3D
	- inertia per body: a box's from its Bounds3D and mass (new component, i.e. Inertia3D or Mass), opt in tag (Tumbles3D?)
	- collide the rotated box (its corners), not float4_rotate_bounds' grown AABB, or it bobs as it turns
	- friction at the contact point: sliding turns into rolling, so a sliding cube tips over its front edge
	- rest / sleep: settle flat on a face and stop jittering (helps the character shake bug too, bugs.md)
	- tests, like terrain_collisions: a cube pushed over an edge falls off rotating, a sliding cube tips,
	  a dropped tilted cube lands flat, a resting cube stays still, all at _10fps / _30fps too
- Gravity fields (terrain/gravity, 2026-11-23), more:
	- particles and water flow pulled by the field too, driven top down (from the chunk's field to what's in it, not
	  each particle looking it up) so it scales
	- the third person camera along a character's up
	- a test of walking on a wall (sideways gravity, a player's controls: only a ceiling's flip is tested)
	- dropped items, pickups and npcs with TerrainGravity (npcs have it: characters), check they cope
	- a sound for a gravity cube switched on, and its model showing which way it pulls (an arrow, the core's side)
	- terrain faces against a block vox that fills its block (a gravity cube) culled: drawn now, hidden inside it
	- a test that a cube saved switched on flips gravity again once loaded (the load's VoxelNodeDirty rebuilds it)

## Combat, Skills and Stats
- Gear stats in tooltips: i.e. a +5 movement speed item, its stat as a line in its tooltip
- General damage and defence stats (DamageStat, DefenceStat) with Physical and Magical tags; auras and projectiles
  deal magical damage
- A simple skill tree: hold a skill's unlock button to unlock it, with a screen shake and particles; a new game
  starts with 3 skills, to try each combat style
- Low health: the camera's view shrinks more (a camera property)
- A red screen overlay when you're hit
- Particles: destruction, skeletons dying
- Wounds, bleeding and stains (2026-12-28), part of the world's simulation. A design first (doc/design/wounds.md), then steps:
	- a wound is on the body part that was hit, by what hit it (a cut, a bite, a burn, a blow), and shows on its voxels
	- a cut or a bite bleeds: health goes slowly till it closes or is bandaged. It drips where one walks, and leaves a scent
	  ([senses](#characters-and-npcs))
	- stains: blood on the ground, walls, clothes and weapons. They dry, darken and fade, water washes them off
	- people react: a guard sees blood by a door, a healer sees a wound, a beast follows the trail
	- to decide: does a wound change what one can do (a hurt leg limps, a hurt arm swings weaker), what heals it (time, sleep, bandages),
	  which races bleed and in what colour (a slime, a skeleton), a setting to turn blood off
	- to find out: where a stain is kept, so many cost little and are saved with the land
- Attributes raise base stats as they go up; vitality raises health
- Particles round a character equipping gear (a buff)
- Debuffs scale with their skill's level: a debuff links its Skill, its Damage and Rate scaled by that skill's
  level (the realm's burn and poison are the base, skills/fun/on_hit.c)
- A countdown on screen while waiting to respawn (respawn_time, players/sys/state.c)
- Slime difficulty, after level 1 slimes were made weaker:
	- they're hard to hit
	- curve difficulty by stats, scaled by level too (speed and intelligence are, 2026-11-23)
	- the tentacle stops at other characters on its way too (blocks stop it now)
