// queries: finding and counting what has a component, outside a system. A system's query runs every frame, see systems
//  bash bsh/build.sh queries --logs --run

zox_tag(Sheep);
zox_tag(Wolf);
zoxc_float(Weight);     // kilograms

static void spawn_animal(ecs* world, const char* name, entity kind, float weight) {
    const entity e = zox_new();
    zox_set_name(e, name);
    zox_add_id(e, kind);
    zox_setv(e, Weight, weight);
}

// each entity with a Weight, a loop over what one component finds
static void log_heavy(ecs* world, float over) {
    zox_each_begin(Weight);
    zox_each_o(Weight, weight);
    if (weight->value > over) {
        zox_log("[%s] weighs [%g] kilograms", zox_get_name(e), weight->value);
    }
    zox_each_end();
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "queries";
    zoxd_tag(Sheep);
    zoxd_tag(Wolf);
    zoxd_float(Weight);
    spawn_animal(world, "dolly", zox_id(Sheep), 60);
    spawn_animal(world, "shaun", zox_id(Sheep), 45);
    spawn_animal(world, "lamb", zox_id(Sheep), 8);
    spawn_animal(world, "fang", zox_id(Wolf), 40);
    zox_log("[%i] sheep and [%i] wolves, [%i] weighing something", zox_count_types(Sheep), zox_count_types(Wolf),
        zox_count_types(Weight));
    log_heavy(world, 42);
}

// It logs, and no system runs:
//  [3] sheep and [1] wolves, [4] weighing something
//  [dolly] weighs [60] kilograms
//  [shaun] weighs [45] kilograms
