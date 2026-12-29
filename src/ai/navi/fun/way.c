// where an npc may go, by the heat of the ground there

// the heat at a block of a terrain, navi_unknown where none's worked out
byte navi_heat_at(ecs* world, entity terrain, int3 block) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    return chunk && zox_has(chunk, NaviOctree) ? getv_NaviOctree(zox_get(chunk, NaviOctree), zox_getv(terrain, NodeDepth), local) :
        navi_unknown;
}

// where one that wanders may go: every place on its way from least to most, and where it leads end or more
typedef struct {
    byte least, most, end;
} NaviTaste;

#define navi_way_room 1.5f      // blocks: one's a way if it goes this far at least

// how far a straight way over the ground is to one's taste, up to length, to the last place it could end at; what isn't worked
//  out aside
//  - feet: the block it stands in; it goes up a block at a time, and down with the ground
static float navi_way_reach(ecs* world, entity terrain, float3 position, float3 way, float length, float scale, int feet, NaviTaste taste) {
    int3 last = real_position_to_block_position(position, scale);     // its own block is no matter: at a ledge it can be over the drop
    float reach = 0;
    byte ends = 1;
    for (float along = scale * 0.5f; along <= length; along += scale * 0.5f) {
        int3 at = real_position_to_block_position(float3_add(position, float3_scale(way, along)), scale);
        if (at.x != last.x || at.z != last.z) {
            last = at;
            at.y = feet + 1;
            const byte heat = navi_heat_at(world, terrain, at);
            if (heat != navi_unknown) {
                if (heat < taste.least || heat > taste.most) {
                    break;
                }
                // its ground: the lowest air over it
                for (byte d = 0; d < navi_drop && navi_heat_at(world, terrain, (int3) { at.x, at.y - 1, at.z }) != navi_none; d++) {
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
    const float scale = zox_getv(terrain, BlockScale);
    float3 longest = float3_zero;
    float most = navi_way_room * scale;
    for (byte i = 0; i < 8; i++) {
        const float turn = (i + 1) / 2 * (i & 1 ? 1 : -1) * (float) M_PI / 4;    // to either side, further each time
        const float3 turned = float4_rotate_float3(quaternion_from_euler((float3) { 0, turn, 0 }), way);
        const float reach = navi_way_reach(world, terrain, position, turned, length, scale, feet, taste);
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
