// where an npc may go, by the heat of the ground there

// reads a terrain's heat a block at a time: its chunk's found again only once a block's in another. For as long as a function's at it
typedef struct {
    ecs* world;
    entity terrain;
    const NaviOctree* octree;   // the last chunk's, NULL if it has none
    int3 chunk;
    float scale;                // a block's size
    byte depth, is_found;
} NaviReader;

static inline NaviReader navi_reader(ecs* world, entity terrain) {
    return (NaviReader) { .world = world, .terrain = terrain, .depth = zox_getv(terrain, NodeDepth), .scale = zox_getv(terrain, BlockScale) };
}

static const NaviOctree* navi_reader_chunk(NaviReader* reader, int3 block) {
    const byte depth = reader->depth;
    const int3 position = { block.x >> depth, block.y >> depth, block.z >> depth };
    if (!reader->is_found || !int3_equals(position, reader->chunk)) {
        ecs* world = reader->world;
        byte3 local;
        const entity chunk = terrain_chunk_local(world, reader->terrain, block, &local);
        reader->octree = chunk && zox_has(chunk, NaviOctree) ? zox_get(chunk, NaviOctree) : NULL;
        reader->chunk = position;
        reader->is_found = 1;
    }
    return reader->octree;
}

// the heat at a block, navi_unknown where none's worked out
static byte navi_read(NaviReader* reader, int3 block) {
    const NaviOctree* octree = navi_reader_chunk(reader, block);
    const int last = octree_size(reader->depth) - 1;
    return octree ? getv_NaviOctree(octree, reader->depth, (byte3) { block.x & last, block.y & last, block.z & last }) : navi_unknown;
}

byte navi_heat_at(ecs* world, entity terrain, int3 block) {
    NaviReader reader = navi_reader(world, terrain);
    return navi_read(&reader, block);
}

// the block one stands in, by its middle and its half size
static inline int3 navi_feet(float3 position, float3 bounds, float scale) {
    return real_position_to_block_position((float3) { position.x, position.y - bounds.y + scale * 0.25f, position.z }, scale);
}

// if a block one can be in is over ground, not more air or liquid
static inline byte navi_is_ground(NaviReader* reader, int3 block) {
    const byte under = navi_read(reader, (int3) { block.x, block.y - 1, block.z });
    return under == navi_none || under == navi_unknown;
}

// down from a block to the ground under it, and its heat: none where nobody can stand, or it's liquid deeper than one can stand in
byte navi_ground(NaviReader* reader, int3* block) {
    const byte heat = navi_read(reader, *block);
    if (heat == navi_none || heat == navi_unknown) {
        return heat;
    }
    for (byte d = 0; d < navi_drop; d++, block->y--) {
        if (navi_is_ground(reader, *block)) {
            return heat;
        }
    }
    return navi_none;
}

// where one that wanders may go: every place on its way from least to most, and where it leads end or more
typedef struct {
    byte least, most, end;
} NaviTaste;

#define navi_way_room 1.5f      // blocks: one's a way if it goes this far at least

// how far a straight way over the ground is to one's taste, up to length, to the last place it could end at; what isn't worked
//  out aside
//  - feet: the block it stands in; it goes up a block at a time, and down with the ground
static float navi_way_reach(NaviReader* reader, float3 position, float3 way, float length, float scale, int feet, NaviTaste taste) {
    int3 last = real_position_to_block_position(position, scale);     // its own block is no matter: at a ledge it can be over the drop
    float reach = 0;
    byte ends = 1;
    for (float along = scale * 0.5f; along <= length; along += scale * 0.5f) {
        int3 at = real_position_to_block_position(float3_add(position, float3_scale(way, along)), scale);
        if (at.x != last.x || at.z != last.z) {
            last = at;
            at.y = feet + 1;
            const byte heat = navi_read(reader, at);
            if (heat != navi_unknown) {
                if (heat < taste.least || heat > taste.most) {
                    break;
                }
                // its ground: the lowest air over it
                for (byte d = 0; d < navi_drop && navi_read(reader, (int3) { at.x, at.y - 1, at.z }) != navi_none; d++) {
                    at.y--;
                }
                feet = at.y;
            }
            ends = heat >= taste.end;
        }
        reach = ends ? along : reach;
    }
    return reach;
}

// a way over the ground to one's taste, from where it is to where it leads: the one it wants while there's room that way, else the
//  longest to either side, none (zero) if there's no room any way
float3 navi_way(ecs* world, entity terrain, float3 position, float3 way, float length, int feet, NaviTaste taste) {
    NaviReader reader = navi_reader(world, terrain);
    const float scale = reader.scale;
    float3 longest = float3_zero;
    float most = navi_way_room * scale;
    for (byte i = 0; i < 8; i++) {
        const float turn = (i + 1) / 2 * (i & 1 ? 1 : -1) * (float) M_PI / 4;    // to either side, further each time
        const float3 turned = float4_rotate_float3(quaternion_from_euler((float3) { 0, turn, 0 }), way);
        const float reach = navi_way_reach(&reader, position, turned, length, scale, feet, taste);
        if (reach > most) {
            most = reach;
            longest = float3_scale(turned, reach);
            if (!i) {
                break;
            }
        }
    }
    return longest;
}
