// optional: a query term with a ? matches whether the entity has it or not, and its pointer is NULL when it has not
//  bash bsh/build.sh optional --logs --run

zoxc_int(Strike);       // how hard it is hit
zoxc_int(Armor);        // some have it, taken off each strike

// timing's TimerState is 1 for the frame a timer ticks: both are hit once a second
void strike_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_in(Strike);
    zox_sys_in(Armor);      // the ? term below: Armor_ is NULL for the ones without
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        zox_sys_i(Strike, strike);
        if (!ticked->value) {
            continue;
        }
        const int armor = Armor_ ? Armor_[i].value : 0;     // NULL without it
        zox_log("[%s] is hit for [%i], takes [%i]", zox_get_name(e), strike->value, strike->value - armor);
    }
    zox_sys_on_end();
} zoxd_system(strike_system);

static void spawn_target(ecs* world, const char* name, byte armored) {
    const entity e = zox_new();
    zox_set_name(e, name);
    zox_setv(e, Strike, 10);
    zox_setv(e, TimerRate, 1.0);
    zox_setv(e, TimerTime, 0.0);
    zox_setv(e, TimerState, 0);
    if (armored) {
        zox_setv(e, Armor, 4);
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "optional";
    zoxd_int(Strike);
    zoxd_int(Armor);
    zox_system(strike_system, zoxp_update, [in] timing.TimerState, [in] zoxgame.Strike, [in] ?zoxgame.Armor);
    spawn_target(world, "knight", 1);
    spawn_target(world, "peasant", 0);
}

// It logs both a second, one query for the two:
//  [knight] is hit for [10], takes [6]
//  [peasant] is hit for [10], takes [10]
