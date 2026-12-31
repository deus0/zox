// limbs: a model grown as tapered limbs, each forking from another (a tree, a root, a coral), and clumps on their ends
zox_tag(ModelLimbsNode);        // limbs grown from its "source" limbs, or up from the floor's middle without one
zox_tag(ModelClumpsNode);       // a rough round clump at the end of each of its "source" limbs (leaves)
zox_tag(ModelBellNode);         // a hollow dome in the middle of the cube, open under, its rim in lobes (a jelly's), a limb of one
                                //  piece to grow others from
// their pins, a value each: a range (Float2Value) is picked in once a model, the same pin's Vary up to that much more or
//  less a limb
zox_tag(PinLimbs);              // a limbs node's output: its limbs, what grows on them wired to it by PinSource
zox_tag(PinCountVary);
zox_tag(PinLength);             // a range, of its parent limb's, the first's of the cube's side
zox_tag(PinLengthVary);
zox_tag(PinShorter);            // how much shorter the last up its parent is than the first at most
zox_tag(PinLimbRadius);         // where it starts, of its parent's there, the first's of the cube's side
zox_tag(PinLimbTip);            // its tip's radius, of that
zox_tag(PinLimbFlare);          // how much wider its foot is (a trunk's)
zox_tag(PinLimbFrom);           // a range: the part of its parent limbs grow from
zox_tag(PinSpread);             // a range: degrees it leans off its parent
zox_tag(PinSpreadVary);
zox_tag(PinLimbRise);           // how far it turns up along itself, down under 0
zox_tag(PinLimbWander);         // how far it turns any way along itself
zox_tag(PinLimbBark);           // its grooves' depth, voxels
zox_tag(PinLimbPieces);         // straight pieces a limb
zox_tag(PinLimbBones);          // how many of them from its start are bones, the rest move with them
zox_tag(PinLimbRing);           // over 0: they grow in a ring round their parent, this much of its radius out, and hang down
zox_tag(PinRough);              // how much of a clump's radius is tufts, of a bell's its lobes
zox_tag(PinClumpHeight);        // a clump's, of its width, a bell's
zox_tag(PinBellSkirt);          // how far a bell goes on down past its widest, of its radius
zox_tag(PinBellWall);           // how thick it is, voxels
typedef struct {
    entity pin;                 // the output its limb came from
    int parent;                 // the piece it grows from (its limb's last, or its parent limb's), -1 the first
    float3 from, to;            // in the model's voxels
    float2 radius;              // at each end
    byte place, count;          // its place in its limb's pieces, and how many it has
    float width, along;         // its limb's radius where it starts, unflared, and how far up its limb it is
    byte bone;                  // 1 it moves by itself, else as the piece before it does
    byte hangs;                 // 1 it grew in a ring (PinLimbRing): a strand, limp
    byte bell;                  // 1 a bell node's
    byte part;                  // which of a body it is (flesh/com: body_hips..), 0 a plain limb's
    sbyte side;                 // 1 its left, -1 its right, 0 its middle
} ModelLimb;                    // a straight piece of a limb
zoxc_arrayd(ModelLimbs, ModelLimb);     // a grown model's pieces, parents first: BoneNode's voxels are a piece's place + 1
zoxc_lint(LimbsLike);           // the Seed of a model whose limbs this one's are like, its own only turning them a little and
                                //  drawing its bark and clumps (a tree up close, like the shared one it stands for)
zox_tag(CoreLink);              // a model shown solid in a grown body, on its first bone (a jelly's core)
zox_tag(GenerateLimbBones);     // an owner drawing a grown model (its VoxLink): its skeleton to spawn, once the model is done (sys/bones.c)

static void zox_components_limbs(ecs* world) {
    zoxd_tag(ModelLimbsNode);
    zoxd_tag(ModelClumpsNode);
    zoxd_tag(ModelBellNode);
    zoxd_tag(PinLimbs);
    zoxd_tag(PinCountVary);
    zoxd_tag(PinLength);
    zoxd_tag(PinLengthVary);
    zoxd_tag(PinShorter);
    zoxd_tag(PinLimbRadius);
    zoxd_tag(PinLimbTip);
    zoxd_tag(PinLimbFlare);
    zoxd_tag(PinLimbFrom);
    zoxd_tag(PinSpread);
    zoxd_tag(PinSpreadVary);
    zoxd_tag(PinLimbRise);
    zoxd_tag(PinLimbWander);
    zoxd_tag(PinLimbBark);
    zoxd_tag(PinLimbPieces);
    zoxd_tag(PinLimbBones);
    zoxd_tag(PinLimbRing);
    zoxd_tag(PinRough);
    zoxd_tag(PinClumpHeight);
    zoxd_tag(PinBellSkirt);
    zoxd_tag(PinBellWall);
    zoxd_arrayd(ModelLimbs);
    zoxd_lint(LimbsLike);
    zoxd_nf_link(CoreLink);
    zoxd_tag(GenerateLimbBones);
}
