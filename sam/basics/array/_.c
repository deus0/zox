// array: a component that holds a list of its own. zoxc_arrayd owns the memory: it is made, copied and freed with the entity
//  bash bsh/build.sh array --logs --run

zoxc_arrayd(Waypoints, float3);      // a path: as many points as it is given
zoxc_int(Step);                      // which point the walker goes to next

// each tick the walker goes to the next point, round to the first again
void patrol_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_in(Waypoints);
    zox_sys_out(Step);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        zox_sys_i(Waypoints, path);
        zox_sys_o(Step, step);
        if (!ticked->value || !path->length) {
            continue;
        }
        const float3 point = path->value[step->value % path->length];
        zox_log("[%s] goes to point [%i] at [%g, %g, %g]", zox_get_name(e), step->value % path->length, point.x, point.y, point.z);
        step->value++;
    }
    zox_sys_on_end();
} zoxd_system(patrol_system);

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "array";
    zoxd_arrayd(Waypoints);
    zoxd_int(Step);
    zox_system(patrol_system, zoxp_update, [in] timing.TimerState, [in] zoxgame.Waypoints, [out] zoxgame.Step);
    const entity guard = zox_new();
    zox_set_name(guard, "guard");
    zox_setv(guard, Step, 0);
    zox_setv(guard, TimerRate, 1.0);
    zox_setv(guard, TimerTime, 0.0);
    zox_setv(guard, TimerState, 0);
    zox_add(guard, Waypoints);
    Waypoints* path = zox_getm(guard, Waypoints);       // the array is on the entity, points are added to it in place
    add_to_Waypoints(path, (float3) { 0, 0, 0 });
    add_to_Waypoints(path, (float3) { 4, 0, 0 });
    add_to_Waypoints(path, (float3) { 4, 0, 3 });
}

// It logs the guard walking its three points over and over:
//  [guard] goes to point [0] at [0, 0, 0]
//  [guard] goes to point [1] at [4, 0, 0]
//  [guard] goes to point [2] at [4, 0, 3]
//  [guard] goes to point [0] at [0, 0, 0]
