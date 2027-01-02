# Sky

What is above the land: clouds and suns. Clouds are flat blocky boxes high above the terrain, children of the realm,
drifting with the wind and wrapping round the camera that hears sounds. Suns are light sources, children of each realm,
their day by the realm's clock, each at a place of its own as it goes round the land (`sun_orbit_system`); each camera's sky light comes from its realm's suns (`camera_sky_system`, doc/features/day_night.md).

## Components

| Component | What it holds |
|---|---|
| `Skybox` | tag, a link: the game's link to its sky entity |
| `SkyBlendLink` | tag, a link: the tween entity that drives a blend |
| `SkyBlendStart` | tag: its work is to start a blend to `SkyColorTarget` |
| `SkyColors` | dirty: its palette changed, its program takes it the frame after |
| `GameSky` | tag: this sky belongs to a game |
| `SkyBlend` | float: the blend from `SkyColorFrom` to `SkyColorTarget`, 0 to 1 |
| `SkyColorFrom`, `SkyColorTarget`, `SkyMenuPalette`, `SkyGamePalette` | a `SkyPalette`: `color_rgb top, bottom` |
| `MaterialSky` | `gint top, bottom, daylight`: a material's uniform locations |
| `Cloud` | tag |
| `CloudCentre` | float3: on a realm, where its clouds wrap round (the listening camera, in 2D who its terrain is made round) |
| `CloudField` | float: on a 2D realm, half as far as its clouds go across |
| `Sun` | tag: a light source in the sky, a child of its realm |
| `OrbitRadius`, `OrbitTilt` | float: how far from the land a sun goes round, and how far over its way leans, in radians |
| `GenerateSuns` | tag: a realm's suns to make, its work |
| `DayLength`, `DayStart` | float: seconds of its day; its time of day as its realm's clock starts, 0 midnight, 0.5 noon |

## Systems and events

| Name | File | What it does |
|---|---|---|
| `sky_colors_upload_system` | sys/colors.c | sends a sky's palette to its GPU program, the frame after it changed |
| `sun_orbit_system` | sys/orbit.c | moves each sun along its orbit by its realm's clock: up in the east, highest at noon, under the land at night |
| `camera_sky_system` | sys/camera_sky.c | writes `SkyTint`, `SunDirection` and `SunColor` from the suns of the realm, for each camera and anyone who senses: the direction is from their terrain to the brightest sun |
| `/hour <0 to 24>` | eve/hour.c | a terminal command: sets the time of day |
| `clouds_spawn_system` | sky3/sys/spawn.c | spawns a realm's cloud field once its generation ends, then keeps its `CloudCentre` on the listening camera |
| `cloud_drift_system` | sky3/sys/drift.c | moves clouds with the wind, wrapping round their realm's `CloudCentre` |
| `cloud2_centre_system` | sky2/sys/clouds.c | keeps a 2D realm's `CloudCentre` on who its terrain is made round |
| `cloud2_drift_system` | sky2/sys/clouds.c | moves 2D clouds with the wind, wrapping round their realm's `CloudCentre` |
| `skybox2_render_system` | sky2/sys/render.c | draws each visible `Skybox2` backdrop, a viewport-space quad |
| `sky_blend_start_event` | eve/_.c | on `SkyBlendStart`: blends from the current colors to `SkyColorTarget`, by a tween or a lerp |
| `sky_blend_event` | eve/_.c | on `SkyBlend` set: applies the palette lerped from `SkyColorFrom` to `SkyColorTarget` |
| `material_sky_ready_event` | eve/_.c | on `MaterialReady`: reads a material's uniform locations into `MaterialSky`, marks it dirty |
| `sky_restore_event` | eve/_.c | on `RenderingRestored`: relocates `MaterialSky` and marks every sky dirty |
| `game_sky_state_event` | eve/_.c | on `GameState`: sets the menu's palette with no game, the game's while its loading |

## Functions others use

| Function | Used by |
|---|---|
| `set_skybox_colors` (fun/colors.c) | src/debug/ins/tests.c |
| `request_sky_blend` (fun/colors.c) | src/biomes/sys/link.c |
| `realm_sky_light` (fun/sun.c): a realm's light now, and the way to its brightest sun from a terrain | src/npcs/fun/homes.c, `camera_sky_system` |
| `realm_hour_set` (fun/sun.c): a realm's time of day set | `/hour`, `--view-character-day` |
| `spawn_clouds2` (sky2/ins/clouds.c): a 2D realm's clouds, a graph's pictures far behind the ground | zixel |
| `initialize_game_sky` (fun/colors.c) | zoxel, zixel, zwarm, zeland |

## Tests

| Test | What it checks |
|---|---|
| `sky_blend` | shared transitions work without cameras, materials or a running game |
| `sky_colors_lost` | a palette set in the merge that ended the last one's Dirty still reaches the gpu |
| `sky_game_palette` | a game's own sky is set while it loads and a biome's asked for after it stays as play begins |
| `cloud_field` | a realm's clouds: their count, height, seed, wind drift and wrap, and drawn brighter than their sky |
| `clouds2` | a 2D realm's clouds: count, place, size, the same by seed, wrapping round who plays |
| `cloud_cleanup` | clouds' replacement mesh arrays are copied into their entities and temporaries freed |
| `day_night` | a realm's sun lights its cameras by the realm's time, and holds while the clock is paused |
| `sun_orbit` | a sun is where its hour puts it, under the land at night, and its light comes from there to a terrain |
| `sky_multiple_suns` | six noon suns sum to six units of light on a camera's `SkyTint` |
| `sky_day` | the sky shader through a day: dawn, noon, dusk and midnight |
| `sky2_view` | the Sky2 backdrop's gradient, a restored, resized, midnight-darkened and disabled view |
