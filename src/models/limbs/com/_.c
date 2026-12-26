// limbs: a model grown as tapered limbs, each forking from another (a tree, a root, a coral), and clumps on their ends
zox_tag(ModelLimbsNode);        // limbs grown from its "source" limbs, or up from the floor's middle without one
zox_tag(ModelClumpsNode);       // a rough round clump at the end of each of its "source" limbs (leaves)
// their pins, a float3 each: most are a range, picked once a model (x to y), then up to z more or less a limb
zox_tag(PinLimbs);              // a limbs node's output: its limbs, what grows on them wired to it by PinSource
zox_tag(PinLimbLength);         // of its parent limb's, the first's of the cube's side
zox_tag(PinLimbWidth);          // x its radius of its parent's there (the first's of the cube's side), y its tip's of that,
                                //  z how much wider it starts (a trunk's foot)
zox_tag(PinLimbFrom);           // x to y the part of its parent it grows from, z how much shorter the last is than the first
                                //  at most
zox_tag(PinLimbSpread);         // degrees it leans off its parent
zox_tag(PinLimbCurve);          // x how far it turns up (down under 0) along itself, y how far it wanders, z its bark's depth
zox_tag(PinLimbPieces);         // byte3: x straight pieces a limb, y how many from its start are bones (the rest move with them)
zox_tag(PinRough);              // x how rough a clump's edge is, y its height, of its width
typedef struct {
    entity pin;                 // the output its limb came from
    int parent;                 // the piece it grows from (its limb's last, or its parent limb's), -1 the first
    float3 from, to;            // in the model's voxels
    float2 radius;              // at each end
    byte place, count;          // its place in its limb's pieces, and how many it has
    byte bone;                  // 1 it moves by itself, else as the piece before it does
} ModelLimb;                    // a straight piece of a limb
zoxc_arrayd(ModelLimbs, ModelLimb);     // a grown model's pieces, parents first: BoneNode's voxels are a piece's place + 1
zox_tag(GenerateLimbBones);     // an owner drawing a grown model (its VoxLink): its skeleton to spawn, once the model is done (sys/bones.c)

static void zox_components_limbs(ecs* world) {
    zoxd_tag(ModelLimbsNode);
    zoxd_tag(ModelClumpsNode);
    zoxd_tag(PinLimbs);
    zoxd_tag(PinLimbLength);
    zoxd_tag(PinLimbWidth);
    zoxd_tag(PinLimbFrom);
    zoxd_tag(PinLimbSpread);
    zoxd_tag(PinLimbCurve);
    zoxd_tag(PinLimbPieces);
    zoxd_tag(PinRough);
    zoxd_arrayd(ModelLimbs);
    zoxd_tag(GenerateLimbBones);
}
