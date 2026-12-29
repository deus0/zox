# Feet as physics

A planted foot presses on the ground by its leg's muscles, and the ground's push back is what moves and holds the body. Nothing else does.
Decided 2026-12-30, the first step before a brain balances anyone ([neurals.md](neurals.md#keeping-a-body-upright)). A plan to agree to, nothing is built.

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
| 3.5 walking | 2% (0.25) | 6% (0.9) | 0 | 0 |
| 3.5 running | 11% (1.5) | 13% (1.9) | 0 | |
| 3.5 on stairs, on a slope | 2%, 0 | | 0 (stairs) | |
| 5 standing | 0 | | | |
| 6 standing | 35% (4.9) | 29% (4.1) | | |
| 7 standing | 85% (12) | | | |

- Walking and shoved at 3.5 it's 10% at 60 frames a second, 2% at 30 and 1% at 15. It should be the same at each
- Ice is no harder than stone today. The balance never asks what the ground is

### What 30 of them cost

Microseconds a frame, every worker's added up, 60 frames a second, release, lowest of three:

| | collisions | muscles | feet | leg ik | arm ik | balance | move |
|---|---|---|---|---|---|---|---|
| standing | 1390 | 2640 | 155 | 199 | 102 | 33 | 14 |
| walking | 1547 | 2794 | 183 | 202 | 103 | 36 | 51 |
| shoved | 1449 | 2685 | 160 | 198 | 105 | 51 | 15 |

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

What can't go by muscles yet: getting up. A lying body needs its hands and knees to press as feet do, so its turn from outside goes last, and stays if step 5 can't do it.

**Good enough**, 30 frames a second: nobody unshoved falls on stone in 10 minutes. Shoved at 2.5, at most 1 in 10 falls, at 3.5 at most 1 in 3. The same within a few in a hundred at 60 and 15.

**The cost.** The balance now runs for all who stand, not only who stumble: 1.5 µs a body by what stumbling costs today, so about 50 µs more for 30 of them over all workers,
beside about 4900 for all the above. A guess till it's measured.

## The ice film

- `view_motion` gets a motion, `ice`: stone for 3 metres, then the realm's own ice block, its own grip
- Two villagers and a guard in full plate, side by side, 12 seconds, from the side and the front. They walk on, one runs, one stops and turns, and near the
  end one is shoved
- Nothing's acted: they're told where to go and the ground does the rest. If nobody slips the ice's number goes down (real ice is 0.05 to 0.1), no code
- The same film on stone beside it, and today's on ice, where all of them stroll across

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
