// what's sensed now or not: how clearly and when, its tags, or it's forgotten
static void keep_sensed(ecs* world, entity e, sense_got got, double now, Clarity* clarity, SeenAt* seen_at, HeardAt* heard_at) {
    if (got.seen > 0 || got.heard > 0) {
        clarity->value = float_max(got.seen, got.heard);
    }
    if (got.seen > 0) {
        seen_at->value = now;
    }
    if (got.heard > 0) {
        heard_at->value = now;
    }
    const byte seen = now - seen_at->value <= sense_hold, heard = now - heard_at->value <= sense_hold;
    if (zox_has(e, Seen) != seen) {
        zox_set_tag(e, Seen, seen);
    }
    if (zox_has(e, Heard) != heard) {
        zox_set_tag(e, Heard, heard);
    }
    if (now - seen_at->value > sense_memory && now - heard_at->value > sense_memory) {
        zox_delete(e);
    }
}

// what's sensed, kept true: where it is, how clearly and when, while it's Seen or Heard. After that it stays where it was
//  last, till its senser forgets it
//  - its own row is all it writes. Whose it is and who it is are two other entities, each read by its link: a term brings a row's
//    own data, and going through every senser and source again to find the pair costs more than the pair
void sensed_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Clarity);
    zox_sys_out(SeenAt);
    zox_sys_out(HeardAt);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Position3D, position);
        zox_sys_o(Clarity, clarity);
        zox_sys_o(SeenAt, seen_at);
        zox_sys_o(HeardAt, heard_at);
        const entity by = zox_get_link(world, e, SenserLink), of = zox_get_link(world, e, SensedLink);
        if (!zox_valid(by) || !zox_has(by, SightDistance)) {
            zox_delete(e);
            continue;
        }
        const double now = clock_time_of(world, by);
        const entity terrain = zox_get_link(world, by, TerrainLink);
        sense_got got = { 0 };
        if (zox_valid(of) && !zox_has(of, Dead) && zox_valid(terrain)) {
            const Velocity3D* velocity = zox_get(of, Velocity3D);
            const Brightness* sky = zox_get(of, Brightness);
            const BlockBrightness* blocks = zox_get(of, BlockBrightness);
            const sense_by senser = sense_by_of(zox_getv(by, Position3D), zox_getv(by, Rotation3D), zox_getv(by, Bounds3D),
                zox_getv(by, SightDistance), zox_getv(by, SightCone), zox_getv(by, HearingDistance), zox_getv(by, SkyTint), terrain);
            const sense_of source = {
                .position = zox_getv(of, Position3D),
                .speed = velocity ? sense_speed(velocity->value) : 0,
                .light = sense_light(sky ? sky->value : 1, blocks ? blocks->value : 0, senser.tint)
            };
            got = sense(world, &senser, &source);
            if (got.seen > 0 || got.heard > 0) {
                position->value = source.position;
            }
        }
        keep_sensed(world, e, got, now, clarity, seen_at, heard_at);
    }
    zox_sys_on_end();
} zoxd_system(sensed_system);
