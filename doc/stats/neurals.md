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

- A link into a small neuron costs 20 to 40 ns, into a cluster about 1. So small neurons up to some dozens, a cluster for more
- One large brain is spread over the workers by its clusters and neurons. Before it was one worker's

## Memory a brain

| Small | Mixed | Large in clusters | Large, loose | Before, small | Before, large |
|---|---|---|---|---|---|
| 13.6 KB | 6.7 KB | 0.9 MB | 3.0 MB | 2.3 KB | 0.5 MB, 1.1 MB learning |
