# Neurals: what a brain costs, and how soon it responds

Brains of small neurons, each an entity, and brains with clusters, many neurons in one ([neurals](../design/neurals.md)). The brains before,
2026-12-28, were one packed graph each, thought through start to end in a frame.

```sh
bash bsh/tst.sh neural_frames --release                  # every worker, zox_cores=1 before it for one
zox_neural_frames=mixed bash bsh/tst.sh neural_frames --release   # one kind alone: its bytes are right only so
bash bsh/tst.sh neural_edit_costs --release
bash bsh/tst.sh neural_reflex                            # and neural_turns, neural_learns_choice, neural_learns_memory
```

Ryzen 9 7940HS, 16 threads, release, medians of three runs, before and after in turns, 2026-12-29. Other builds ran on it too.

## Responds

| | Frames | Before |
|---|---|---|
| sensed to acted | 3, and one more for each neuron between a sense and the outputs | 1 |
| a reward to other chances | 4, with two neurons between | 1 |

## Learns

Brains of 25 neurons from random weights, rewarded once an action, small neurons and a cluster alike:

| Task | Learnt by | Usually in | The last in |
|---|---|---|---|
| choice, an action for each of three things seen | 5 of 5 | 128 rewards | 352 |
| memory, a cue gone when it's asked for | 5 of 5 | 256 rewards | 352 |
| xor, two senses that only count together | 0 of 10 | - | - |

What it has learnt it still gets wrong about one time in twenty: it goes on trying the others (`BrainCurious`).

## Edits while it runs, us

| | A small neuron | A cluster of 512, 16384 links |
|---|---|---|
| a link put in | 0.9 | 56 |
| a link cut | 1.0 | 93 |
| a neuron added, with two links | 3.3 | 62, one outside it that it hears |
| that one removed | 3.5 | 112 |

## A frame, ns a brain

Small: 22 neurons, 54 links. Mixed: the same, the 16 in its middle a cluster. No allocations in a frame.

| Brains | | Small | Mixed | Before |
|---|---|---|---|---|
| 1,000, one worker | thinks | 1259 | 736 | 516 |
| | learns too | 3292 | 1780 | 1323 |
| 10,000, one worker | thinks | 1993 | 1283 | 720 |
| | learns too | 5192 | 3106 | 1607 |
| 1,000, 16 workers | thinks | 361 | 246 | 167 |
| | learns too | 732 | 484 | 298 |
| 10,000, 16 workers | thinks | 334 | 213 | 132 |
| | learns too | 825 | 473 | 302 |

Large: 2,096 neurons, 66,048 links, us a brain. Loose: the same with no clusters.

| Brains | | Clusters of 512 | Loose | Before |
|---|---|---|---|---|
| 1, one worker | thinks | 72 | 538 | 48 |
| | learns too | 250 | 1957 | 381 |
| 1, 16 workers | thinks | 63 | 181 | 50 |
| | learns too | 152 | 578 | 422 |
| 16, 16 workers | thinks | 22 | - | 15 |
| | learns too | 65 | - | 94 |

- These are from before steering, attention and growth. Since then, medians in turns with that build: small brains think in 22 to 57% less time,
  as those that don't learn carry nothing for it, mixed ones in 11 to 35% less, large ones the same to 7% more. Learning by small ones on one
  worker takes 7% more at 100 brains, 23% more at 1,000, 13% less at 10,000
- A link into a small neuron costs 20 to 40 ns, into a cluster about 1. So small neurons up to some dozens, a cluster for more
- One large brain is spread over the workers by its clusters and neurons. Before it was one worker's

## Thinking less often

At 15 times a second instead of every frame ([slower brains](../modules/neurals.md#slower-brains)), 16 workers, us a frame of a sixtieth of a second:
the average of 101 frames, the slowest of them after it. 2026-12-29, the middle of three runs.

| Brains | | Every frame | At 15 a second |
|---|---|---|---|
| 1,000 small | think | 248, 589 | 140, 201 |
| | learn too | 839, 1644 | 339, 459 |
| 1,000 mixed | think | 215, 310 | 131, 315 |
| | learn too | 599, 1735 | 256, 518 |
| 10,000 small | think | 1975, 2822 | 913, 1821 |
| | learn too | 9228, 11098 | 3618, 4765 |
| 10,000 mixed | think | 1883, 2785 | 744, 1801 |
| | learn too | 5771, 7349 | 1979, 2500 |

- A quarter of the thoughts takes a third to a half of the time and not a quarter: after each thought the signals are gone through once more, to put them
  on their other side
- Brains that think every frame take 2% less to 3% more than in the build before paces at 10,000, 1 to 11% more at 1,000. Runs differ by as much
- A brain takes up to 30% more memory with a rate: as many tables as paces, each with room to spare
- A change of rate moves a brain of 22 neurons twice, 5 us each. It waits three frames

## Memory a brain

10,000 of them, or 16 large, once a load's empty tables are gone ([speed](../flecs/speed.md#empty-tables)):

| | Small | Mixed | Large in clusters |
|---|---|---|---|
| thinks | 10.6 KB | 5.8 KB | 0.6 MB |
| learns too | 21.5 KB | 11.2 KB | 1.0 MB |
| before | 2.3 KB | - | 0.5 MB, 1.1 MB learning |

- Clusters of one kind share their wiring and weights till they learn. 16 large brains alike take 149 KB each, not 0.6 MB: 258 KB of what that saves
  is the weights. Mixed ones, 32 links in their cluster, take 5.9 KB for 6.3 KB. In time it shows nothing sure
- A small neuron takes about 200 bytes before its links, and 16 a link: 90 are the entity with its three components, 70 its place among its
  brain's children and its part of the brain, the rest its table
- Traces, what's owed and who listens are only on the neurons of a brain that learns, as much again
