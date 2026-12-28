// prefabs: many entities from one prefab, which holds what they share. A variant is a prefab of a prefab
//  bash bsh/build.sh prefabs --logs --run

zoxc_byte(Legs);
zoxc_float(Speed);      // metres a second

entity prefab_critter, prefab_bird;

// a prefab is never seen by a system. It is an entity with the values its instances start with
static entity spawn_prefab_critter(ecs* world) {
    zox_prefab();
    zox_prefab_name("critter");
    zox_setv(e, Legs, 4);
    zox_setv(e, Speed, 1.0f);
    return e;
}

// a variant takes all of its base's values and changes some
static entity spawn_prefab_bird(ecs* world) {
    zox_prefab_child(prefab_critter);
    zox_prefab_name("bird");
    zox_setv(e, Legs, 2);
    zox_setv(e, Speed, 8.0f);
    return e;
}

static void spawn_and_log(ecs* world, entity prefab, const char* name) {
    zox_instance(prefab);
    zox_set_name(e, name);
    zox_log("[%s] has [%i] legs and goes [%g] metres a second", name, zox_getv(e, Legs), zox_getv(e, Speed));
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "prefabs";
    zoxd_byte(Legs);
    zoxd_float(Speed);
    prefab_critter = spawn_prefab_critter(world);
    prefab_bird = spawn_prefab_bird(world);
    spawn_and_log(world, prefab_critter, "mouse");
    spawn_and_log(world, prefab_critter, "rat");
    spawn_and_log(world, prefab_bird, "crow");
}

// It logs, and the instances read their prefab's values:
//  [mouse] has [4] legs and goes [1] metres a second
//  [rat] has [4] legs and goes [1] metres a second
//  [crow] has [2] legs and goes [8] metres a second
