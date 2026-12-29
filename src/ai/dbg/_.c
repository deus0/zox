/*
 * What npcs' ai is up to, seen in the world: one view, each part of it a system of its own that runs only while it's on
 *  - the ground by its heat (paint.c), where each npc goes (way.c)
 *  - the gizmos' "Npc Gizmos" (debug/ins/gizmos.c) or --npc-view switches it on. bsh/tool.sh view_navi films it
 */
zox_tag(HeatPaint);         // a chunk's painted ground, its child
zox_tag(NpcWays);           // the mesh of all npcs' ways
#include "sheet.c"
#include "paint.c"
#include "way.c"
#include "beside.c"

static void npc_view_each(ecs* world, entity id, byte repaint) {
    iter it = zox_each_id(world, id);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (repaint) {
                zox_add(it.entities[i], NaviBuiltDirty);
            } else {
                zox_delete(it.entities[i]);
            }
        }
    }
}

void set_npc_view(ecs* world, byte enabled) {
    if (enabled == zox_is_enabled(zox_id(npc_way_system))) {
        return;
    }
    zox_set_enabled(npc_way_system, enabled);
    zox_set_enabled(heat_paint_system, enabled);
    zox_set_enabled(heat_paint_gone_system, enabled);
    if (enabled) {
        Sheet none = { 0 };
        zox_add(sheet_spawn(world, 0, float3_zero, &none), NpcWays);
        npc_view_each(world, zox_id(NaviOctree), 1);
    } else {
        npc_view_each(world, zox_id(NpcWays), 0);
        npc_view_each(world, zox_id(HeatPaint), 0);
    }
}

static void npc_view_launched(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "ai"), argv)) {
            continue;
        }
        if (!strcmp(argv[1], "--npc-view")) {
            set_npc_view(world, 1);
        } else if (!strcmp(argv[1], "--npc-view-beside")) {
            const entity kind = !strcmp(argv[2], "monster") ? zox_id(Monster) : !strcmp(argv[2], "villager") ? zox_id(Villager) : zox_id(Critter);
            zox_link(world, zox_id(npc_beside_system), NpcBeside, kind);
            zox_enable(zox_id(npc_beside_system));
        }
    }
}

void zox_systems_npc_view(ecs* world) {
    zoxd_tag(HeatPaint);
    zoxd_tag(NpcWays);
    zoxd_nf_link(NpcBeside);
    zox_system_1(
        heat_paint_system,
        zoxp_spawn,
        [in] chunks3.ChunkPosition,
        [in] navi.NaviOctree,
        [none] navi.NaviBuiltUpdate,
    );
    zox_link(world, zox_id(heat_paint_system), MaterialLink, spawn_vox_material_see_through(world, heat_paint_alpha));
    zox_system(heat_paint_gone_system, zoxp_update, [none] ai.HeatPaint);
    zox_filter(npcs_on_their_way, [in] transforms3.Position3D, [in] transforms3.Bounds3D, [in] ai.TargetPosition, [in] ai.Behaviour,
        [none] ai.Npc, [none] !core.Dead);
    zox_system_ctx(
        npc_way_system,
        zoxp_update,
        npcs_on_their_way,
        [out] rendering.MeshVertices,
        [out] rendering.MeshIndicies,
        [out] rendering.MeshColors,
        [none] ai.NpcWays,
    );
    zox_system(
        npc_beside_system,
        zoxp_update,
        [out] transforms3.Position3D,
        [out] transforms3.Rotation3D,
        [out] cameras.FieldOfView,
        [none] cameras.CameraViewport,
    );
    zox_disable(zox_id(heat_paint_system));
    zox_disable(zox_id(heat_paint_gone_system));
    zox_disable(zox_id(npc_way_system));
    zox_disable(zox_id(npc_beside_system));
    static const char* launch_args[] = { "--npc-view", "--npc-view-beside" };
    spawn_launch_args(world, zox_lookup(world, "ai"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    zox_on_add(npc_view_launched, [none] args.ArgInvoke);
}
