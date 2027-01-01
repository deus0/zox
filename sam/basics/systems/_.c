// systems: three walkers race to a line. Tags, a query, a phase, delta time, and an observer
//  bash bsh/build.sh systems --logs --run
#define race_length 5

zoxc_float(Pace);      // metres a second
// a tag has no value: it says what an entity is or does. A system asks for it, so removing it stops the work
zox_tag(Walking);
zox_tag(Finished);

// moves what's Walking. delta time is the frame's seconds, so the speed is the same at any frame rate
void walk_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(Pace);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Pace, speed);
        zox_sys_o(Position3D, position);
        position->value.x += speed->value * delta_time;
        if (position->value.x >= race_length) {
            // held back till no system is reading the entities, so it's safe in a loop over them
            zox_remove(e, Walking);
            zox_add(e, Finished);
        }
    }
    zox_sys_on_end();
} zoxd_system(walk_system);

// an observer runs as something happens, here Finished added, and not each frame
void finished_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Pace);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Pace, speed);
        zox_log("[%s] finished at [%g] metres a second", zox_get_name(e), speed->value);
    }
}

static void spawn_runner(ecs* world, const char* name, float speed) {
    const entity e = zox_new();
    zox_set_name(e, name);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Pace, speed);
    zox_add(e, Walking);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "systems";
    zoxd_float(Pace);
    zoxd_tag(Walking);
    zoxd_tag(Finished);
    // its phase (zoxp_update) is when in the frame it runs, the rest its query: [in] read, [out] written, [none] only had
    zox_system(walk_system, zoxp_update,
        [in] zoxgame.Pace,
        [out] transforms3.Position3D,
        [none] zoxgame.Walking);
    zox_on_add(finished_event, [in] zoxgame.Pace, [none] zoxgame.Finished);
    spawn_runner(world, "tortoise", 1);
    spawn_runner(world, "hare", 5);
    spawn_runner(world, "fox", 2.5f);
}

// It logs, over five seconds:
//  [hare] finished at [5] metres a second
//  [fox] finished at [2.5] metres a second
//  [tortoise] finished at [1] metres a second
