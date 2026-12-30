# Senses

What someone sees and hears: who, where, how clearly and how long ago. It's anyone's, a player's character's or an npc's;
what they do about it (a line of text, a fight) is their game's or their mind's (src/ai).

`senses_add(world, e, sight, cone, hearing)` gives someone senses. From then on each one they sense is a `Sensed` entity of
theirs, found by its links: `zox_each_linked(world, SenserLink, someone, e)`.

## Components
| Component | What |
|---|---|
| `SightDistance` | metres they see one in full light with nothing in their way |
| `SightCone` | the cosine of half the angle they see in, -1 all round |
| `HearingDistance` | metres they hear one running, through walls too |
| `Sensed` | tag, a thing someone sensed; its `Position3D` is where it was last sensed |
| `SenserLink` | whose it is, it's deleted with them |
| `SensedLink` | who it is, none once they're gone |
| `Seen`, `Heard` | tags: it's seen or heard now, or was under 3 seconds ago (`sense_hold`: steps come and go) |
| `Clarity` | how clearly it was last sensed, 1 beside them to 0 as far as they can |
| `SeenAt`, `HeardAt` | when it last was, by its senser's clock |

How far and which way is worked out from where its senser stands now: `sensed_from`.

What's new is told by observers: `Seen` or `Heard` added is one just noticed, removed is one lost, and everything else about
it is set before the tag is. A `Sensed` is remembered 30 seconds (`sense_memory`) after it was last sensed, then deleted.

## How well
- Sight: in the cone, or within 2 metres all round, with no block between their eye and it (`sense_line_clear`). The distance
  is cut by the light where the other stands, down to 0.3 of it in the dark: the sky's that reaches them (`Brightness`) by
  how bright it is (`SkyTint`, kept by sky's `camera_sky_system`), or the blocks' near them (`BlockBrightness`).
- Hearing: by how fast the other goes, a run the loudest. One who stands still isn't heard.
- Less clearly than 0.1 (`sense_least`) isn't sensed.

## 2D
A 2D character (characters2) seen from above has the same senses, its distances in its terrain's tiles: a cone the way its
picture faces, no solid tile between (`tile_line_clear`, a liquid one is seen over), steps heard all round by a share of
`walk_tiles2`. Its `Sensed` has a `Position2`. It senses whatever is `Sensable`: 2D characters, pickups.

## Systems
| System | File | What it does |
|---|---|---|
| `sense_notice_system` | sys/notice.c | spawn: a `Sensed` for each living character someone senses and doesn't know of yet |
| `sensed_system` | sys/sensed.c | update, on workers: each `Sensed` kept true, its place, clearness, times and tags, or forgotten |
| `sense_notice2_system`, `sensed2_system` | sys/notice2.c, sys/sensed2.c | their 2D twins |

Characters come by a query, not by who's in a chunk: a chunk's list is read under its lock, and a raycast holds an octree
while it takes that lock, so a line of sight checked under it deadlocks.

Thirty npcs in a town with senses of 8 metres cost 0.13ms a frame to notice and 0.15ms of cpu over the workers to keep about
75 things sensed.

## Another sense
A `Sensed` needs no one behind it: a scent on the ground would be one with a place, a clearness and a time of its own
(`SmeltAt`, `Smelt`) and no `SensedLink`.

## Tests
- `senses_who`: ahead, behind, past the wall, too far, in the dark and at midnight, running and standing.
- `senses_who2`: the 2D ones: ahead, behind, past a rock, over water, walking, a thing on the ground, turned round.
- `sensed_lost`: its place goes with them while seen, stays when they're out of sight or gone, and is forgotten.
