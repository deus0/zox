entity prefab_steer_brain;

// it thinks 10 times a second and picks anew each time
entity spawn_prefab_steer_brain(ecs* world) {
    zox_prefab_child(prefab_brain);
    zox_prefab_name("steer_brain");
    zox_setv(e, ThinkRate, 10);
    zox_setv(e, Rate, 10);
    return e;
}
