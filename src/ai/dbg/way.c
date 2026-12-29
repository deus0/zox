// where each npc goes: a ribbon from it through each point of its way in turn (PathWaypoints), its last marked; with no way straight to its
//  TargetPosition
//  - all of them one mesh (NpcWays), made again each frame while the view's on
#define npc_way_wide 0.25f      // blocks
#define npc_way_mark 0.3f       // half its last point's square
#define npc_way_over 0.5f       // over its feet
#define npc_way_glow 255

static void npc_way_add(Sheet* sheet, const float3* points, int count, float scale, color painted) {
    for (int i = 1; i < count; i++) {
        const float3 a = points[i - 1], b = points[i], way = float3_sub(b, a);
        if (way.x * way.x + way.z * way.z < 0.0001f) {
            continue;
        }
        const float3 side = float3_scale(float3_normalize((float3) { -way.z, 0, way.x }), npc_way_wide * 0.5f * scale);
        sheet_add(sheet, (SheetPatch) { { float3_add(a, side), float3_add(b, side), float3_sub(b, side), float3_sub(a, side) }, painted });
    }
    const float3 end = points[count - 1];
    const float reach = npc_way_mark * scale;
    sheet_add(sheet, (SheetPatch) { { { end.x - reach, end.y, end.z }, { end.x, end.y, end.z + reach }, { end.x + reach, end.y, end.z },
        { end.x, end.y, end.z - reach } }, painted });
}

void npc_way_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(MeshVertices);
    zox_sys_out(MeshIndicies);
    zox_sys_out(MeshColors);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(MeshVertices, vertices);
        zox_sys_o(MeshIndicies, indices);
        zox_sys_o(MeshColors, colors);
        Sheet sheet = { 0 };
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position3D);
            zox_sys_in_2(Bounds3D);
            zox_sys_in_2(TargetPosition);
            zox_sys_in_2(Behaviour);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_i_2(Position3D, position);
                zox_sys_i_2(Bounds3D, bounds);
                zox_sys_i_2(TargetPosition, target);
                zox_sys_i_2(Behaviour, behaviour);
                const entity terrain = zox_get_link(world, it2.entities[j], TerrainLink);
                if (behaviour->value == zox_behaviour_idle || !zox_valid(terrain)) {
                    continue;
                }
                const float scale = zox_getv(terrain, BlockScale), down = npc_way_over * scale - bounds->value.y;
                color painted = find_color(world, zox_get_parent(world, terrain), zox_id(ColorComplement), zox_id(ColorLight), zox_id(ColorVivid), color_white);
                painted.a = npc_way_glow;
                const entity npc = it2.entities[j];
                const byte on_way = behaviour->value == zox_behaviour_path && zox_has(npc, PathWaypoints);
                const PathWaypoints* way = on_way ? zox_get(npc, PathWaypoints) : NULL;
                const int count = way ? way->length : 1;
                float3 points[count + 1];
                points[0] = (float3) { position->value.x, position->value.y + down, position->value.z };
                points[1] = (float3) { target->value.x, target->value.y + down, target->value.z };
                for (int k = 0; way && k < count; k++) {    // on the ground, not where one stands
                    points[k + 1] = float3_add(way->value[k], (float3) { 0, npc_way_over * scale, 0 });
                }
                npc_way_add(&sheet, points, count + 1, scale, painted);
            }
        }
        zox_sys_query_end();
        sheet_mesh(&sheet, vertices, indices, colors);
        zox_add(e, MeshDirty);
    }
    zox_sys_on_end();
} zoxd_system(npc_way_system);
