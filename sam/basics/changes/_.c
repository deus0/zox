// changes: an observer that runs when a component is set. zox_setv says it was set, a write through a system's pointer is silent
//  bash bsh/build.sh changes --logs --run

zoxc_int(Health);

// runs the moment a Health is set on anything that has one, with the new value in place
void health_set_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Health);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Health, health);
        zox_log("[%s] health is [%i]", zox_get_name(it->entities[i]), health->value);
        if (health->value <= 0) {
            zox_log("[%s] has fallen", zox_get_name(it->entities[i]));
        }
    }
}

// each tick the knight is poisoned. zox_setv writes the new value and is heard. Writing through the pointer, health->value -= 10,
// would change it the same but no observer would hear
void poison_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_in(Health);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        zox_sys_i(Health, health);
        if (ticked->value && health->value > 0) {
            zox_setv(e, Health, health->value - 10);
        }
    }
    zox_sys_on_end();
} zoxd_system(poison_system);

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "changes";
    zoxd_int(Health);
    zox_system(poison_system, zoxp_update, [in] timing.TimerState, [in] zoxgame.Health);
    zox_observer(health_set_event, EcsOnSet, [in] zoxgame.Health);
    const entity knight = zox_new();
    zox_set_name(knight, "knight");
    zox_setv(knight, TimerRate, 1.0);       // seconds between ticks
    zox_setv(knight, TimerTime, 0.0);
    zox_setv(knight, TimerState, 0);
    zox_setv(knight, Health, 30);       // heard too: it was set
}

// It logs the knight's health as it is set, down to nothing:
//  [knight] health is [30]
//  [knight] health is [20]
//  [knight] health is [10]
//  [knight] health is [0]
//  [knight] has fallen
