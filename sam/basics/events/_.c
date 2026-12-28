// events: a tag as an event, answered by an observer. A system adds it, an observer answers it as it appears, and the owner removes it so it can fire again
//  bash bsh/build.sh events --logs --run

zoxc_float(Charge);     // seconds the bell has been charging
zoxc_int(Rings);
zox_tag(Rang);          // the event: added the frame the bell rings

void charge_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_out(Charge);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Charge, charge);
        charge->value += delta_time;
        if (charge->value >= 1) {
            charge->value = 0;
            zox_add(e, Rang);
        }
    }
    zox_sys_on_end();
} zoxd_system(charge_system);

// the owner clears the event, or adding it again would make no new edge
void clear_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, Rang);
    }
    zox_sys_on_end();
} zoxd_system(clear_system);

// answers each bell as Rang is added, not each frame. Anything could observe it: this one counts
void rang_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Rings);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Rings, rings);
        zox_log("[%s] rang [%i]", zox_get_name(e), ++rings->value);
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "events";
    zoxd_float(Charge);
    zoxd_int(Rings);
    zoxd_tag_event(Rang);
    zox_system(charge_system, zoxp_update, [out] zoxgame.Charge);
    zox_system(clear_system, zoxp_update, [none] zoxgame.Rang);
    zox_on_add(rang_event, [out] zoxgame.Rings, [none] zoxgame.Rang);
    const entity bell = zox_new();
    zox_set_name(bell, "bell");
    zox_setv(bell, Charge, 0.0f);
    zox_setv(bell, Rings, 0);
}

// It logs a ring a second:
//  [bell] rang [1]
//  [bell] rang [2]
//  [bell] rang [3]
