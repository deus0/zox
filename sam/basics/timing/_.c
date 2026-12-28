// timing: a timer that ticks every second, and a fuse that deletes its entity after a few
//  bash bsh/build.sh timing --logs --run

zoxc_int(Ticks);
zox_tag(Fuse);

// timing's timer_system counts a TimerTime down by the frame's seconds and sets TimerState to 1 for the one frame it reaches 0.
// then it starts again from TimerRate. This one reads the state, so it runs once a second at any frame rate
void tick_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_out(Ticks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        zox_sys_o(Ticks, ticks);
        if (ticked->value) {
            zox_log("[%s] ticked [%i]", zox_get_name(e), ++ticks->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(tick_system);

// OnRemove runs as the entity is deleted: timing's destroy_in_time_system deletes it when its life is over
void fuse_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_log("[%s] burned out", zox_get_name(it->entities[i]));
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "timing";
    zoxd_int(Ticks);
    zoxd_tag(Fuse);
    zox_system(tick_system, zoxp_update, [in] timing.TimerState, [out] zoxgame.Ticks);
    zox_observer(fuse_event, EcsOnRemove, [none] zoxgame.Fuse);
    const entity clock = zox_new();
    zox_set_name(clock, "clock");
    zox_setv(clock, TimerRate, 1.0);       // seconds between ticks
    zox_setv(clock, TimerTime, 0.0);
    zox_setv(clock, TimerState, 0);
    zox_setv(clock, Ticks, 0);
    const entity fuse = zox_new();
    zox_set_name(fuse, "fuse");
    zox_add(fuse, Fuse);
    zox_setv(fuse, DestroyInTime, 3.5f);   // seconds of life left
}

// It logs a tick a second, and the fuse burning out between the third and the fourth:
//  [clock] ticked [1]
//  [clock] ticked [2]
//  [clock] ticked [3]
//  [fuse] burned out
//  [clock] ticked [4]
