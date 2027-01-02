# Rendering

## Module resources and renderers

Rendering owns shader compilation, material programs and the ordered render loops. A feature or game module describes a
material by its name and vertex/fragment shader files; it does not compile source or create a GPU program itself.
`spawn_shader_request()` and `spawn_material_request()` spawn the entities immediately with pending request tags. Saves
loads the shader source files, then a Rendering system in `zoxp_gpu_upload` fills the linked `Shader` and `Material`
entities. A short-lived `ShaderReady` or `MaterialReady` event lets the owning module read its entity link and fill its
material-specific uniform locations. No central startup function lists the game's materials. Request observers wake the
GPU system when a module spawns a resource after boot. A valid pending entity is not ready for use: GPU consumers check
its nonzero `MaterialGPULink` or `ShaderGPULink`, while startup consumers can wait for `ShadersReady`.

A module uses the general mesh renderer by composing mesh components and a `MaterialLink`. Add a specialised renderer
only when its draw behaviour genuinely differs: instancing, material batching, transparency order or a custom vertex
layout. Measure batch cost against individual draws before adding one solely for performance. A specialised renderer is
still an ordinary ordered ECS system, registered with the 2D or 3D render loop and `RenderOrder`; Rendering does not
call a feature-specific function. Both paths use the same material and shader entities.

GPU work belongs in its explicit phase, not in importer callbacks. GPU loss and restoration use `GpuDispose`,
`GpuRestore` and resource-owner observers. Modules that depend on restored core rendering resources react to
`RenderingRestored` instead of relying on module import order.

## Post processing

A render camera (the game's, each split screen player's, each viewport camera's: doc/plans/hdr.md A5) draws its 3D
view into a render texture, and the canvas draws that texture through one pass
(res/shaders/render_texture_rgb.frag and _rgba.frag): outlines, blur, bloom, colour grading, the tonemap, noise,
under water tint, vignette, eyelids and pixelation.

- [post_processing](../../src/rendering/cameras/post_processing/_.c), a submodule of render cameras, holds it all:
  the effects' values on a camera (`CameraBlur`, `CameraVignette`, `CameraTint`, `CameraLids`, set on the camera3
  prefab by its pre), the Post Processing, Camera Outlines, Tonemap, Bloom, Noise, HDR, Vignette, Colour Grading and Pixelation settings and flags, and
  the colour target's format (half floats while a tonemap or bloom is on, with mips for bloom, doc/plans/hdr.md).
- **Post Processing** on the Video tab, a toggle group (doc/modules/uis.md): the others are under it
  (`SettingGroupLink`), shown while it's on. It switches live: its setting observer updates the camera prefabs and existing
  screen cameras, deletes their render textures and draws direct when off, or uses the same screen-texture helper as
  the boot path when on. `RenderCameraDirty` scopes gpu buffer creation to that change; the same window and camera
  entities stay live. Render-frame cameras inside ui panels keep their textures. In XR it switches the eyes' pass.
- As a render texture draws, its pass reads its camera's effects (post_processing/fun/pass.c, called by rendering2's
  render_ui): nothing is copied onto the material.
- The pass' material: [rendering2](../../src/rendering/rendering2/mat/render_texture.c), a material per render
  texture.
- Tests: ui/render_textures/tst (eyelids, hdr_target, post_processing_toggle and its raw-boot variant), they need geometry's cube.

### Colour grading

A camera's own look over its whole view ([grading.c](../../src/rendering/cameras/post_processing/fun/grading.c)), a
component a value:

| On the camera | Range | As drawn at |
|---|---|---|
| `CameraGrading`: how much of its grade shows | 0 to 1 | 0 |
| `CameraExposure`: stops, each doubles the light | any | 0 |
| `CameraContrast`: round middle grey | 0 up | 1 |
| `CameraSaturation` | 0 (grey) up | 1 |
| `CameraTemperature` | -1 (cool) to 1 (warm) | 0 |

- The **Colour Grading** setting (`--grading` / `--nograding`, off by default, on in zeland) puts the tag
  `CameraGraded` on every camera with a grade, or takes it off. Its values stay, so it comes back as it was.
- Every game camera has a grade: warm and rich, for outdoors (post_processing/set). A game gives its camera, or the prefab, its
  own: `camera_set_grading(world, camera, 1, 0.1f, 1.1f, 1.3f, 0.35f)`, or sets one value alone (`zox_lerp_float` eases it).
  On from the start: the game sets `zox_color_grading = 1` as it's imported, as zeland does. What a player saved goes over it.
