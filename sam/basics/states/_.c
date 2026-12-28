// states: what a thing is doing as a tag. A system asks for the tag, or for the lack of it with !, and the state changes by adding
// or removing the tag
//  bash bsh/build.sh states --logs --run

zox_tag(Working);       // with it a worker works, without it it rests

// timing's TimerState is 1 for the frame a timer ticks: each worker says what it is doing once a second
void work_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        if (ticked->value) {
            zox_log("[%s] works", zox_get_name(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(work_system);

void rest_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        if (ticked->value) {
            zox_log("[%s] rests", zox_get_name(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(rest_system);

// each tick every worker swaps its state: it adds or removes a tag, which changes what it is in, so this is a spawn phase system
void shift_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        if (!ticked->value) {
            continue;
        }
        if (zox_has(e, Working)) {
            zox_remove(e, Working);
        } else {
            zox_add(e, Working);
        }
    }
    zox_sys_on_end();
} zoxd_system(shift_system);

static void spawn_worker(ecs* world, const char* name, byte working) {
    const entity e = zox_new();
    zox_set_name(e, name);
    zox_setv(e, TimerRate, 1.0);        // seconds between ticks
    zox_setv(e, TimerTime, 0.0);
    zox_setv(e, TimerState, 0);
    if (working) {
        zox_add(e, Working);
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "states";
    zoxd_tag(Working);
    zox_system(work_system, zoxp_update, [in] timing.TimerState, [none] zoxgame.Working);
    zox_system(rest_system, zoxp_update, [in] timing.TimerState, [none] !zoxgame.Working);
    zox_system_1(shift_system, zoxp_spawn, [in] timing.TimerState);
    spawn_worker(world, "ana", 1);
    spawn_worker(world, "bo", 0);
}

// It logs, each second, ana and bo (in either order) each doing what the other did the second before. Ana starts at work:
//  [ana] works
//  [bo] rests
//  [ana] rests
//  [bo] works
