#define light_solidity_open 2   // stops light unless it's on (its ActiveOctree, block_light_pass_open: a door's parts)

// what a chunk's lights ask of its realm's blocks (block_table)
//  - does it stop light: 0 passes, 1 stops, light_solidity_open stops while shut
byte block_solidity_of(ecs* world, entity block) {
    const byte pass = zox_valid(block) && zox_has(block, BlockLightPass) ? zox_getv(block, BlockLightPass) : 0;
    return pass == block_light_pass_open ? light_solidity_open : !pass;
}

//  - is it a liquid (water): sunbeams dim in them
byte block_liquid_of(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, BlockMaterial) && block_material_liquid(zox_getv(block, BlockMaterial));
}

//  - the light it gives off, 0 none
byte block_light_of(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, BlockLight) ? zox_getv(block, BlockLight) : 0;
}

// where from, blocks from its voxel (BlockLightOffset: a street lamp's head), its voxel for most
static inline byte3 block_light_offset(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, BlockLightOffset) ? zox_getv(block, BlockLightOffset) : byte3_zero;
}

//  - the light it gives off from its own voxel, 0 for one that gives it off from an offset (a lamp's base: the dark
//    meeting it can't tell where its head is)
byte block_own_light_of(ecs* world, entity block) {
    const byte3 o = block_light_offset(world, block);
    return !o.x && !o.y && !o.z ? block_light_of(world, block) : 0;
}

// does the voxel at position stop light: solid, or a door's part shut (not on in its chunk's ActiveOctree, vodes/doors)
//  - actives: its chunk's ActiveOctree, NULL reads a door as shut
static inline byte light_stops(link_table* solidity, const ActiveOctree* actives, byte depth, ushort voxel, byte3 position) {
    const byte stops = link_table_get(solidity, voxel);
    return stops && (stops != light_solidity_open || !actives || !getv_ActiveOctree(actives, depth, position));
}

// a sunbeam's light after passing one liquid block
static inline byte light_dim(byte light, byte min_light) {
    return light > light_water_decay + min_light ? light - light_water_decay : min_light;
}

// light a step on through air, by its channel (zox_light_sky, zox_light_block): the sky's loses as much each step, blocks'
//  little by its lamp, most midway, little again as it nears the dark. Brighter light is always brighter a step on
//  (light_block_curve under 1) and always dimmer than it was, as flood and dark need
static inline byte light_step(byte light, byte channel) {
    const int decay = channel == zox_light_sky ? light_sky_decay :
        light_block_decay + (int) (light_block_curve * light * (255 - light) / 255);
    return light > decay + darklight ? light - decay : darklight;
}

// light flooding into a voxel, a step from light (light_step), light_water_decay less into a liquid
static inline byte light_flood_decay(byte light, ushort voxel, link_table* liquids, byte channel, byte min_light) {
    light = light_step(light, channel);
    return link_table_get(liquids, voxel) ? light_dim(light, min_light) : light;
}

// the light a sunbeam brings down into pos from above, 0 if none reaches it
//  - a beam is full sunlight in air, light_dim'd in each liquid under it; there's no marker, so it walks up the
//    column (into the chunk above too) while each voxel's light is what the beam would give it, until full sunlight
static inline byte light_beam_above(
    const VoxelNode* vnode,
    const LightOctree* lnode,
    const VoxelNode* up_vnode,
    const LightOctree* up_lnode,
    const ActiveOctree* actives,
    const ActiveOctree* up_actives,
    byte depth,
    byte3 pos,
    byte min_light,
    link_table* solidity,
    link_table* liquids)
{
    const int length = octree_size(depth);
    byte first = 0;
    byte below_light = 0;
    byte below_liquid = 0;
    for (int y = pos.y + 1; y < 2 * length; y++) {
        const byte up = y >= length;
        const VoxelNode* v = up ? up_vnode : vnode;
        const LightOctree* l = up ? up_lnode : lnode;
        if (!l) {
            return 0;
        }
        const byte3 p = { pos.x, up ? y - length : y, pos.z };
        const ushort voxel = v ? getv_VoxelNode(v, depth, p) : 0;
        if (light_stops(solidity, up ? up_actives : actives, depth, voxel, p)) {
            return 0;
        }
        const byte light = getv_LightOctree(l, depth, p);
        if (!first) {
            if (light <= min_light) {
                return 0;
            }
            first = light;
        } else if (below_light != (below_liquid ? light_dim(light, min_light) : light)) {
            return 0;
        }
        if (light == sunlight) {
            return first;
        }
        below_light = light;
        below_liquid = link_table_get(liquids, voxel);
    }
    return 0;
}
