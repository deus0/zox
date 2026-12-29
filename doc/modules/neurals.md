# Neurals

Brains of small neurons, each an entity, and clusters, many neurons in one entity. What they're for and how they should feel is in the
[design](../design/neurals.md), what's still to come in the [plan](../plans/neurals.md).

```c
const entity brain = spawn_brain(world, prefab_brain);
const entity sees = spawn_neuron(world, prefab_neuron, brain);
zox_setv(sees, NeuronSense, 0);                 // the game writes what's sensed here, whenever it likes
const entity goes = spawn_neuron(world, prefab_neuron, brain);
neuron_hear(world, goes, sees, 0, 0.5f);        // goes hears sees, at that weight
neuron_hear(world, brain, goes, 0, 1);          // the brain hears its outputs, and picks one of them: BrainAction
zox_setv(brain, NeuronRate, 0.01f);             // it learns
zox_setm(brain, BrainReward, 1);                // that was good
```

## Why a neuron is an entity

So it's reached like anything else: linked, added to, deleted, found and changed while it all runs, and what makes one special is a
component on it alone. It costs about 200 bytes and 20 to 40 ns a link a frame. Where hundreds are alike that's too much, and a cluster
does the same for about 1 ns a link, as its links lie side by side. It's the exception: up to some dozens, small neurons
([what each costs](../stats/neurals.md)).

A cluster says and learns exactly what as many small neurons would. It packs only its neurons' links, weights and signals: who steers it,
how fast it learns and whether it rests are components on it, as on a small one. Clusters made from one prefab share their wiring and their
weights, `cluster_hear_outside` gives each what it hears. One that learns gets weights of its own with the first reward that moves them, and so
does one whose link is changed.

## A frame

Every neuron runs every frame, all at once and on any worker, as each reads what others said last frame and writes only its own. So a signal
has two sides, and the frame says which is written (`neural_now`) and which is read (`neural_last`). There's no order to keep and nothing to
sort when a link comes or goes. What a neuron says:

1. adds up what it hears by its links' weights, and `NeuronSense`
2. adds `NeuronBias`, and `NeuronHold` of what it said last
3. bends it by `NeuronKind`: linear, relu or tanh
4. says nothing if that's quieter than `NeuronThreshold`

The brain picks one of its outputs, the louder the likelier. It draws `Rate` times a second and keeps to that luck between. `BrainCurious` of
its picks are of anything at all.

## Slower brains

`neural_set_rate(world, e, 15)`: a brain with all it has thinks 15 times a second, or a cluster alone, never more often than its brain. 0 is
every frame. For one far off, or for what needs no quick answer:

- Between two thoughts nothing of it runs. What it said stays on both sides of its signals, so whoever hears it notices nothing
- A signal goes one neuron further a thought, so it answers as much later: three thoughts from sensed to acted are 0.2 seconds at 15
- What holds, fades or waits makes up for the frames between, so a trace lasts as many seconds as at every frame. Rewards between two thoughts
  are added up to one, the usual counts rewards and not frames
- A cluster slower than its brain still learns when its brain is rewarded, by what it did when it last thought

Those that think in the same frames share a pace (`NeuronPace`), an entity with a beat (`PaceBeat`). There are as many paces of a rate as frames
between two thoughts, and brains are spread over them, so none of the frames has them all. Neurons are in tables by their pace, so a system passes over
all that wait at once, not one by one ([what it saves](../stats/neurals.md#thinking-less-often)). Changing the rate moves a brain and all it has
to other tables, about 10 us for a small one, and it stops for three frames: for now and then, not for every frame.

## Learning

A brain with a `NeuronRate` learns. Its neurons are given what that takes (`neuron_listeners_system`), those of one that doesn't have none.

- An output is owed the difference between what was picked and the chance it had. Each neuron adds up what those that hear it owe it, and owes
  those it hears by the links' weights. One neuron further a frame, two sided like signals
- Each link remembers its part in it, a trace, and `TraceFade` of that is left each frame
- `BrainReward` moves each weight by its trace, by how much better it was than the usual, `BrainUsual`
- A neuron's or cluster's own `NeuronRate` goes before the brain's, 0 keeps it as it is

A reward that comes some frames after the action still goes to it, for as long as its trace lasts: `TraceFade` nearer 1 for later ones.

## Steering

`neuron_steer_by(world, e, source, index, what, weight)`: what the source says turns a neuron or a whole cluster up or down.

| What | Does |
|---|---|
| `neuron_steer_sense` | times what it hears, 1 as it is, 0 to 4 |
| `neuron_steer_excite`, `_threshold`, `_hold` | added to its own |
| `neuron_steer_activity` | times what it says, 1 as it is, 0 to 1 |
| `neuron_steer_rate` | added to how fast it learns, 0 to 1 |
| `neuron_steer_attention` | how loud a cluster calls to run |

Learning takes how a neuron was steered as given. It doesn't learn to steer.

## Attention

A cluster with a `ClusterAttention` calls to run, that loud, louder or quieter as it's steered. A brain's `BrainAttention` is how many of them run
at once: the loudest, and 0 is all that call. The rest have the tag `ClusterRests`: they go on saying what they last said, learn nothing new,
and forget as the others do. One that waits calls louder each frame, so it gets its turn. One with no `ClusterAttention` always runs.

## Growth

A brain with a `BrainRoom` grows, up to that many neurons. Every `GrowthWait` seconds it looks at the reward it's used to:

- no better than the last time, it's given a neuron that hears one that's loud now and another, and that its outputs hear at no weight yet. So
  what it does isn't changed by it, only what it can learn
- better, each of its neurons, and each cluster, lets go of its weakest link if that had no part in what was lately done, never its last. A grown
  neuron none hears any more goes. Those that steer or have a rate of their own keep all theirs

Both use the functions a game edits a brain with: `neuron_hear`, `neuron_cut`, `cluster_hear`, `cluster_cut`, `neuron_remove`. From a system it's one
change a neuron a frame, as its links are set as a whole.

## From a genome

`spawn_genome_brain(world, genome)`: a sense for each byte after the first, its weight in it, and one output that says yes or no. The genome stays as
it was, however the brain learns.

## Looking into one

`brain_hold(world, brain, 1)` holds a brain still, `BrainHeld`: its pace is one that never thinks, nothing of it runs and both sides of each signal
stay as they were last. Let go, or for some frames with `brain_step`, it goes on as it would have. It can be edited meanwhile.

[A brain in text](../engine/tools.md#brain): made, run, shown things, edited and printed by lines, or as a graph.

[In a window](editor.md#brains): the running brain as a node graph, its signals, weights and rewards live, edited by clicks. Its tests are in
[tests.md](../engine/tests.md).
