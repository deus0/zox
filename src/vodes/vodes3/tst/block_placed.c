// tst: block_placed, a solid block a player places fades in (sys/block_placed.c), its chunk drawing it only once it's in
//  - placed in the manual chunk3 parent fixture through VoxelNodeQueue as a player's: its voxel is there, a vox of its
//      model over it hidden at first and coming in, the chunk's faces leaving it out all along
//  - in: the chunk draws it, no frame between with neither, then its vox goes
//  - a second broken as it fades: its vox gone with it, nothing drawn there
//  - one the game places (origin game) is the chunk's at once, no vox
//  - run: bash bsh/tst.sh block_placed
typedef struct {
    int stage;
    entity chunk;
    byte solid;
    byte seen_fading;       // its vox was there, hidden or part in
    float fade_most;
    float fade_last;
    int went_back;          // frames it faded the wrong way
    int popped;             // frames the chunk drew it before it was in
    int gaps;               // frames neither did, once its vox showed
    byte voxel_there;
    byte game_faded;
    byte broken_left;       // the broken one's vox stayed
} zox_tst_block_placed;
zox_tst_block_placed zox_tst_bp = { 0 };

#define zox_tst_bp_first ((byte3) { 5, 6, 5 })
#define zox_tst_bp_second ((byte3) { 9, 6, 9 })
#define zox_tst_bp_game ((byte3) { 12, 6, 3 })

static void zox_tst_bp_edit(ecs* world, byte3 position, byte value, byte origin) {
    a_VoxelNodeQueue(zox_getm(zox_tst_bp.chunk, VoxelNodeQueue),
        (VoxelNodeUpdate) { .value = value, .position = position, .origin = origin });
}

static byte zox_tst_bp_voxel(ecs* world, byte3 position) {
    return chunk_voxel(chunk_voxels_of(world, zox_tst_bp.chunk), zox_getv(zox_tst_bp.chunk, NodeDepth), position);
}

// the chunk's own drawn faces of a voxel
static int zox_tst_bp_faces(ecs* world, byte3 position) {
    zox_tst_bh_chunk = zox_tst_bp.chunk;
    zox_tst_bh_position = position;
    return zox_tst_bh_block_faces(world);
}

static entity zox_tst_bp_vox(ecs* world, byte3 position) {
    iter it = zox_children(world, zox_tst_bp.chunk);
    entity found = 0;
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, BlockStandIn) && byte3_equals(zox_getv(e, VoxelLocalPosition), position)) {
                found = e;
            }
        }
    }
    return found;
}

byte zox_tst_block_placed_ready(ecs* world) {
    zox_tst_block_placed* t = &zox_tst_bp;
    zox_tst_progress(t->stage);
    switch (t->stage) {
        case 0: {
            zox_tst_waiting = "the fixture's terrain";
            if (!zox_tst_chunk3_parent_ready(world)) {
                return 0;
            }
            t->solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
            t->chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
            if (!t->solid || !zox_valid(t->chunk)) {
                return 1;
            }
            const entity realm = zox_tst_chunks_realm;
            zox_tst_solid_model(world, realm, zox_get(realm, BlockLinks)->value[t->solid - 1]);
            t->stage = 1;
            return 0;
        }
        case 1: {
            zox_tst_waiting = "its solid block's model";
            const entity meta = zox_get(zox_tst_chunks_realm, BlockLinks)->value[t->solid - 1];
            const entity model = zox_get_link(world, meta, ModelLink);
            if (!zox_valid(model) || !zox_has(model, ColorRGBs) || !zox_get(model, ColorRGBs)->length) {
                return 0;
            }
            zox_tst_bp_edit(world, zox_tst_bp_first, t->solid, zox_voxel_origin_player);
            zox_tst_bp_edit(world, zox_tst_bp_game, t->solid, zox_voxel_origin_game);
            t->stage = 2;
            return 0;
        }
        case 2: {
            zox_tst_waiting = "the placed block faded in, its chunk drawing it";
            const entity vox = zox_tst_bp_vox(world, zox_tst_bp_first);
            const int faces = zox_tst_bp_faces(world, zox_tst_bp_first);
            t->game_faded |= zox_tst_bp_vox(world, zox_tst_bp_game) != 0;
            if (vox && zox_has(vox, MeshFading)) {
                const float fade = zox_getv(vox, MeshFade);
                t->voxel_there = zox_tst_bp_voxel(world, zox_tst_bp_first) == t->solid;
                t->went_back += t->seen_fading && fade > t->fade_last;
                t->seen_fading = 1;
                t->fade_last = fade;
                t->fade_most = float_max(t->fade_most, fade);
                t->popped += faces > 0;
            }
            t->gaps += t->seen_fading && !vox && !faces;
            if (!t->seen_fading || vox || !faces) {
                return 0;
            }
            zox_tst_bp_edit(world, zox_tst_bp_second, t->solid, zox_voxel_origin_player);
            t->stage = 3;
            return 0;
        }
        case 3: {
            zox_tst_waiting = "a second one fading";
            const entity vox = zox_tst_bp_vox(world, zox_tst_bp_second);
            if (!vox || !zox_has(vox, MeshFading) || zox_getv(vox, MeshFade) >= 1) {
                return 0;
            }
            zox_tst_bp_edit(world, zox_tst_bp_second, 0, zox_voxel_origin_player);
            t->stage = 4;
            return 0;
        }
        default: {
            zox_tst_waiting = "the second one broken, its chunk meshed";
            if (zox_tst_bp_voxel(world, zox_tst_bp_second) || block_crack_chunk_meshing(world, t->chunk)) {
                return 0;
            }
            t->broken_left = zox_tst_bp_vox(world, zox_tst_bp_second) != 0;
            return !t->broken_left;     // left: the stall fails it
        }
    }
}

void zox_tst_block_placed_check(ecs* world) {
    const zox_tst_block_placed* t = &zox_tst_bp;
    zox_tst_check(t->solid && zox_valid(t->chunk), "the fixture has no solid block or chunk");
    zox_tst_check(t->seen_fading && t->fade_most > 0.9f, "a placed block started [%.2f] hidden, not all", t->fade_most);
    zox_tst_check(t->voxel_there, "its voxel wasn't there as it faded in");
    zox_tst_check(!t->went_back, "it faded back out on [%i] frames", t->went_back);
    zox_tst_check(!t->popped, "its chunk drew it on [%i] frames as it faded in", t->popped);
    zox_tst_check(!t->gaps, "[%i] frames neither its vox nor its chunk drew it", t->gaps);
    zox_tst_check(!t->game_faded, "one the game placed faded in too");
    zox_tst_check(zox_tst_bp_faces(world, zox_tst_bp_game) > 0, "one the game placed isn't drawn");
    zox_tst_check(t->stage == 4 && !t->broken_left, "one broken as it faded in left its vox");
    zox_tst_check(!zox_tst_bp_faces(world, zox_tst_bp_second), "the broken one's still drawn by its chunk");
}
