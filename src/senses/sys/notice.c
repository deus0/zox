// someone sensed who they don't know of yet: a Sensed of theirs is spawned, from then on it's kept true (sys/sensed.c)
//  - whoever can be sensed comes by their query, no chunk is asked who's in it: a raycast holds an octree while it takes a
//    chunk's entities lock, and a line of sight takes octrees

static inline byte sense_known(ecs* world, entity by, entity of) {
    zox_each_linked(world, SensedLink, of, e) {
        if (zox_is_linked(world, e, SenserLink, by)) {
            zox_children_end(linked_it_e);
            return 1;
        }
    }
    return 0;
}

static void sense_notice(ecs* world, query* query, entity by, const sense_by* senser, double now) {
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(Position3D);
        zox_sys_in_2(Velocity3D);
        zox_sys_in_2(Brightness);
        zox_sys_in_2(BlockBrightness);
        for (int j = 0; j < it2.count; j++) {
            const entity e2 = it2.entities[j];
            zox_sys_i_2(Position3D, position);
            const sense_of of = {
                .position = position->value,
                .speed = Velocity3Ds_2 ? sense_speed(Velocity3Ds_2[j].value) : 0,
                .light = sense_light(Brightnesss_2 ? Brightnesss_2[j].value : 1, BlockBrightnesss_2 ? BlockBrightnesss_2[j].value : 0,
                    senser->tint)
            };
            if (e2 == by || float3_distance(of.position, senser->eye) > float_max(sense_close, float_max(senser->sight, senser->hearing)) ||
                sense_known(world, by, e2)) {
                continue;
            }
            const sense_got got = sense(world, senser, &of);
            if (got.seen > 0 || got.heard > 0) {
                spawn_sensed(world, prefab_sensed, by, e2, of.position, got, now);
            }
        }
    }
}

void sense_notice_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(SightDistance);
    zox_sys_in(SightCone);
    zox_sys_in(HearingDistance);
    zox_sys_in(SkyTint);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(Bounds3D, bounds);
        zox_sys_i(SightDistance, sight);
        zox_sys_i(SightCone, cone);
        zox_sys_i(HearingDistance, hearing);
        zox_sys_i(SkyTint, tint);
        const sense_by by = sense_by_of(position->value, rotation->value, bounds->value, sight->value, cone->value, hearing->value,
            tint->value, zox_get_link(world, e, TerrainLink));
        if (zox_valid(by.terrain)) {
            sense_notice(world, query, e, &by, clock_time_of(world, e));
        }
    }
    zox_sys_on_end();
} zoxd_system(sense_notice_system);
