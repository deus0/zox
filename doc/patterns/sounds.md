# Add a sound graph

An instrument's sound, or any other, is a graph: a line a node, each making a sound or changing one a line before made. It's a file with no code:
`res/graphs/sounds/<name>.graph`, the engine's or a game's. The game needs no build for it, and finds it by its name (`find_sound_graph`).

```
# a bass: a saw and a sine under it, its filter plucked open then closing to a dark hum
sound synth_bass
value brightness=11.5
saw buzz
envelope pluck from=brightness to=2.5 time=0.14285715
low pass plucked sound=buzz cutoff=pluck resonance=1.6
oscillator under amplitude=0.6
envelope fall from=1 to=0.75 time=0.33333334
mix all a=plucked b=under amplitude=fall
output sound=all
```

- **The first line**: `sound <name>`
- **A value** is a number of the whole sound, named: `value brightness=11.5`. What runs the graph can have its own
- **A line** is a kind of node, a name of one word if another line reads it, then its inputs. One that isn't written is its default
- **An input** is a number, a value's name, or the name of a line before it: `cutoff=pluck` is the envelope moving the filter. Any input can be wired so
- **The last line** is `output sound=<name>`: what's heard

Pitches are times the note's (`harmonic=2` is an octave up), so are cutoffs. Times are seconds, a phase is in radians.

| Kind | Inputs, with their defaults |
|---|---|
| `oscillator` (a sine), `saw` | `harmonic=1 amplitude=1 phase=0` |
| `pulse` | the same, and `width=0.5` of its cycle it's high |
| `noise` | `amplitude=1 seed=0` |
| `wobble` (a slow sine) | `hertz=5 amplitude=1 phase=0` |
| `envelope` | `from=1 to=0 time=0.3 delay=0`: 63% of the way after `time`, 95% after three times that |
| `low pass`, `band pass` | `sound=` needed, `cutoff=1 resonance=1` |
| `mix` | `a=0 b=0 c=0 amplitude=1`: the three added, times the last. To multiply two, wire one to `amplitude` |
| `output` | `sound=` needed |

More on what each makes: [sound graphs](../modules/audio.md#sound-graphs).

## Hear it and look at it

```sh
bash bsh/tool.sh nodegraph --template synth_bass --preview
```

`out/synth_bass` has a second of it at 220 hertz as a wav, one of each step, and `nodegraph.png`, its nodes with their waves. A wrong line is said with its
number and what it takes, in `generation.log`. In the editor each node has a button that plays the sound as far as it.

## Use it

- An instrument's: its name on its row (`.graph = "synth_bass"`, [bop/instruments.c](../../src/sounds/bop/instruments.c))
- Played once: `play_sound_graph(world, find_sound_graph(world, "ping"), 220, 1)`, in hertz and seconds
- Made in code in place of a file: [sam/nodes/sound](../../sam/nodes/sound/_.c), and [sam/nodes/synth](../../sam/nodes/synth/_.c), a part at a time

A new kind of node: [sounds/nod](../../src/sounds/nod/_.c), its line in [sounds/io/lines.c](../../src/sounds/io/lines.c).
