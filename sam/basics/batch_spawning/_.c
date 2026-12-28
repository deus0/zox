// batch_spawning: many entities made in one go, all the spawners' together. Each one at a time is in spawning
//  bash bsh/build.sh batch_spawning --logs --run

zoxc_int(Burst);        // on a spawner: how many sparks it makes each tick
zoxc_int(Number);       // on a spark: which of its batch it is
zox_tag(Spark);

entity prefab_spark;

// what every spark shares is its prefab's, so a batch gives only what differs
static entity spawn_prefab_spark(ecs* world) {
    zox_prefab();
    zox_prefab_name("spark");
    zox_add(e, Spark);
    zox_setv(e, Number, 0);
    zox_setv(e, DestroyInTime, 1.5f);       // seconds of life: timing deletes it when it is up
    return e;
}

// a batch goes straight into the table its entities will be in: an array of values for each component, one a spark
static void spawn_sparks(ecs* world, int count) {
    Number* numbers = zox_malloc(count * sizeof(Number));
    for (int i = 0; i < count; i++) {
        numbers[i].value = i + 1;
    }
    const entity ids[] = { zox_isa_id(prefab_spark), zox_id(Number) };
    void* data[] = { NULL, numbers };       // none for a prefab or a tag
    const entity* sparks = zox_bulk_spawn(world, count, ids, data, 2);
    // the prefab is counted too, so one less
    zox_log("[%i] sparks in one batch, [%i] alive, the last is number [%i]", count, zox_count_types(Spark) - 1, zox_getv(sparks[count - 1], Number));
    zox_free(numbers);
}

// called once for all spawners, it goes through them itself (zox_sys_next) and only counts. The batch is spawned once that is done
void batch_spawner_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    int count = 0;
    while (zox_sys_next()) {
        zox_sys_begin();
        zox_sys_in(TimerState);
        zox_sys_in(Burst);
        for (int i = 0; i < it->count; i++) {
            zox_sys_i(TimerState, ticked);
            zox_sys_i(Burst, burst);
            if (ticked->value) {
                count += burst->value;
            }
        }
    }
    if (count) {
        spawn_sparks(world, count);
    }
    zox_sys_on_end();
} zoxd_system(batch_spawner_system);

static void spawn_spawner(ecs* world, int burst) {
    const entity e = zox_new();
    zox_set_unique_name(e, "spawner");
    zox_setv(e, Burst, burst);
    zox_setv(e, TimerRate, 1.0);        // seconds between ticks
    zox_setv(e, TimerTime, 0.0);
    zox_setv(e, TimerState, 0);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "batch_spawning";
    zoxd_int(Burst);
    zoxd_int(Number);
    zoxd_tag(Spark);
    prefab_spark = spawn_prefab_spark(world);
    // a batch changes the world as it is made, so its system is an immediate one, at the frame's end
    zox_system_immediate_all(batch_spawner_system, zoxp_writable, [in] timing.TimerState, [in] zoxgame.Burst);
    spawn_spawner(world, 100);
    spawn_spawner(world, 200);
}

// It logs both spawners' sparks as one batch each second, there at once, and the ones before gone half a second after the next:
//  [300] sparks in one batch, [300] alive, the last is number [300]
//  [300] sparks in one batch, [600] alive, the last is number [300]
//  [300] sparks in one batch, [600] alive, the last is number [300]
