# Sculpting a body

How sculptors, film tools and papers get a body right, and what each means for our graphs. How we make people is in [character_art.md](../design/character_art.md).

## Simple to complex

- Start with the largest plain shapes, then the forms in them (muscles, folds), then details. Anatomy for Sculptors begins a head as a ball with its sides cut off, or as an egg over a face, and only then adds
  planes, sockets and a wedge for the nose. They call it a way to see, not a list of steps
- Look at the whole body often. Detail added to one part alone loses the shape of the rest
- A stylized body has fewer forms, softly drawn. Detail is spent where the style wants an edge: the planes of a face, locks of hair, a fold in cloth

**For us:** name the plain shape of a part before touching its numbers (a seat is two round shapes). Compare big shapes first, both bodies smoothed a lot, then less, then as they are.

## Fat decides the round shapes

Anatomy books mostly show muscles, so artists miss what covers them. On hips and seat, by Anatomy for Sculptors:

| Pad | Where | On |
|---|---|---|
| flank | sides of the waist, above the hip bone's crest | both |
| lateral gluteal | upper seat, from just below the crest toward the lower back | women |
| posterior gluteal | the largest, over most of the big glute. Its inner lower part, the medial pad, is what completes the round shape | women, men only the medial part |
| inferior extension | from the fold down onto the thigh | women |
| outer thigh | from the hip's side to mid thigh | women |
| inner thigh | from the crotch to mid thigh | women |

On a man the glutes show through and the shape is more angular. On a woman the pads cover them, and the hip's bone at the side too.

**For us:** these are pads in the fat graph, each with its own place. His are two of the same with the rest near nothing, so one graph does for both.

## Folds

- The fold under a seat is level. The lower edge of the big glute crosses it at an angle and doesn't make it
- What does make it is told in two ways. Wikipedia: the hip's skin crease and the fat over it. Anatomy for Sculptors: a level band across muscle and pad that parts both in two. Either way the shape is the
  same, pressed in along a level line and full on both sides
- The fold under a breast is alike: a line where it's held to the chest, and the line that shows its weight

**For us:** a band, a line where skin is tied down and fat thins to almost nothing. It belongs in the fat, before the skin settles, not pressed into the finished skin.

## Layers, as film does them

- Weta's Tissue, Houdini and Ziva all go bones, muscles, fascia, fat, skin. A fascia is one tight wrap round all the muscles
- Houdini's advice for it: touch muscles and bones closely, but don't wedge into every small gap, or the tissue over it gets lumps
- Fat can be a thickness measured from the layer under it (Aubel and Thalmann), and Inside Humans keeps a body as three surfaces, bone, muscle and skin, with muscle and fat as what's between

**For us:** we lay fat straight on the muscles, so fine voxels show each muscle's edge through it. Settle the muscles a little first, less on him than on her.

## Lower leg

- The calf is slanted: higher on the outside, lower and heavier on the inside
- It's widest about half way down and meets its tendon in a round form. The deeper muscle narrows into the tendon about two thirds down, so the leg goes on tapering and doesn't stop at a step
- The tendon comes in at an angle, not straight down, to the back of the heel

## Joining forms

Two round forms joined softly swell where they meet. Gourmel and others join by the directions the two surfaces face as well as by distance, which keeps the swelling out. It's worth a look where our strands and
pads meet, and at armpits and the inside of the thighs.

## Fitting to a reference

- Methods that fit a shape to pictures go coarse to fine, and one of them (ROSA) weighs the silhouette far above the direction of the surface at first, as the big shape has to be there before the rest helps
- Smooth Shells lines up two shapes smoothed a lot, then adds detail back step by step. Fitting everything at once gets stuck in a shape that's nearly right

**For us:** nudge in that order too, silhouette, then place, then facing, and with smoothed bodies before sharp ones.

## Showing it

Blender's studio, after thirteen characters for one film:

- A straight pose, a blank face and hard light make a good sculpt look dead. Judge the form that way, but show it relaxed, with a small expression, soft light and shadow
- Keep old versions, last week's may be the better one
- Work on the main characters side by side. Whenever one got all the attention the others fell behind and the style drifted

## Not tried yet

The band, the fascia, comparing smoothed bodies and joining by direction are ideas here till a picture shows they help. What came of each goes into [character_art.md](../design/character_art.md).

## Sources

Read:

- Anatomy for Sculptors, [Butt anatomy: muscles and fat](https://anatomy4sculptors.com/blog/butt-anatomy-muscles-and-fat/) and [Forming the head](https://anatomy4sculptors.com/blog/forming-the-head-simple-to-complex/)
- Houdini, [Fascia and tissue setup](https://www.sidefx.com/docs/houdini/muscles/fasciatissuesetup.html)
- Blender Studio, [Sculpting advice for production](https://studio.blender.org/blog/sprite-fright-sculpting-advice-for-production)
- 80 Level, [A manga character in ZBrush](https://80.lv/articles/mirko-fan-art-sculpting-a-manga-character-in-zbrush) and [Anime art style in 3D](https://80.lv/articles/cg-jolyne-cujoh-here-s-how-to-capture-anime-art-style-in-3d)
- Wikipedia, [Gluteal sulcus](https://en.wikipedia.org/wiki/Gluteal_sulcus)

Only a summary or an extract read, so look inside before building on them:

- Proko, [How to draw the calf](https://www.proko.com/course-lesson/how-to-draw-the-calf-anatomy-for-artists)
- Weta, [Tissue](https://www.wetafx.co.nz/research-and-tech/technology/tissue)
- 80 Level, [Ziva VFX](https://80.lv/articles/how-to-animate-a-realistic-3d-creature-with-ziva-vfx/)
- Aubel and Thalmann, [layered muscles, fat and skin](https://infoscience.epfl.ch/record/101095/files/Aubel_Thalmann_CAS_00.pdf?version=1)
- Komaritzan and others, [Inside Humans](https://www.frontiersin.org/articles/10.3389/frvir.2021.694244/pdf)
- Gourmel and others, [A gradient based implicit blend](https://www.academia.edu/19463414/A_gradient_based_implicit_blend)
- Eisenberger and others, [Smooth Shells](https://arxiv.org/abs/1905.12512)
- [ROSA](https://arxiv.org/pdf/2501.18595), shape and appearance from pictures
- Wikipedia, [Inframammary fold](https://en.wikipedia.org/wiki/Inframammary_fold)
