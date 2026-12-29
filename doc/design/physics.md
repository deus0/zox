# Physics

## Rotations

- bodies rotate, and their colliders rotate with them: a body's collision is its shape as it's turned
- rotational physics: bodies spin and tip from hits, pushes and contacts (angular velocity, torque about their centre
  of mass), settle onto their faces, and stand (characters held upright by their balance, not by ignoring rotation)

## Colliders

- realistic: a collider matches what's drawn as closely as we can afford; a turned box is an oriented box (its own
  axes)
- voxel to voxel: voxel bodies (characters, items, doors, chests) collide by their voxels against the terrain's
  blocks and each other's voxels, the best we can do (oriented boxes first, voxel shapes where it matters)
- in two steps: a box swept along the move finds what may touch, then the voxels inside say what does. A voxel's material says if
  it stops anything: wood does, leaves don't
- a body fits where its shape fits: a 1 block wide body turned in a 1 block wide door slides through as its real
  footprint allows

## Bodies

- an active ragdoll: a body's bones are physical parts, each its own collider, joined by joints and driven toward the
  animated (or tracked, in XR) pose; contacts push and turn its parts, so it squeezes through a door shoulders first;
  limp when knocked out or dead: a ragdoll's fall is its death, no death animation. How long a body stays is [below](#the-dead-stay)
- joints: hinges (elbows, knees, fingers, doors: one axis, limits) and balls (shoulders, hips, neck: cone limits)
- balancers: a body held upright over its feet by torque and stepping, its centre of mass over its support; pushed
  hard enough it tips and falls
- stairs and steps are climbed by the feet: each foot lands on the step under it, the body rising as it takes its
  weight
- detail by distance: bodies near you are active ragdolls, further ones simpler, set by a simulation distance like the
  render distance
- clothes and worn gear (hats, capes, guards) are drawn but don't collide: a body's colliders are its parts, so a
  hat's brim never stops you at a doorway
- all from generation: bodies are procedural (parts, their voxels, their bones), so each part's collider, mass and
  joint (its type, axis and limits) come from what generated it, with no hand made physics per body

## Characters together

- characters don't stand in or walk through each other: they shoulder past, the heavier shifts the lighter
- pushes between them are soft: nobody is flung, and a player's view isn't jerked
- a doorway never jams: one steps back out for the other, and never the player

## Later

- per voxel contacts for tipping and rolling (a dropped item lands on a face, a cube rolls)

## The dead stay

A body stays for days, as it costs less the longer it lies (decided 2026-12-30, today it's two minutes or until it's looted):

1. it falls and comes to rest by physics, as any body
2. at rest it's only a thing that lies there: no muscles, no brain, nothing worked out each frame, till something shoves it or takes hold of it
3. further off it's coarser, as everything is by its level of detail. Past the land that's simulated it's a few words in the save: who, where, how long dead
4. it ages a layer at a time ([art.md](art.md#a-body-from-the-inside-out)): fresh, grey, bare bones, then gone

What stays is of use: resurrected while it's fresh, raised by dark magic later ([skills.md](skills.md#light-and-dark)), or up by itself one night ([undead.md](undead.md)).
A town buries its own, so it has a graveyard, with the names of people who lived there.

### The fall, kept

How a body fell is kept with it, from the last blow to when it lay still. Whoever brings it back plays that backwards: it rises off the ground the way it went down, as if time
turned round, and stands there as it stood before the blow.

- kept as a few poses a second of its joints and where it was, some kilobytes a body, and let go with the body
- **resurrected**, it's smooth: light gathers, the dust and blood go back to it, it's set down softly on its feet and takes a breath
- **raised by dark magic**, the same fall goes wrong: it jerks, stops, goes on too fast, and it isn't quite back in its pose when it opens its eyes
- halfway up it's a body again: its muscles take over from the last pose, so it can stumble, or be hit down once more
- one that was dragged off or has aged first gathers itself where it lies, then rises
- what isn't its own stays as it is: a wall that broke then doesn't mend
