# Feet as physics

A planted foot presses on the ground by its leg's muscles, and the ground's push back is what moves and holds the body. Nothing else does.
Decided 2026-12-30, the first step before a brain balances anyone ([neurals.md](neurals.md#keeping-a-body-upright)). Steps 1 to 3 are built for
npcs ([what came of it](#what-came-of-steps-1-to-3)), 4 and 5 aren't.

## Today

What the muscles do at a planted foot doesn't move the body. The body is a box moved by pushes, and a leg is bent to fit between it and its foot
(`touch_stand`). These move, hold or turn it from outside:

| What | Where | Goes in |
|---|---|---|
| the push after its tip | `balance_carry`, `Acceleration3D` | step 3 |
| 35% of a shove tips it, the rest slides its feet too, and a foot left behind drags 80% of the way | `balance_tip_share`, `balance_slide_share` | step 1 |
| the ground's drag on its whole body, 6 a second | `friction3_system` | step 1 while it's on its feet |
| the push it walks by | `character3_move_system` | step 4 |
| the torque that keeps its box upright | `balance3_system` (`Balanced`) | step 5 |
| the turn it falls by, and gets up by | `balance_fall`, `balance_rise`, `Alpha3D` | step 5 |

The ground holding its box up, and lifting it onto a stair, stays. That's a later plan.

### How often one falls

Eight of a kind on real ground for a minute each, 30 frames a second. A shove is a speed given all at once, each at its own moment and from its own
side, 113 of them. A hit in the game is 1.5 to 3.5 m/s. In brackets, falls a minute.

| Shoved at | Villager, stone | Guard in plate, stone | Villager, ice (0.15) | Guard, ice |
|---|---|---|---|---|
| nothing: standing, walking, running | 0 | 0 | 0 | |
| nothing: stairs, a slope | 0 | | 0 (stairs) | |
| 3.5 standing | 0 | 0 | 0 | |
| 3.5 walking | 1% (0.12) | 7% (1.0) | 0 | 0 |
| 3.5 running | 11% (1.5) | 12% (1.6) | 0 | |
| 3.5 on stairs, on a slope | 1%, 0 | | 0 (stairs) | |
| 5 standing | 0 | | | |
| 6 standing | 31% (4.4) | 29% (4.1) | | |
| 7 standing | 85% (12) | | | |

- Walking and shoved at 3.5 it's 4% at 60 frames a second, 1% at 30 and 15. It was first counted as 10% at 60: some of those kicks were given twice, by the count's own
  rounding
- Ice is no harder than stone today. The balance never asks what the ground is

### What 30 of them cost

Microseconds a frame, every worker's added up, 60 frames a second, release, lowest of three:

| | collisions | muscles | feet | leg ik | arm ik | balance | move |
|---|---|---|---|---|---|---|---|
| standing | 1390 | 2640 | 155 | 199 | 102 | 33 | 14 |
| walking | 1547 | 2794 | 183 | 202 | 103 | 36 | 51 |
| shoved | 1449 | 2685 | 160 | 198 | 105 | 51 | 15 |

## What came of steps 1 to 3

Built 2026-12-30 for npcs that are near. A player's body, a headset's too, goes on by today's way until it's been tried by hand, and so do copies over the
network, bodies far off and those without legs. Which it is, is what the body has (`StandsOnFeet`). How it works: [bones.md](../modules/bones.md#on-its-own-feet).

Falls of 113 shoves, 30 frames a second unless said, today's before the arrow (two numbers where two counts differed):

| Shoved at | Villager, stone | Guard in plate, stone | Villager, ice | Guard, ice |
|---|---|---|---|---|
| nothing, 10 minutes each: standing, walking, running, stairs, slope | none | none (walking, running) | 0, 0.1 to 0.4 and 4 a minute (standing, walking, running) | 0.9 and 4.3 a minute (walking, running) |
| 2.5 standing, walking, running | 0, 1, 0% → 0, 0, 0% | 0, 3, 2% → 0, 0, 0% | 0, 0, 0% → 57, 27, 29% | |
| 3.5 standing, walking, running | 0, 1, 11% → 5 to 12, 0, 0% | 0, 7, 12% → 0, 0, 0% | 0, 0, 0% → 38, 29 to 35, 12 to 15% | |
| 3.5 at 60 frames a second | 0, 4, 12% → 0, 0, 0% | | | |
| 3.5 at 15 | 0, 1, 5% → 0, 0, 0% | | | |
| 3.5 on stairs, on a slope | 1, 0% → 0, 0% | | | |
| 5, 6, 7 standing | 0, 31, 85% → 0, 18, 95% | | | |

The balancer's betters, one at a time:

| | 2.5 standing | 3.5 standing | 2.5 walking | 3.5 walking | 3.5 running | |
|---|---|---|---|---|---|---|
| the ground's push, a step in 0.15 s | 96% | | 13% | | | |
| a step in 0.10 s | 0% | 58% | 2% | 2% | 17% | |
| steps as far as a whole leg, not 3/4 | 0% | 58% | 9% | 17% | 23% | worse, taken back |
| a press half or twice as far past where it'd rest | 0% | the same | 11% | | | no help, taken back |
| it's over at a whole leg past its feet, not 85% | | 0% | | 0% | 4% | but 32% standing at 60 |
| a step in 0.08 s | | 0% | | 0% | 3% | the same at 60, 6% at 15 |
| a foot comes down only as far as its leg gets by then | 0% | 0% | 0% | 0% | 6% | it slid 6 cm in after it was down |
| a foot out of its leg's reach comes off, whatever the other does | 0% | 0 to 12% | 0% | 0% | 0% | it was dragged up to 15 cm |

Not needed so far, so not built: ankles, arms, the hips' own turn.

- The next step begins as one lands, by the feet as they were
- Quicker than its feet can come round under it (6.4 m/s for a villager) it falls. Without that one shoved at 13 ran it off
- Shoved it now goes further, as nothing but its feet slows it: standing and shoved at 3.5 about 2 m, today 0.7
- **A planted foot still slides over 1 cm on stone at times**, one of the things to stop at (below). Shoved standing, walking, running and stopping it's 0. The furthest, today's
  before the arrow:

  | | 30 frames a second | 60 |
  |---|---|---|
  | villagers and a guard cross stone, one shoved at 3.5 | 9.0 → 4.6 cm | 8.3 → 0 |
  | shoved at 3.5, standing | 16.5 → 0 | 15.5 → 0 |
  | stairs | 1.1 → 1.1 | 2.0 → 2.6 |

  The 4.6 is a trailing foot pulled along for a frame or two: its hip has gone further than its leg reaches. To lift any foot more than 3% of a leg off where it's
  held was tried: stairs at 60 came to 1.4, the crossing stayed at 4.6. Taken out again
- **Not in it: what a muscle has.** The push is bounded by where its feet are and by their grip, not yet by a leg's strength (2 above), so a limp or tired leg gives as much
  as a fresh one
- What an npc's hands push against counts as a shove, not as its own doing (`balance_meant` is the other way's). An npc at a crate hasn't been tried
- A foot on a smooth terrain has a stone's grip: it has no blocks to ask

What 30 of them cost, as [today's](#what-30-of-them-cost) was measured, today's before the arrow:

| | feet | balance | move |
|---|---|---|---|
| standing | 155 → 156 | 33 → 324 | 14 → 13 |
| walking | 183 → 186 | 36 → 322 | 51 → 40 |
| running | 183 → 195 | 35 → 329 | 51 → 43 |
| shoved | 160 → 161 | 51 → 332 | 15 → 14 |

**The balance takes 280 to 295 µs more, over the 200 to stop at.** Collisions, muscles and arms are as they were, within their spread. About half of a body's balance is
`balance_centre`: the weight of all its 45 bones added up each frame, where today only one shoved needs it. A third is finding its feet among them, a tenth the rule itself.
Its centre of mass at rest never changes. Kept on its skeleton as it's built, and its height taken from that and not from its pose now, about half would go, which should leave some
140 µs more than today (worked out from the shares, not measured). It isn't built: it's one more thing kept, and a crouched body would count as a bit too tall.

The view, on a body given `StandsOnFeet` in the simulator: 1.280 m/s of the stick's 1.280, turned and tilted 0 as it's knocked over, the wall, water, leaning and looking down
as they were. Bare (`stand_view`): stood a minute it goes 0.00 mm, shoved at 3 it goes 1.52 m straight there with nothing back, its body up to 18 cm off it on the way.

**Where it stands by the marks set below.** Good enough is met. Two of the things to stop at are too: the cost, and feet sliding over 1 cm at times.

## A quick player on its own feet

Tried 2026-12-31 on zeland's player (a metre tall, 3.2 m/s walking, 5.4 running, steered by `move_quick`), 60 frames a second, by its feel tests. Not switched on:

| | As it is | On its own feet |
|---|---|---|
| to 90% of its speed | 0.22 s | 0.48 to 0.68 s |
| to a stop | 0.27 s | over 0.8 s |
| running | 5.4 m/s | 3.2, no faster than it walks |
| off the way it's asked, sideways and round a turn | 3 degrees | 15 to 35 |
| shoved at 3.5 standing | goes 0.85 m, keeps its feet | falls |

- Its legs push it by about 7 m/s² at most, as far as a foot is from under it. Its walk asks for 26, and 40 to stop. To get there: a lean into it before the
  push (its middle ahead of its feet), quicker steps, and more than one foot's reach
- Till then its feet follow its move, but a shove is its balance's: its legs go with it till it's gone (`balance_shove`), where its move used to brake it off at once

## Better grip alone makes more falls

Tried 2026-12-30 by three numbers in today's rule, then put back: feet that hold, so all of a shove tips the body and none of it slides.

| Shoved at | Today | Feet hold | And no hidden push |
|---|---|---|---|
| 1.5 standing | 0 | 0 | 20% |
| 2.5 standing | 0 | 75% | 99% |
| 3.5 standing | 0 | 99% | 99% |
| 2.5 walking | 4% | 26% | 85% |
| 3.5 walking | 2% | 88% | 87% |
| 2.5 running | 2% | 20% | 71% |
| 3.5 running | 11% | 80% | 81% |

The sliding feet are what saves people today. A foot that sticks trips its body. Grip is still first, as it's true and ice needs it, but the balancer has to make up for it.

How much it can: a villager's middle is 0.45 m up, its leg 0.34 m, its foot 4 cm each way. Tipping doubles about every 0.15 s. With steps a whole leg long,
one after the other for as long as it takes, the hardest shove its feet can ever catch depends only on how quick they are:

| A step takes | Hardest shove |
|---|---|
| 0.15 s, today's quickest | 1.9 m/s |
| 0.10 s | 3.2 m/s |
| 0.08 s | 4.1 m/s |

So quicker steps matter most, and a hit in the game (up to 3.5) needs them near 0.1 s. This is reckoned, but the trial agrees: none fell at 1.5, most at 2.5.

## How it works

1. **What it wants.** `balance_system`, on the skeleton's row as now. The tip is no longer a number beside the body: it's where the body's middle really is
   over its feet. Out come where to press, and where to step
2. **What the leg can.** That press is a turn of the hip, the knee and the ankle. Each gives what its muscle has (`JointLoad`, `MuscleTone`), so a limp or
   tired leg gives less. First to check: a muscle's strength is 8 times its own limb's weight, and a leg carries all of a body, a guard's 38 kg (a villager is 20)
3. **What the ground holds.** Sideways no more than the grip times how hard that foot presses down. Past it the foot slides, and the body gets only what's left
4. **What the body gets.** The sum over its feet, a push and a turn, in one new value on the body: `GroundPush3D`

**One writer.** `GroundPush3D` is written by the feet's system alone, whole, never added to. The body's own step (`friction3_system`, and its spin's) reads it from its
own row. So none is lost between workers, and no merge or phase is added. Kicks and the rest stay in `Acceleration3D`. It's also what
[phases.md](phases.md) asks for, a push that is its giver's.

**Grip.** The number is there already: `BlockFriction`, 1 for a block, 0.15 for the game's ice. `GroundFriction` is one a body, from under its middle, so each foot
gets its own (`FootGrip`) where `collision_feet` already looks up its block. One foot on ice and one on stone then works by itself.

- To start with, sideways at most 1 times the press. The furthest a leg reaches needs 0.75, so on stone a foot doesn't slip
- On ice that's a foot over 7 cm from under the body's middle. One shoved as it walked had its feet 6 and 16 cm off, so people slip by walking, more by running, stopping and turning

**Frame rates.** The tip is worked out exactly for a frame however long, as now, and the push is what gets the body there. There's no spring to shake.
Checked at 60, 30 and 15.

**Slopes and stairs.** Each foot presses at its own height on its own block. On a slope the grip is along the ground, so a steep icy one slides.

**No legs, far off, or someone else's.** No `GroundPush3D`: slimes, bodies far off and copies over the network go on by today's pushes and drag. Coming near, a body keeps its speed.

**In the air, dead, asleep, held.** Taken off, as the balance is let go now.

## The view

The headset's view turns by the headset alone. Its place is the body's *standing place*: the body's place less its tip, so where it would be stood straight over its
feet, eased over 0.25 s as a step lands. The stick's lead and the real room's steps go on top as now. Fallen, it holds as it does now.

In numbers, in the simulator (`xr_look_down`, `xr_lean`, `xr_body`, `xr_stick` pass as they are, one new test):

- stood still a minute, the view goes less than 1 mm
- shoved at 3, it goes to the new place and never back: its way is at most 5% longer than straight there. It turns 0 and its height stays
- by the stick it goes at the stick's speed within 1%

On a flat screen the camera is on the head, so sway shows. It takes a share of it, as it does of the walk's bob (0.3).

## Steps

Each is filmed beside today's from the same shoves (`view_motion`) and counted by the same table. 1 to 3 land together: 1 alone is worse than today.

| | Step | Changes | Film |
|---|---|---|---|
| 1 | grip: each foot has its block's, slides past it, drag and shoves go through the feet. Counted alone | `collision_feet`, `feet_plant_system`, `balance_support_get`, `balance_tip`, `friction3_system` | shoved on stone, on ice |
| 2 | the view on the standing place, before anything sways | `xr_body_now`, `head_camera_bob_system` | first person, shoved |
| 3 | the ground's push moves the body, `balance_carry` goes. The balancer better, one at a time, each counted: quicker steps, the next begun as one lands, hips over the feet, ankles, arms | `balance_system`, `feet_plant_system`, `GroundPush3D`, `physics3` | shoved at 1.5, 2.5, 3.5, then **the ice film** |
| 4 | walking and running by the legs: the move only says how fast, feet land and press for it | `character3_move_system`, `feet_plant_system` | walk, run, stop, turn, stairs, slope |
| 5 | falling by weight alone, upright by the hips' muscles, up again by hands and knees | `balance_fall`, `balance_rise`, `Balanced` off for these | falls, getting up |

What can't go by muscles yet: the turn of a body getting up. [Its limbs](#getting-up) lead it, built before step 4. The turn goes last, and stays if step 5 can't do it.

**Good enough**, 30 frames a second: nobody unshoved falls on stone in 10 minutes. Shoved at 2.5, at most 1 in 10 falls, at 3.5 at most 1 in 3. The same within a few in a hundred at 60 and 15.

**The cost.** The balance now runs for all who stand, not only who stumble: 1.5 µs a body by what stumbling costs today, so about 50 µs more for 30 of them over all workers,
beside about 4900 for all the above. A guess till it's measured.

## The ice film

- `view_motion` gets a motion, `ice`: stone for 3 metres, then the realm's own ice block, its own grip
- Two villagers and a guard in full plate, side by side, 12 seconds, from the side and the front. They walk on, one runs, one stops and turns, and near the
  end one is shoved
- Nothing's acted: they're told where to go and the ground does the rest. If nobody slips the ice's number goes down (real ice is 0.05 to 0.1), no code
- The same film on stone beside it, and today's on ice, where all of them stroll across

## Getting up

Before step 4 (2026-12-30): on the ice film it's what looks out of place, all else is natural. A lying body was turned upright as a plank, legs together,
spinning to where it faced, in half a second. Now it's got up by its hands, knees and feet, each held where it presses.

Each is a state of `Balance`, for a body with two legs:

| State | What it does | Done when |
|---|---|---|
| `balance_down` | lies there, limp | it's still, 0.7 s at least |
| `balance_rolling` | from its back or side over to its front, the shorter way: the upper arm reaches across, that side's knee is drawn up | it's nearly on its front. Skipped when it's on it already |
| `balance_pressing` | palms flat beside its chest, elbows straighten, hips go back and up as the knees come in under them: on hands and knees | its shoulders are as high as its arms are long, its hips as high as its thighs |
| `balance_kneeling` | one foot planted ahead, that hand to its knee, the other hand off last | the foot is down and its hips are over it halfway |
| `balance_rising` | hips up over that foot, the other foot follows, its chest last | it stands |
| `balance_turning` | round to the way it faced, by stepping | it faces there. Only now can it be moved |

- **Where the limbs go** is one new system, `body_rise_system` (`handling/sys/rise.c`), by the lengths of its own bones, so any genes' body does it. Hands go by `LimbHold`, as they
  do to a crate or a wall, feet and knees by `IKTarget` and `leg_ik_system`. Both are held where they press by `BoneBound`
- **How high it is** comes from them: its shoulders no higher than its arms on the ground, its hips no higher than its thighs or its foot. The skeleton is put there, off
  its box, as `FeetDrop` puts it lower now
- **Its turn** is still from outside (`Alpha3D`, `balance_fallen`), but to where the limbs have its trunk, and it waits for them: a stage goes on only while its hands and knees are where
  they press and its body has kept up. Its chest leans ahead of its hips by the balance's own lean, so the chest is last
- **Pinned**, a stage takes too long: it goes limp, lies there and tries again, as today
- **No arms**: the same, its chest on the ground till its knees are in. **Other legs than two**: turned upright as slowly as its legs fold under it and stretch
- **The view**: a first person's eyes are on its head, so they go up as it does. A headset's isn't turned at all
- No new store, phase or global, nothing in `src/_`. `Balance` gets where the limbs have its body

What came of it (2026-12-30): up in 1.8 seconds from its front, 2.4 from its back or its side, at 60 and 30 frames a second alike (tst `balance_rises`).

- a palm can't lie flat under a chest on the ground, so a hand counts as down a little over it, and one caught under its body presses from where it is
- hands stay on the ground till the foot ahead is down. Sent to the knee sooner they went up past the face
- on ice it gets up the same, it only lies there longer as it slides. A hand or a foot doesn't slip as it presses: they're held, not gripping yet (step 4)

Settled with it: the resting centre of mass isn't kept for now, 0.3 ms over all threads is fine. It's still a choice for the headset. The slides over 1 cm go with
step 4. A hit stays the same speed whatever a body weighs.

### Where step 4 starts

Not begun, it waits for a go (2026-12-30). What's there for it:

- hands and knees getting up are still held to a place in the world (`LimbHold`, `BoneBound`). To slip on ice they need the grip a standing foot has
  (`sys/stand.c`), and the state then falls back by itself: `rise_goes_on` already waits for a palm or foot that's off its place, too long and it lies down again
- a planted foot still slides over 1 cm at times, walking and stepping
- the bare fixture's floor stops limbs only where a test asks (`zox_tst_balance_floor`). On for `balance_shoved` too, short and crouched bodies' stepping legs
  jump at 101 to 148 radians a second (95 allowed). Not looked into: a step may go through the ground there
- a hand turned over as it reaches for the ground goes 34 radians a second, so `balance_shoved` allows 36 (it was 30)
- what getting up costs isn't measured. A body that's up leaves `body_rise_system` at its first line
- look at it with `bash bsh/tools/view_motion.sh rise_back` (`rise_front`, `rise_side`), `--panel side`, `--grip 0.15` for ice, `--kind guard`

## I'd stop and ask when

- step 3, all of the balancer's betters in, still falls over at 2.5 more than 1 in 4, or anyone falls unshoved on stone
- a planted foot slides over 1 cm or shakes on stone, running, on stairs or at 30 frames a second
- the push has to be the same frame's: worked out a frame late it falls more. Then the body's step and its feet's belong in one system
- 30 bodies cost over 200 µs more, or it needs a phase, a merge or a change in `src/_`
- the view moves by sway

## To decide

1. **Quickness off the mark.** By its legs a body this size speeds up by at most 7 m/s², where the push gives 19. Up to a walk takes 0.2 s, not 0.1. Npcs first, and the
   player's tried by hand before it's kept?
2. **Hits.** One gives the same speed to 20 kg and to 38, feet and all. If falls stay too many at 3.5, should a hit be a push by weight, where it lands, so a
   guard takes half? Only after step 3 is counted
3. **`GroundPush3D`** is a new value in the physics module that a body's step reads. Is that fine?
