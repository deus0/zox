# Timing

Clocks (a realm's, its terrain's, the things in it), timers, warmups and cooldowns, a life in seconds. The frame's time
(`zox_current_time`, `zox_delta_time`) is core's (src/_/time): a clock's delta is the frame's times the scales up its
`ClockLink` chain, so no clock reads another's from the frame before.

## Components
| Where | What |
|---|---|
| `src/timing/com/` | `ClockTime` (a clock's seconds passed), `ClockDelta` (this frame's seconds, 0 paused: what its systems move by, not `zox_delta_time`), `ClockScale` (its rate of the clock it follows, 1, 0 stopped), `KeepsTime` (others go by its time, nothing here stops it), `ClockLink` (the clock it follows, a terrain its realm's, a character its terrain's), none the frame's; `TimerRate` (its period), `TimerTime` (seconds to its next tick), `TimerState` (1 the frame it ticks), `DestroyInTime` (an entity's life left in seconds, 0 none), `FastStep` (while one has it the program runs faster: seconds a frame passes), `FastLeft` (seconds of that to go) |
| `src/timing/timers/com/` | `WarmupTime`, `CooldownTime` (a warmup's and a cooldown's seconds), `WarmupAt`, `CooldownAt` (when each began, `zox_current_time`, 0 not running), `ActivateBegin` (state: begun), `WarmupState`, `CooldownState` (state: set when each has run), `Activate` (state), `CanActivate` (stats resource will validate this) |

## Systems and events
| System | File | What it does |
|---|---|---|
| `clock_system` | sys/clock.c | each clock: `ClockTime` += the frame's delta times the scales up its `ClockLink` chain, into `ClockDelta`; first in the frame's update, before what moves by them |
| `timer_system` | sys/timers.c | counts `TimerTime` down by its clock's delta (`clock_delta_of`: its `ClockLink`'s, its `ClockScale`, the frame's with none); at 0 sets `TimerState` 1 and rearms `TimerTime` to `TimerRate` |
| `destroy_in_time_system` | sys/time_destroy.c | counts `DestroyInTime` down (a step capped at 0.1s) in the frame's destroy, deletes the entity at 0; 0 means no life |
| `time_fast_system` | sys/fast.c | counts `FastLeft` down by the frame's time, ends the run at 0 |
| `time_fast_set_event`, `time_fast_ended_event` | eve/_.c | `FastStep` set or gone: core's `zox_time_step`, so how long every frame is |
| `warmup_system` | timers/sys/warmup.c | when `ActivateBegin` is dirty active and not cooling or warming, sets `WarmupAt` to `zox_current_time` |
| `warmup_state_system` | timers/sys/warmup.c | when the warmup has run its `WarmupTime`, clears `WarmupAt` and sets `WarmupState` |
| `activate_system` | timers/sys/activate.c | when `WarmupState` is dirty active, sets `Activate` |
| `cooldown_system` | timers/sys/cooldown.c | when `WarmupState` is dirty active, sets `CooldownAt` to `zox_current_time` |
| `cooldown_state_system` | timers/sys/cooldown.c | when the cooldown has run its `CooldownTime`, clears `CooldownAt` and sets `CooldownState` |

All systems run in `zoxp_update` (destroy_in_time_system in `zoxp_destroy`).

## Time run faster
A long walk or a wait in a game with little to draw: `time_fast_begin(world, e, step, seconds)` makes every frame `step`
seconds long, one after another as fast as they are done. Clocks, skills, cooldowns and bodies all go by the frame's time,
so all of it speeds up together and no system knows. It ends when its seconds are up, or at `time_fast_end(world, e)`,
called by whatever saw something worth stopping for. Whoever began it hears of both by `FastStep`'s removal.

- A step is 0.1s at most (`max_zox_delta_time`): past it clocks run on while bodies don't move further.
- How much faster depends on the frame: a tiny world with no screen, 30 npcs in it, passed 200 seconds in about 7.
- It's the whole program's time, not one realm's: one entity at a time has it. A realm alone goes by its `ClockScale`.

## Functions others use
`timer_busy(world, e)` (timers/fun/_.c): whether it's warming up, cooling down or about to, asked before `ActivateBegin` is set by
what uses a skill by itself (a turret). `zox_prefab_addc_user_timings` (timers/_.c): it sets the
warmup and cooldown components on an entity (the times to 0.5). Its callers: src/items/consumables/ins/consumable.c,
src/items/ins/block.c, src/items/pre/active.c, src/skills/pre/skill.c.

- A realm's scale is 0 while its game's paused or saving (src/games/fun), but not while it has `KeepsTime`: others go by its time ([a room](networking.md)).

## Tests
- `clock_chain`: a realm's clock (scale 1), its terrain's (0.5) and a thing's (2): each moves by the scales up its chain;
  with the realm's scale 0 (paused) all three stop.
- `destroy_in_time`: a life of 0.05s is deleted, one of 0 (none) and one of 60s stay.
- `time_fast`: steps of half a second asked for, a second long: frames of 0.1s, a clock with them, then it ends; ended early
  it's over at once.
- `timer_tick`: a timer of 0.05s ticks (`TimerState` 1 for a frame), then rearms and ticks again.