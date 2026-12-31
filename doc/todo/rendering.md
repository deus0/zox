# Rendering
Rendering, XR, cutscenes, sounds: features to do, by module. The near queue is in [next.md](next.md).

## Rendering, Lights and Cameras
- [ ] a model's grids as big as the model, not its cube (2026-12-31): a body at Character Res 7 fills about 222 x 444 x 100 voxels of a 512 cube, so its grids are 400 MB where 30 would do.
  Till then one that fine is meshed on the cpu (`vox_gpu_depth_max`, src/meshing/meshing3/sys/vox_gpu.c)
- [ ] a grown body's whole model goes once its parts are cut from it (`spawn_body_set`), and is grown again when Character Res changes: it's kept now for that alone
- [ ] a body at Character Res 7 crashed the game as it was drawn, 25 minutes in with software drawing (2026-12-31). A crash in the body cutter is fixed since, whether it was that one is to be tried
- Light as soft as MagicaVoxel's render (2026-12-27, [design](../design/lighting.md)): shade that's soft at its edge, corners
  that darken, colour that comes off what's beside it. In compute (2026-12-27): the spread and the bounce are steps over the
  voxels, not maths added to the shaders that draw. A plan first, as light is the cpu's octrees now ([gpu meshing](../features/gpu_meshing.md)):
	- what draws reads it on the gpu and waits for nothing: terrain's meshes do already, characters and block models are
	  given theirs by the cpu (`character_light_system`, vodes' `lights.c`) and would look it up where they are drawn
	- the rules of the game can use it (2026-12-27): a chunk whose light changed has it copied back when the gpu's done (its
	  fences), into the light octree it has now, a few frames later. Light changes on an edit, not every frame, so it's little:
	  8KB a chunk 16 wide. They ask as now (`chunk_light_at`) and never know where it was worked out
	- for npcs' sight first (src/ai/sys/sight.c): how far one sees is by the light where the other stands, each race with its own eyes,
	  some good in the dark, some blinded by day. So whoever keeps to the shade is seen late, a torch is seen from far
	- then creatures that hunt in the dark or flee light, plants that grow by it, spawns
	- light spreads with its direction: a voxel holds how much goes each of the six ways, not one number. So a bounce leaves a wall
	  the way it faces, a table shades what's behind it from the lamp and not all round, and dark takes back what went that way
	- finer than a block near the camera, 2 or 4 a side, a level of the octree deeper: shade in the shape of the table, not its
	  block. Coarser further out, as the land's lods. A level finer is 8 times the voxels and directions 6 times the numbers, so
	  one block a voxel with directions is tried first and measured
	- light is taken away as now: a dark flood clears what's dimmer than the one before it, and whatever is lit another way fills
	  back in ([lighting](../features/lighting.md), sys/dark.c). The same rule a step at a time in compute, never the area redone
	- web has no compute and keeps the cpu's flood, into the same octree: a test holds the two alike, as the meshers'
	- nothing in it knows what a model is, a tree or a lamp (2026-12-27): it's by what fills a block, whatever put it there
	- [ ] a block dims light by how full it is, not only solid or open: the share of its voxels filled, by any model standing in
	  it, turned and moved ones too. The sky's and lamps' light lose that much through it. So a crown shades the ground, thin
	  leaves dapple it, a table is dark under, and it's light again once they're gone
	- [ ] the light's colour: lamps, fire and glowing blocks in their own (a channel each, or packed)
	- [ ] light that comes off a lit block, its colour in it: a red wall warms the floor beside it. One bounce of the flood, first
	  tried on a still room and compared with the same room rendered in MagicaVoxel
	- [ ] the sun from a side: what stands in its way is in shade, longer in the evening ([lighting](../plans/lighting.md))
	- [ ] two suns ([design](../design/lighting.md#two-suns)): a realm can have any number and their light is summed, but a camera gets one direction and colour
	  (the brightest's) and the sky draws one. So a second of each for the camera and the shaders, an orbit of its own for each (`DayLength`, `DayStart` are there, its
	  tilt isn't), and zoxel picks a realm's suns by its seed. Drawing two and lighting faces by both needs no shadows, those come with the sun from a side
	- each measured: the light's time a chunk, its memory, fps, on the headset too
- Settings that suit the device (2026-12-24): on a first run the game times a few seconds of play, then sets Downscale and the
  view distance by it. A slider moved by hand stays as it was put. Slow phones on web need it most, web draws at full
  resolution now
- Clouds a bit lighter
- Dust particles floating round the terrain (Ergo Proxy, dystopian vibes)
- Vulkan (handover: [vulkan.md](../engine/vulkan.md)): every part of [Vulkan rollout](../features/vulkan.md) is in; untried
  on a real android phone: rotation, restore and particle size (largePoints)
- A more natural walking camera: animate the head and body better, a tremble in the gait (think Resident Evil)
- Trail particles (like Unity's)
- Rain: instanced transparent cube drops from the sky that flatten (y scale) as they hit the terrain, generated drop
  sounds in 3D that feel like rain, grey and many more clouds
- Cloud voxes drifting through the sky, transparent
- Night: hostile undead npcs spawn at night (day and night is in, src/sky/fun/sun.c)
- Mirrors: a mirror block or surface shows the world reflected (see [cameras.md](../modules/cameras.md))
	- a render camera per mirror, its view the player's camera reflected through the mirror's plane, drawn to the
	  mirror's texture; an oblique near plane at the mirror so nothing behind it draws
	- needs camera draw order (mirror cameras before the main one) and culling masks (the player's own body hidden
	  from its first person camera but seen in mirrors)
	- only render mirrors in view and near, at a lower resolution, skip them when off screen (Disabled)
	- tst: a mirror in front of a coloured cube, the screenshot shows the cube flipped
- Portals ([portals.md](../modules/portals.md)), what's left:
	- between realms or dungeons: the other side's chunks streamed around the exit
	- in XR: a hand's ray through one; the views under OpenGL's multiview; their cost on the headset, and its defaults
	- sliders in Options for a view's resolution, distance, rate and depth (launch arguments now)
	- a mirror from the same view cameras, above
- A slight directional light over the AO on coloured voxes
- Texture outlines as a separate mask texture (0 or 1), so outlines are easier to change; a mask in the generation
  data to put different materials on frames
- Character draw distance of its own, in settings. Npc spawning (Npc Range), bodies' simulation (Sim Distance) and the land
  (Near and Far RD) are already three apart (read 2026-12-23), only how far characters are drawn follows the blocks
- Post processing sliders: vignette (a toggle now, zox_vignette), down to off; a noise setting for the skybox too (queued: noise-vignette-sky)
- Nicer fog
- Custom materials and shaders easier to add (components found from the shader file?)
- Glow tilemap: a block's glow per pixel, the tilemap's alpha (or a second map beside it) a texel's glow, i.e. a
  glow stone's veins or lava's cracks glowing and the rest plain; now BlockGlow is one strength for the whole face
  (doc/plans/hdr.md A3.1), and a baked block model's palette glow (ColorGlows) is lost in the tilemap
- Glowing eyes that animate: eye colours glow (ColorGlows, doc/modules/rendering.md) and pulse or flare (anger, magic,
  night); combine_vox_system merges palettes by colour, it needs to carry their glows (and keep a glowing and a
  plain colour apart)
- Gravity cores glow: a blueprint node setting a palette colour's glow (models/ins/block_blueprint.c), kept through
  its animation frames' models
- Outlines in xr: its eyes draw straight to their swapchains (xr/fun/eye_render.c), they need a render target with
  depth and mask and the pass before the swapchain; the setting shows greyed (unsupported) there till then
- Experiment: the outline pass on terrain too (blocks have outlines baked into their textures now), see if it reads
  better or replaces them (doc/features/outlines.md)

## XR
- walking round the room (room scale): the body catching up under the head should never tug the head (the view)
  along; the head should only follow the tracked head, and move through the world only by the stick (a niche case)
- XR exports on Vulkan only (CI's android_xr and desktop XR builds; the engine keeps OpenGL XR): once the Quest's
  Vulkan checks pass (both eyes upright, fps against GL, multiview), and with xr_sim_test run on Vulkan (lavapipe), so
  CI tests what ships
- desktop XR builds, x64 and arm (linux, windows): OpenXR's start-up without its android parts (src/xr/openxr/init.c:
  JNI, the android loader, XR_KHR_android_create_instance), the desktop loader in bsh/devops/xr.sh, Vulkan only (its
  XR_KHR_vulkan_enable2 path is the Quest's, not tied to a platform); CI jobs like android_xr, after the xr tests;
  tested headless on Monado's simulated headset (no PC VR here)

- 3D raycasting uis: rays from the hands (the controllers' aim poses, their pointer zevices) at 3D uis (canvas3
  panels, the 3D windows), hovered, clicked and dragged as a mouse's are, a ray drawn from each hand; tooltips on
  hover; then a 3D window's close button (rays on 3D lists and menus are in: tst xr_list_scroll, xr_menu)
- Pass-through 3D ui rays: let a canvas opt into passing a hand ray to the next visible canvas instead of always taking
  the nearest hit. Keep the shared pointer/2D element pipeline; add canvas filtering, not another element picker
- Hand huds as slow-orbit bracelets: the left hand carries the taskbar and map, the right the actionbar and stats. Use
  the generic `LeftHand`/`RightHand` device data and 3D canvas layout, with panels readable when looked at and gently
  orbiting the hand otherwise. Polish the orbit and head/hand following with `transforms/motion` lerp/slerp rather than
  snapping or adding UI-specific rotation code. Follow-up design, separate from the current actionbar follow and XR minimap removal
- XR body, what's left (xr/fun/body.c): confirm on a headset
- XR controllers vibrate: a `Rumble` on one (inputs, `rumble_player`) sent as OpenXR haptics, a hand's own hit on that hand
- XR scale: the voxel character is about 1m tall, the player's real arms and height aren't: controllers sit out of
  the character's arm reach (its arms point at them, straight). Scale the tracking space to the character (the
  world feels bigger), or the hands' offsets from the head by its arm length, or the character to the player
- XR turning option in settings: smooth (the default, the right stick turns the body left and right) or snap turns
  (smooth turns sicken some players)
- Punch in VR as a motion (inspired by Sword Art Online): the player's hands always drive the body's arms
  (xr/fun/hands.c, the body has to match the real hands or it disorientates); the punch skill only shows the
  movement (a ghost of the arm's ik path, bones/ik/sys/swing.c, dat/swings.c) and scores the real hand's path
  against it over its swing time: a close match does extra damage
- Android build of src/xr (not compiled since the cleanup, no NDK on the board); on a headset: the projection's
  flipped y with glFrontFace(GL_CW), and the mixed pose handed to OpenXR (doc/plans/xr.md)

## Cutscenes, Scenes and Film (pre launch, for trailers once gameplay is better)

- cutscenes module: a cutscene drives a character or a camera, with its mode (first person, free roam) and its camera
  settings (fov)
  - a cutscene's time
  - on game start: a cutscene of the camera flying around a town, with a Zoxel title
  - camera paths by curves (the curves module)
- curves module: curves refactored out of animations and plots into one module
- scenes module: loading, saving and spawning a scene (terrain, characters...), as realms do now for meta data
- film tool (bsh/tools/film.sh): loads a cutscene and records it, with its audio, into a video file in vid/
  (gitignored), for trailers later

## Sounds and Music
- [ ] a world that's heard ([sounds.md](../design/sounds.md), 2026-12-30), in this order:
	1. a bed of sound for a place, by biome and hour, a few sounds each, in 3D where they come from something: wind, leaves, insects, water
	2. rain, with the weather below: what it falls on, the roof over you, wind before it and drips after
	3. battle music that grows in from low, where it starts at once and a third louder than the overworld's now
	4. a bard who plays in the world (a tavern first, one of the structures), then a shop's radio: a song from a place, as sounds are
	5. a few notes under a dialogue by its mood
	6. an echo in caves, and what's heard through a wall or a shut door
- Music per biome: each biome its own track
- Battle music, later: a boss's own, more drums the more foes, a sting as the last one falls
- Synth instruments (a pad synth?), for a Metroid Prime like sound
- A harmonica (Zelda OOT's Song of Storms) or an accordion
- A town song: based on Song of Storms, more cheerful but still a bit eerie
- A different track while a dialogue is open
- Musicians' mistakes: now and then a wrong note (a neighbour), quickly corrected, or a little out of time
	- in perform_song; tst music_compose has to allow them (it checks every note is in key)
	- noise and detuning added to a note after it's made, per instrument entity
- Landing hard: damage and a thud by the fall's speed
