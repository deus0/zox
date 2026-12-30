// something someone sensed, theirs: what it was (0 none, a scent), where, how clearly each way and when
//  - its place is set before this
static void set_sensed(ecs* world, entity e, entity by, entity of, sense_got got, double now) {
    zox_link(world, e, SenserLink, by);
    if (of) {
        zox_link(world, e, SensedLink, of);
    }
    zox_setv(e, Clarity, float_max(got.seen, got.heard));
    if (got.heard > 0) {
        zox_setv(e, HeardAt, now);
    }
    if (got.seen > 0) {
        zox_setv(e, SeenAt, now);
    }
    // the tags last, all an observer reads is there
    if (got.heard > 0) {
        zox_add(e, Heard);
    }
    if (got.seen > 0) {
        zox_add(e, Seen);
    }
}

entity spawn_sensed(ecs* world, entity prefab, entity by, entity of, float3 position, sense_got got, double now) {
    zox_instance(prefab);
    zox_name("sensed");
    zox_setv(e, Position3D, position);
    set_sensed(world, e, by, of, got, now);
    return e;
}

entity spawn_sensed2(ecs* world, entity by, entity of, float2 position, sense_got got, double now) {
    zox_instance(prefab_sensed2);
    zox_name("sensed2");
    zox_setv(e, Position2, position);
    set_sensed(world, e, by, of, got, now);
    return e;
}
