# Neurals

Brains for a game's creatures. The power of an ecs is how freely its data moves and changes, and a brain here is that kind of
data: it grows, is rewired and learns while the game runs. Large models are the opposite, trained once and then fixed. A game wants
one that responds.

So a brain is judged, in this order, by how it

1. **Flows**: neurons and links are born, joined, cut and gone while it thinks. It goes on thinking and learning through it. There's no
   training first and no finished brain after
2. **Responds**: something sensed changes what's done within a few frames
3. **Learns in play**: a reward changes what it does next
4. **Runs fast**: enough brains for a town, or one large one

All of it is for one thing: a creature that feels alive, more than a game's usually does (2026-12-29). So in a game one passes only when what it moves looks more natural than
the plain code did, seen side by side, and not only when its numbers are better.

It's there to make an npc react and adapt, not to be right (decided 2026-12-30). It keeps the body up, and it decides what someone is like and what they do
about what happens: who they stop for, what they shy from, when they brace, dawdle, follow or lose their temper. Small differences between two of them
grow into different days, a little chaos, so a town is worth watching. A mistake it makes, a stumble too, is part of that, as long as it isn't stuck and
isn't silly for long.

## Near and far

Who has a brain goes by how closely they're simulated (`SimulationLod`, [simulation.md](simulation.md)), the one measure there is for near and far (2026-12-30):

- in full, by a player: a brain, for the body's balance as for what they do
- further off: plain code that does the same job simply, a rule for the balance, a state for what they do
- a brain that comes back near is the one it was: its weights are kept, its signals start at rest
- a brain's signals go to the body's muscles and to nothing else (2026-12-30): it never pushes or turns the body from outside
- the plain balance rule stays under a brain as a reflex (agreed 2026-12-30). It only acts as a body is truly about to go over, so a brain is free to sway, stagger and
  learn without a town lying on its face

## Small neurons

The first kind, and what a brain is made of unless there's a reason not to. Each is an entity of its own, with its own signal, its own
links to what it listens to and its own weights. It can be looked at, linked, edited, put back or found like anything else in the game,
and what makes one special (it senses, it acts, it remembers, it steers others) is something added to it alone.

Use them for the senses, the actions, the neurons that steer others, and any brain small enough to understand by looking at it.

## Cluster neurons

The exception, for batches. A cluster is one entity that holds many neurons and works through them all in one go. It gives up reaching
each one as an entity for speed, and packs no more than that needs: its neurons' signals, links and weights. What belongs to one small
neuron, or to the whole brain, stays with them.

Use them where there are hundreds of neurons alike and nobody needs to single one out.

## Together

- Small neurons and clusters listen to each other freely. A brain is made of either, or both
- A few senses into a cluster into a few actions is the usual one: control at the edges, speed in the middle
- The brain itself holds only what's shared by all of it: its last action, its reward, how fast it learns, how much attention it has to
  spend

## How signals flow

All the time, with no beginning or end. Every frame each neuron hears what the ones it listens to last said, and says its own. So a signal
goes one neuron further a frame, and something new can be sensed while the last thing is still on its way:

```text
 frame 1     frame 2     frame 3     frame 4
 sense   ->  neuron  ->  neuron  ->  action
             sense   ->  neuron  ->  neuron  ->  action
                         sense   ->  neuron  ->  neuron  ->  action
```

- The fewer neurons between a sense and an action, the quicker the reflex. A brain can have a short way for what's urgent and a longer one
  for what takes working out, both at once
- Nothing has to be put in order. A neuron or a link added is heard from the next frame, one cut is silent from the next, and the rest
  don't notice
- A loop is a neuron hearing itself, straight or through others, and is how a brain remembers. A neuron can also hold on to some of its own
  signal from frame to frame
- The actions' signals are chances, and one is picked by them. Stronger is likelier, never certain, so it goes on trying things. It keeps
  to its pick for a moment rather than flicker between two, and changes it at once when what it senses changes

## From a neuron to a muscle

A brain can move a body by its muscles ([animations.md](animations.md)), and its signals take time to get there (2026-12-29): a few frames to the
neck, more to the hands and feet, more again in a big body. The delay is the body's, so the same brain feels different in another:

- drunk, the signals come late. It corrects too late and too much, so it sways and steps to catch itself. Nobody animates a drunk
- tired they're a little late and weak, frightened quick and strong, cold or poisoned late in the limbs first
- a brain learns to stand with the delay it has. One used to its body is steady, and the same one drunk isn't, till it has drunk for years

The first thing for a brain to learn this way is to keep its body up: it feels its tilt, its spin and its feet's weight, and is rewarded for
standing.

Two videos close to what's wanted here:

- [Flexible Muscle-Based Locomotion for Bipedal Creatures](https://www.youtube.com/watch?v=pgaEE27nsQw) (2013,
  [its paper](https://www.cs.ubc.ca/~van/papers/2013-TOG-MuscleBasedBipeds/index.html)): two legged creatures walk by simulated muscles, with
  no animation given to them and a delay on every signal
- [An Indie Approach to Procedural Animation](https://www.youtube.com/watch?v=LNidsMesxSE) (GDC 2014, David Rosen on Overgrowth): natural
  movement from a few poses and physics, with no brain

## Learning

It learns by what was lately active. Each link remembers for a moment how much it had to do with what the brain did, and that memory fades.

- The game rewards or punishes a brain whenever it likes, with one number. Links that lately helped the action move by it: more of what was
  rewarded, less of what was punished, the latest most
- What each link had to do with it goes back from the actions one neuron a frame, as the signals came
- A slower fade learns from rewards that come late, a quicker one knows better which action it was
- How fast it learns is set for a brain, and for a neuron or cluster of its own if it's to differ. One that's not to change is set to none

## Steering, attention and growth

- **Steering**: a neuron can turn others up or down in place of feeding them: how sensitive, how active, how long they remember, how
  fast they learn
- **Attention**: a brain with more clusters than it can afford runs those that matter now. The rest hold their last signals and wake as
  something calls for them
- **Growth**: a brain that stops getting better grows a neuron where there's activity, and lets links that do nothing go. It has a limit

## Birth

A kind of creature has a kind of brain. Each creature born of it has the same wiring to start with and weights of its own, so two of a
kind begin alike and grow apart.

## Seeing it

A brain can be drawn as it runs: its neurons, its links by their weight, and the signals moving along them.

## References

- Daniel Shiffman, [The Nature of Code](https://natureofcode.com): [neural networks](https://natureofcode.com/neural-networks/) from one neuron up,
  [steering](https://natureofcode.com/autonomous-agents/), and [neuroevolution](https://natureofcode.com/neuroevolution/), brains that are bred
  ([genetics.md](genetics.md))
