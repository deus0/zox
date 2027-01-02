# Colors

Colour maths and colour themes (src/colors, module `colorz`). Art and ui read colours from a theme by what they are
as colours, never hand set ones. What it should look like:
[design/colors.md](../design/colors.md). Research and what's next: [plans/colors.md](../plans/colors.md).

## Colour types

- `color` (rgba bytes), `color_rgb`, HSV helpers (`fun/hsv.c`).
- OKLCH (`fun/oklch.c`): `color_rgb_to_oklch`, `oklch_to_color_rgb` (out of gamut: chroma lowered, lightness and hue
  kept), `hue_wrap`, `hue_toward(hue, target, amount)`. L 0-1, C 0-~0.37, H degrees. Even to the eye, so ramps and
  ranges in it mean what they say.

## Themes

`spawn_color_theme(world, owner, seed)` makes a `ColorTheme`, the owner's child (its old one deleted), with 36
colours as its children, each a `ColorEntity` with three tags:

| Tags | |
|---|---|
| harmony | `ColorBase`, `ColorAnalogous`, `ColorComplement`, `ColorSplit`, `ColorTriadic`, `ColorNeutral` |
| lightness | `ColorDark`, `ColorMid`, `ColorLight` (dark leans blue, light yellow) |
| chroma | `ColorMuted`, `ColorVivid` |

- Components: `Color`, `ColorLCH` (its OKLCH), `ColorTemperature` (-1 cool to 1 warm, 0 grey).
- Links, made with the theme: `ColorDarkerLink`, `ColorLighterLink`, `ColorChromaLink` (its other chroma), `ColorBaseLink`,
  and `ColorMatchLinks`, the many it goes with.
- A theme's mood from its seed: chroma scale 0.55-1.6, lightness shift ±0.06, so realms differ.

### Its scheme

Thirty six colours are too many for one place, so a theme links the few its things are made of (`link_theme_scheme`, by a stream of its own):

| Link | |
|---|---|
| `ColorFirstLinks` | what they're mostly of: one lightness, a hue or two beside each other, a neutral |
| `ColorSecondLinks` | what goes beside that: a hue across the wheel, in the other lightnesses, and a neutral |
| `ColorThirdLinks` | the little that stands out: two more hues, vivid |

## What a colour is for

A model says what its colours are for and not which they are: a `ColorRole`, found by name.

| Role | |
|---|---|
| `primary`, `secondary`, `accent` | a thing's own by its seed, one of the scheme's firsts, seconds and thirds, each told from the ones before |
| `glow` | a light of its accent's hue |
| `signal`, `counter` | a realm's own two lights, across the wheel from each other, the same on all in it |
| `lamp` | the light of its rooms |
| `metal`, `dark`, `pale` | the theme's neutrals: steel, rubber and plaster with a little of its hue |
| `natural` | wood, leaves, clay: what it is, turned some of the way to the realm's hue |

- `color_of_role(world, owner, find_color_role(world, "primary"), designed, seed)`: the colour for a thing of that seed. With no theme it's `designed`. Any code can ask, the
  [builder](builder.md#colours-of-a-realm)'s materials do
- a designed colour's lightness is half kept: what was the dark part of a thing is still the darker
- `ColorPull` is how far a role goes from what was designed to the theme's, `ColorVary` how much each thing's own is off that

A game adds its own, or takes the place of one of these by another of its name:

```c
spawn_color_role_at(world, "banner", 1, 0.2f, zox_id(ColorComplement), zox_id(ColorMid), zox_id(ColorVivid));   // one place in any theme
zox_add(spawn_color_role(world, "primary", 0.5f, 0.3f), ColorFirst);    // a thing's own first, half as far from what was designed
```

### Lights

A light has no colour written anywhere, only a rule (`light_color`), so each realm's are its own:

- its hue is the thing's accent's (`glow`), or so many degrees round the wheel from the realm's own hue: `spawn_color_light(world, "danger", 180)`. 60 or more
  between two and they're told apart
- it's bright, and of the lightnesses that are, the one where that hue is both vivid and clear of what the realm's things are mostly of: its contrast. A yellow
  ends up lighter than a blue
- a realm's light is the same on everything in it, whatever the thing's seed

`find_color_theme_over(world, e)` is the theme of what e is in, for code that lights something. A portal asks for `portal_a` and `portal_b`, which only a game that
wants its portals in the realm's colours has; without them they're the skill's own.

Its material picks (`spawn_color_pick`) are roles too, all of the theme's.

### Dyes

`spawn_dyes(world, owner, dyes)` (`ins/dye.c`) makes the owner's dyes, its children: a `Dye` a rarity (core's tags), its hue one of the
theme's own, the rarer the more vivid (`rarity_ramp`, the theme's rarity colours are made by it too). `find_dye(world, owner,
rarity)` finds one. A realm's are a step of its own (`GenerateDyes`, after its theme), named by the game; its gear waits on them.
Test: `dyes`.

### Colours that go together

`link_theme_matches` links each colour to its matches (`ColorMatchLinks`): the vivid colours at least 75 degrees round the
wheel from it, of another lightness. A neutral has no hue to speak of and goes with every vivid colour.

A block takes its colours so (`spawn_model_motif`, src/models/ins/block_motif.c):

1. Its primary, `Color`, is its material's pick from the theme, varied by its seed.
2. `find_nearest_color_entity` finds the theme colour most like it, whose links are read. A mixed or varied colour has one too.
3. `find_color_match(world, colour, seed, 0)` follows a link by the seed: its `SecondaryColor`.
4. For a triad, `find_color_match(world, colour, seed, second)` follows another, 40 degrees or more from the second: its
   `TertiaryColor`.

A pick is ranked by what each colour is, not its place in the links, so a seed gives the same colours each run.

## Reading

```c
const color soil = find_color(world, realm, zox_id(ColorBase), zox_id(ColorMid), zox_id(ColorMuted), color_white);
const entity e = find_color_entity(world, realm, harmony, lightness, chroma);   // for its links
const color c = vary_color(soil, seed, 0.3f);   // a biome's or a kind's nudge, in OKLCH
const entity second = find_color_match(world, find_nearest_color_entity(world, realm, soil), seed, 0);   // goes with it
```

The owner is a theme or has one as a child (a realm, the game's own).

## Who uses it

- The game (zoxel/src/colors/sys/colors.c): a realm's theme at its clear stage; materials (`theme_pick_soil`..) and the
  ui's element styles as picks of tags.
- The models of `res/graphs/poly`, by their roles.
- The ui style ([uis.md](uis.md) Styles): its element styles' colours, picked from a theme, open ui restyled.
- Solid blocks' second and third colours (above).
- Block shades (src/models/fun/outlines.c `block_shade`): painters' ramps in OKLCH.

## Tests and tools

- tst `colors_oklch` (its matches too), `block_motif` (a block's three hues apart, its first the most of it),
  `colors_themes` (12 seeds' themes far apart), `colors_hsv`, `colors_roles` (16 things in each of 12 themes: a thing's three colours apart, things of a realm
  unlike and nearer each other than another realm's).
- `bash bsh/tool.sh color_themes`: themes as a grid, out/color_themes/<seed>_color_themes.png (the game's `--color-themes`, src/colors/dbg).
