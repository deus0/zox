// tst: assume, what a function takes as given of an entity (flecs/mcr/assume.c)
//  - with the component zox_assume (and _value) goes on and zox_assume_not leaves, without it the other way round
//  - no entity and a deleted one leave both
//  - zox_iter_assume skips only that one of a loop
//  - its entity is read once
//  - run: bash bsh/tst.sh assume
zoxc_byte(TstAssumed);

void zox_components_tst_assume(ecs* world) {
    zoxd_byte(TstAssumed);
}

static byte zox_tst_assume_value(ecs* world, entity e) {
    zox_assume_value(e, TstAssumed, 0);
    return zox_getv(e, TstAssumed);
}

static byte zox_tst_assume_without(ecs* world, entity e) {
    zox_assume_not_value(e, TstAssumed, 0);
    return 1;
}

static void zox_tst_assume_plain(ecs* world, entity e, int* gone_on) {
    zox_assume(e, TstAssumed);
    (*gone_on)++;
}

static void zox_tst_assume_not_plain(ecs* world, entity e, int* gone_on) {
    zox_assume_not(e, TstAssumed);
    (*gone_on)++;
}

byte zox_tst_assume_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_assume_check(ecs* world) {
    const entity with = zox_new(), without = zox_new(), deleted = zox_new();
    zox_setv(with, TstAssumed, 7);
    zox_setv(deleted, TstAssumed, 7);
    zox_delete(deleted);
    zox_tst_check(zox_tst_assume_value(world, with) == 7, "it left with the component there");
    zox_tst_check(!zox_tst_assume_value(world, without), "it went on without the component");
    zox_tst_check(!zox_tst_assume_value(world, 0) && !zox_tst_assume_value(world, deleted), "it went on with no entity");
    zox_tst_check(zox_tst_assume_without(world, without), "not, it left without the component");
    zox_tst_check(!zox_tst_assume_without(world, with), "not, it went on with the component");
    zox_tst_check(!zox_tst_assume_without(world, 0) && !zox_tst_assume_without(world, deleted), "not, it went on with no entity");
    const entity list[] = { without, with, 0, with };
    int count = 0, read = 0;
    for (int i = 0; i < 4; i++) {
        zox_iter_assume(list[(read++, i)], TstAssumed);
        count++;
    }
    zox_tst_check(count == 2, "[%i] of 4 went on in a loop, 2 have it", count);
    for (int i = 0; i < 4; i++) {
        zox_iter_assume_not(list[i], TstAssumed);
        count++;
    }
    zox_tst_check(count == 3, "not, [%i] of 4 went on in a loop, 1 is without it", count - 2);
    zox_tst_check(read == 4, "its entity was read [%i] times for 4", read);
    int gone_on = 0;
    zox_tst_assume_plain(world, with, &gone_on);
    zox_tst_assume_plain(world, without, &gone_on);
    zox_tst_check(gone_on == 1, "plain, [%i] of 2 went on, 1 has it", gone_on);
    gone_on = 0;
    zox_tst_assume_not_plain(world, with, &gone_on);
    zox_tst_assume_not_plain(world, without, &gone_on);
    zox_tst_check(gone_on == 1, "plain not, [%i] of 2 went on, 1 is without it", gone_on);
    zox_delete(with);
    zox_delete(without);
}
