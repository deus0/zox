#define npc_path_reach 0.35f    // blocks: at a waypoint this close to it, level

// an npc goes the way it has (navi_path_to): to its next waypoint, gone once it's there, and the way with its last
//  - past the next one while there are more, so it doesn't slow down for each (npc_move_system slows over the last metre)
void path_follow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Behaviour);
    zox_sys_in(Position3D);
    zox_sys_in(MoveToBuffer);
    zox_sys_out(TargetPosition);
    zox_sys_out(PathWaypoints);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Behaviour, behaviour);
        zox_sys_i(Position3D, position);
        zox_sys_i(MoveToBuffer, buffer);
        zox_sys_o(TargetPosition, target);
        zox_sys_o(PathWaypoints, way);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (behaviour->value != zox_behaviour_path || !way->length || !zox_valid(terrain)) {
            continue;
        }
        float3 to = float3_sub(way->value[0], position->value);
        to.y = 0;
        if (float3_length(to) < npc_path_reach * navi_reader(world, terrain).scale) {
            remove_at_PathWaypoints(way, 0);
            if (!way->length) {
                zox_remove(e, PathWaypoints);
                continue;
            }
            to = float3_sub(way->value[0], position->value);
            to.y = 0;
        }
        const float past = buffer->value + (way->length > 1);
        target->value = float3_add(way->value[0], float3_scale(float3_normalize(to), past));
    }
    zox_sys_on_end();
} zoxd_system(path_follow_system);
