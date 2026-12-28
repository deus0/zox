// spawning: many things spawned over time one by one, each deleted by itself after a while. Nothing keeps a list of them.
//  For many at once, batch_spawning
//  bash bsh/build.sh spawning --logs --run

zoxc_int(Spawned);      // on the spawner: how many sparks it has made
zox_tag(Spark);

// a spawn is a new entity with its parts set: in a function of its own it is easy to read, and to call from anywhere
static void spawn_spark(ecs* world, int number) {
    const entity e = zox_new();
    zox_add(e, Spark);
    zox_setv(e, DestroyInTime, 3.5f);       // seconds of life: timing deletes it when it is up
    zox_log("spark [%i] spawned, [%i] alive already", number, zox_count_types(Spark));
}

// making entities changes the world, so this runs in the spawn phase on the main thread: zox_system_1 in zoxp_spawn
void spawner_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_out(Spawned);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TimerState, ticked);
        zox_sys_o(Spawned, spawned);
        if (ticked->value) {
            spawn_spark(world, ++spawned->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(spawner_system);

void spark_gone_event(iter* it) {
    zox_sys_world();
    zox_log("a spark is gone, [%i] left", zox_count_types(Spark) - it->count);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "spawning";
    zoxd_int(Spawned);
    zoxd_tag(Spark);
    zox_system_1(spawner_system, zoxp_spawn, [in] timing.TimerState, [out] zoxgame.Spawned);
    zox_observer(spark_gone_event, EcsOnRemove, [none] zoxgame.Spark);
    const entity spawner = zox_new();
    zox_set_name(spawner, "spawner");
    zox_setv(spawner, Spawned, 0);
    zox_setv(spawner, TimerRate, 1.0);      // a spark a second
    zox_setv(spawner, TimerTime, 0.0);
    zox_setv(spawner, TimerState, 0);
}

// It logs a spark spawned each second, and after three and a half seconds one gone for each new one, three left over:
//  spark [1] spawned, [0] alive already
//  spark [2] spawned, [1] alive already
//  spark [3] spawned, [2] alive already
//  spark [4] spawned, [3] alive already
//  a spark is gone, [3] left
//  spark [5] spawned, [3] alive already