- A camera without `CameraGrading` (an extra viewport's), or with 0 (a render frame in the ui), is drawn as it is.
- The pass reads its camera's as it draws and calls `zox_grade` (view.glsl) in both shaders: after the bloom and before the
  tonemap, so what it brightens past 1 rolls off with the rest. The ui and alpha aren't graded.
- Not in XR (the setting's greyed): an eye's 3D uis are in the picture its pass draws.
- Tests, by name: `grading_setting`, `grading_views` and `grading_views_alpha` (the rgb and rgba shaders).

### Pixelation

A camera's view in big square pixels ([pixelation.c](../../src/rendering/cameras/post_processing/fun/pixelation.c)). The 3D view is
drawn as ever, its geometry, light and depth whole; the pass that puts it on the canvas reads it a big pixel at a time.

- **On the camera**: `CameraPixelRows`, how many of them high its view is (270, 4 pixels each at 1080p; zeland's 216, 5 each), 0 none.
  Rows, not a size, so it looks the same at any window size, Downscale or split screen. Each is a whole number of the texture's pixels
  (`pixelation_cells`), so 270 rows at 720p are 240. A game sets the prefab's, or one camera's, at any time.
- **The setting**: **Pixelation** (`--pixelation` / `--nopixelation`, off by default, on in zeland) puts the tag `CameraPixelated` on every
  camera with rows, as Colour Grading does its own; neither touches the other. Both are saved by the settings file as any setting.
- **The defaults**: both effects' values are on the prefabs a game's cameras come from (`add_prefab_post_processing`), their tags are
  not: an observer on the values tags each as it spawns if its setting's on.
- **In both shaders** (rgb and rgba): `zox_pixel_at` (view.glsl) moves the place read to its big pixel's middle, and everything after
  reads there. The colour is 4 taps in it (one flickers as the view moves), read past the derivatives, which jump between big pixels
  (they'd pick a bloom mip there). Alpha goes with it.
- **Outlines** are a big pixel wide at least. A step that far off is much nearer on a slope too, so what counts is nearer than the surface
  goes on to (`zox_outline_slope`): without it hills smeared dark.
- **Gpu**: nothing of its own, no texture, target or pass: one uniform (`pixel_cells`), so nothing to make, resize or restore.
- The ui is on the canvas over it, sharp. Not in XR (greyed), as Colour Grading.
- Tests, by name: `pixelation_setting`, `pixelation_views` and `pixelation_views_alpha`, `effects_saved` (a saved choice over a game's
  default, any game). To see them: zeland's `bash bsh/looks.sh`.

## Vertex colours and glow

How a vertex's colour reaches the shaders, per mesh path (2026-11-27, block glow, doc/plans/hdr.md A3.1):

| Path | Per vertex | Glow from |
|---|---|---|
| CPU terrain (and water) | rgba bytes (`MeshColors`): rgb its light, all three the same | alpha: its block's `BlockGlow` value on its faces (`get_block_glows`; lit fully when above 0) |
| CPU vox models, skeletons, poly terrain | rgba bytes: the palette colour, darkened at corners | alpha: its palette colour's `ColorGlows` byte (poly terrain 0) |
| GPU meshed vox models | one 32 bit value: r, g, b and a 4th byte | the 4th byte: the palette uniform carries `ColorGlows` there, ao keeps it, greedy merges by it |
| GPU meshed terrain | the face's 4 corner lights in a 32 bit value; the position's w packs the block's glow | the compute shader finds the glow in the block's number, the draw reads it from w |

- Alpha is glow, not see through: a slime's shell is its own mesh with an `alpha` uniform.
- Shaders: terrain `(glow > 0 ? 1 : light) * (1 + glow * 3)` (a glowing face is lit at night too), vox models, instances
  and bones `colour * (1 + glow * 3)`. Past 1 needs a render camera's half float target; bloom and the tonemap bring
  it back to the screen.
- Glow is a value carried with the data, not a material or mesh of its own: new glowing things set a value (a block
  tag, a palette colour's byte, a particle's), with no new render system.
- Uploads are 4 bytes a vertex on every backend (vulkan's rgb8 fallback is gone).
- Palette glow: `ColorGlows` (colors), a byte a palette colour beside `ColorRGBs` (empty: none), on every vox prefab;
  a generator sets it (the street lamp's glass, models/generation/furniture.c), clone_vox_system copies it to block
  voxes, the meshers read it from the palette's owner. Not yet: combined models (combine.c, characters), .vox files'
  emission, blueprints (gravity cores).
- The gpu greedy merge's flags sit in its run word (bits 30, 31), so a face's colour keeps all 32 bits.
- Tests: lights/tst glow_view (cpu meshes on gl, gpu on vulkan), terrains/voxel/tst glow_views and lamp_views (a
  street lamp's glass, `bsh/tools/view_glow.sh --lamp`).

## Lit meshes

Flat shaded colored meshes lit by a sun (2026-11-27, doc/plans/poly_terrains.md step 7): the poly terrain, zeland's
capsule.

- How a mesh draws is its `MaterialLink`. A mesh linking `material_colored3D_lit`
  ([colored_lit.c](../../src/rendering/rendering3/mat/colored_lit.c)) is lit; every other colored mesh draws with
  `colored3D` as before (no link, or a data material like a slime gel's `TransparentMaterial`), its light baked.
- One query, one system ([vox_render.c](../../src/rendering/rendering3/sys/vox_render.c)): `vox_render_meshes` reads
  the same mesh data for both, groups a table's meshes by material, then draws each group with its material bound once.
  Tags pick render systems, links pick materials: no tag marks a lit mesh, so tables stay big.
- No normals stored: a face is a triangle with its own 3 vertices, and the shader takes its normal from the screen
  (`dFdx`/`dFdy` of the world position), turned to face the camera so vulkan's flipped y can't flip it. Smooth meshes
  would need `MeshNormals`.
- Light: `(ambient + sun * max(0, n . sun)) * the sky's light`, times the colour; glow (the alpha) is added unlit.
  Its sun is still three settings ([light.c](../../src/rendering/set/light.c)): `render_sun_direction` (the shader's
  `lit_sun_direction`), `render_sun_light`, `render_ambient_light`, till it reads the realm's sun (doc/todo/next.md).
- Spawning one: `spawn_lit_mesh(world, parent, position, vertices, indices, colors)` (prefab `lit_mesh`), or a
  variant of the prefab with an observer building its mesh, as [capsules](../../src/geometry/capsules/_.c) does:
  `spawn_capsule_mesh(world, parent, radius, height, color)`, its shape `RadiusFloat`, `HeightFloat`, `ColorRGB`,
  built again when it's given `Dirty`.
- Tests: ui/render_textures/tst lit_mesh (gl and `--vulkan`, the same numbers), capsule_mesh, capsule_rebuild, zeland_walk,
  poly_views.

### Studio light

Models and bodies lit by how their whole surface curves, as the picture tool lights them. Studio Light in the video settings, on by default but on a headset, a phone
and the web, where it is still to be tried (`--nostudiolight`, `--studio-light`). Studio Shadows is off by default (`--studio-shadows`).

- Off, a face's light is baked in its mesh's colours by which of 6 ways it faces. On, the colours are its own and `vox_studio.frag`
  lights each pixel from the model's light box, a 3D texture as big as the model (4 bytes a voxel: how the surface faces there, how much sky it sees).
- A box is made only once its model is drawn (`light_volume_ask`, the renderers'), on the workers, `light_volume_ms` a frame each, then put on the gpu and kept.
  Voxels that change drop `LightVolumeAsked`: the old box stays till the new one is there. Code: [src/lights/studio](../../src/lights/studio/sys/light_volume.c). Test: `light_volume`.
- Its sun is the realm's ([sky.md](sky.md)): it comes round and sinks with it, and the moon stands over from it at night. Its height is held between 9 and 40 degrees, as a sun
  overhead leaves faces in the shade of their hair. To see a day: `--view-character eve --view-character-day 288` ([view_character.c](../../src/npcs/dbg/view_character.c)).
- What's flat (a door, a sign) has none and keeps its wall's light.
- Cloth a voxel thick has air on both its sides, so it faces across its sheet, out from the body, and its inside is lit the other way round. A thin lock of
  hair spreads one way alone and faces out from its own middle. Just off a body (a skirt under a waist) the narrow air behind it counts as solid, or it
  would face along the gap. Test: `light_sheet`.
- A bend opens gaps that saw no sky as the body stood, so a body's voxels see at least 0.35 of it (`least`).

### Smooth models

Models and bodies drawn without their steps. Off by default: Smooth Models, under GPU Meshing in the video settings, shown while that is on, or
`--smooth-models`. What's made while it's on has a `SmoothMesh`. The gpu makes it, or the cpu where the gpu can't: no compute, or finer than its grids (`vox_gpu_depth_max`).

On the gpu (`smooth_stage` in [gpu_mesh.c](../../src/meshing/meshing3/fun/gpu_mesh.c)), after its faces are written as blocks:

- Each corner of the surface goes once into a table in the scratch buffer. The table is as big as the surface, not the cube it's in.
- A corner settles between those it's joined to, over 8 steps. That shrinks a round thing, so what it took settles as well and is given back: a ball
  ends 0.08 voxels off its true surface, 0.34 as blocks.
- None goes over half a voxel, or 0.15 where it's a voxel thick, so fingers and thin gaps stay.
- It's the same faces as blocks, 4 corners each with a colour, so an eye or a brow keeps its edges. They aren't merged (`zox_greedy_mesh`).

On the cpu ([marching3](../../src/meshing/marching3/_.c)), marching cubes on the workers:

- On the voxels' own grid: a cube's corners are 8 voxels' middles, and a point starts on the face between a solid voxel and air. A flat wall is where it was.
- Each point then settles between its neighbours along its own side of the grid, never past a voxel's middle.
- A triangle where colours meet is cut half way between them, so an eye isn't smeared nor a brow a saw.

A body's faces are the same ones as in blocks, so they keep the bones and weights they have and bend as before. One too fine for the gpu stays in blocks:
the cpu's triangles have no faces to weigh.

In the studio light each pixel blends the 8 voxels round it.

Tests: `gpu_smooth` (on both backends, a body's bones too), `marching_surface`, `smooth_models`. To see one: `bash bsh/build.sh studio --run --model <a .graph file> --smooth`, with
`--cpu` for the cpu's and `--times` for how long each takes (in a `--release --logs` build).

## Sky, day and night, fog

The camera's view, one uniform block every 3D shader gets as it loads ([view.glsl](../../res/shaders/view.glsl),
[Shaders](../howto/shaders.md)), uploaded once a camera (`render_view_upload`, src/rendering/dat/camera_renderer.c).

- **The sky's light:** a realm's `Sun` (src/sky), a light source child of the realm its game spawns in its solar
  generation step (zoxel: zoxel/src/world/sys/solar.c, its sunset from the seed), its day the realm's clock
  (20 minutes, stopped while paused). `camera_sky_system` sets each camera's `SkyTint`, `SunDirection` and
  `SunColor` from its realm's suns (doc/features/day_night.md). World shaders multiply their colour by
  `zox_lit(sky, block, glow)` (res/shaders/view.glsl): glowing colours keep their own light, the 3D uis are unlit (`textured3D_unlit.vert`).
- **The sky** ([skybox.frag](../../res/shaders/skybox.frag)): by direction, the biome's colours from the horizon up,
  a square sun crossing it, a glow towards it low down in the realm's sunset colour (from its seed), stars at night.
- **Fog** (view.glsl, `zox_fog`, the end of every 3D fragment shader): per pixel, from its depth back through the view.
  - Its colour is the sky's horizon behind it, the sun's glow too, so far terrain melts into the sky, at sunset too.
  - Height fog: thickest under `FOG_BASE` (16m), halving each `FOG_HEIGHT` (40m) up; `FOG_HAZE` a little up close.
  - Under water (a thick fog: the camera's `Underwater`) it's the water's blue, no height or glow.
  - XR's eyes fog with the camera's sky colour, as screen cameras do.
- **Precision:** the block's members are `mediump` (gles: one precision in both stages); the fog's distances are
  `highp` locals (far depths overflow a half float). Fragments write their output once from locals (vulkan,
  lavapipe drew nothing reading it back). Not yet tried on the Mali (the Khadas).
- Tests: sky/tst day_night (the sky's light through a day, paused), sky_day (the screen at dawn, noon, dusk and
  midnight from a bare realm and camera), terrains underwater, the view tests (body_views, gpu_mesh_views, instance_views).

## Compute shaders
Rules for a shader that writes a mesh, i.e. [gpu_mesh.c](../../src/meshing/meshing3/fun/gpu_mesh.c)'s:

- **Never store vertices in a loop over a face's corners.** The Adreno 750's compiler (Xiaomi 14, Vulkan) loses the places of
  corners 1 to 3, so half of what's drawn is missing or bent. A function owns one corner, and is called four times by hand:
  `emit_vertex` (blocks), `greedy_vertex` (models)
- The loop that writes faces has no other work in it: what's counted first (stage 0) is counted in a loop of its own, not by a
  branch on the stage inside the writing one
- A PC, an emulator and Waydroid draw the bad shader right, so passing there says nothing about a phone: look at it on one
- One shader has more than one emitter. A fault found in one is looked for in the others: the blocks' was fixed on 2026-12-06,
  the models' kept its loop till 2026-12-26
- **Never take a byte out of a uint by `(i & 3u) * 8u`**, call `byte_of`: an NVIDIA driver took another cell's shift
  ([the fault](vulkan.md#nvidia-a-byte-by-the-wrong-shift-2026-12-27))
- `bash bsh/tst.sh lint_style` fails on a `vertices[..]` stored in a loop, and on that shift
- The drivers' faults met so far, and how to find the next: [vulkan.md](vulkan.md)
- How the fault was found: [voxel_meshing.md, Android bugs](../features/voxel_meshing.md#android-bugs)

## Notes

- Particles, points and instanced meshes: [particles.md](particles.md).
