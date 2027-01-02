// a combined vox's voxel parts, so a skeleton mesh's vertices take their voxel's bone (doc/features/skeletons.md)
//  - BoneNode: each voxel's part, its CombineList entry + 1 (0 air), written by combine_vox_system as it places them;
//    clothes (CombineOver) take the part they cover, or the closest part reachable inside their MaskOctree
//  - CombineBones: an entry's bone (its BoneLinks index), set by parts when it spawns the bones (clothes: their parent's)
//  - CombineParents: an entry's parent entry, set by parts with the list: voxels of parts not joined (not the same,
//    parent or child) never touch, a voxel's gap left between them, so each part's skin is closed as they move apart
typedef octree_node BoneNode;

zoxc_octree(BoneNode, 0);
create_octree_optimizer(BoneNode, 1);
// an optional voxel volume, 1 inside and 0 outside; apparel uses it for its cloth shell and enclosed empty space
typedef octree_node MaskOctree;
zoxc_octree(MaskOctree, 0);
create_octree_optimizer(MaskOctree, 1);
// an entry's flags: combine_over (1) it covers what's under it (clothes, anchor over), combine_flipped (2) placed upside
//  down (a sword hung on the back, hilt up), combine_fitted (4) not stretched across with the part it covers,
//  combine_worn (8) gear, combine_skirt (16) round both legs, combine_fit (32) made round these parts, combine_hang (64) a piece of one
zoxc_arrayd(CombineOver, byte);
#define combine_over 1
#define combine_flipped 2
#define combine_fitted 4        // clothes fitted to its wearer's build (a model a build): placed at its own size
#define combine_worn 8          // gear, not a part of the body: its colours its own (CombineShade)
#define combine_skirt 16        // clothes round two parts at once (both legs): closed between them, moved there by the part that holds them
#define combine_fit 32          // clothes made round this body's own parts (models/wear), each voxel knows its part: placed as they are
#define combine_hang 64         // a piece that hangs loose from a fit, its vox the fit's: that has its voxels, their parts past those it was made round in the order these are in. Side by side
                                //  they're joined, a skirt is closed
zoxc_arrayd(CombineBones, byte);    // an entry's bone index
zoxc_int3(FleshSize);               // the size of its parts without the clothes over them (bounds, collisions)
zoxc_arrayd(CombineParents, byte);  // an entry's parent entry + 1 (0 none): parts joined to each other, the rest kept apart
zoxc_arrayd(CombineSlots, byte);    // an entry's SlotType: what of a body it is, for the cloth made round it (models/wear). The rest say only its shape and place
