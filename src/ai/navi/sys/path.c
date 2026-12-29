// one that's to go somewhere (PathGoal set anew, navi_path_to): its search begun from where it stands, over the one it had. Nowhere
//  to stand there's no way
void path_begin_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, bounds);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        PathPlaces places = { 0 };
        if (zox_valid(terrain) && zox_has(terrain, ChunkLinks)) {
            NaviReader reader = navi_reader(world, terrain);
            navi_path_begin(&reader, navi_feet(position->value, bounds->value, reader.scale), &places);
        }
        if (places.length) {
            zox_set_ptr(e, PathPlaces, places);
            dispose_PathPlaces(&places);
        } else {
            zox_remove(e, PathPlaces);
            zox_set(e, PathWaypoints, { 0 });
        }
    }
    zox_sys_on_end();
} zoxd_system(path_begin_system);

// a search gone on with, some of it a frame, by as many as there's time for (a budget a worker). Over, it goes and what it found is its
//  way (PathWaypoints)
void path_search_system(iter* it) {
    zox_sys_on_begin();
    const int each = 32;    // places it goes on from a frame
    zox_sys_budget(path_search, 1);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PathGoal);
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_out(PathPlaces);
    for (int i = 0; i < it->count; i++) {
        if (zox_sys_budget_spent(path_search)) {
            break;
        }
        zox_sys_e();
        zox_sys_i(PathGoal, goal);
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, bounds);
        zox_sys_o(PathPlaces, places);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        PathWaypoints way = { 0 };
        if (zox_valid(terrain) && zox_has(terrain, ChunkLinks)) {
            zox_sys_budget_start(path_search);
            NaviReader reader = navi_reader(world, terrain);
            const int3 to = real_position_to_block_position(goal->value, reader.scale);
            const int last = navi_path_search(&reader, to, each, navi_path_most, places);
            if (last >= 0) {
                navi_path_way(&reader, navi_feet(position->value, bounds->value, reader.scale), to,
                    float_max(bounds->value.x, bounds->value.z) / reader.scale, places, last, &way);
            }
            zox_sys_budget_end(path_search);
            if (last == navi_path_going) {
                continue;
            }
        }
        zox_set_ptr(e, PathWaypoints, way);
        zox_remove(e, PathPlaces);
        dispose_PathWaypoints(&way);
    }
    zox_sys_on_end();
} zoxd_system(path_search_system);

void zox_systems_path(ecs* world) {
    zoxd_system_dirty(PathGoal);
    zox_system(
        path_begin_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [none] navi.PathGoal,
        [none] navi.PathGoalUpdate
    );
    // not as it's begun: the last search's end would take the new one with it
    zox_system(
        path_search_system,
        zoxp_update,
        [in] navi.PathGoal,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [out] navi.PathPlaces,
        [none] !navi.PathGoalUpdate
    );
}
