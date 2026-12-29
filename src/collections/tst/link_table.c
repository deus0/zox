// tst: link_table, a byte about each of a list's entities, each asked once, when it's met
//  - of 300, the 300th's asked for alone: one asked, not the list; again: none. 0 is none, past the list as no entity
//  - kept for the same list, begun again for a longer one
//  - run: bash bsh/tst.sh link_table

// a table by hand, its bytes from 0 (none) up, 0 past them
#define zox_tst_link_table(name, ...) \
    short name##_list[] = { __VA_ARGS__ }, name##_bytes[sizeof(name##_list) / sizeof(short) + 1] = { __VA_ARGS__ }; \
    link_table name = { .bytes = name##_bytes, .length = sizeof(name##_list) / sizeof(short) - 1 }

static int zox_tst_lt_asked = 0;

static byte zox_tst_lt_ask(ecs* world, entity e) {
    (void) world;
    zox_tst_lt_asked++;
    return e ? e % 256 : 7;
}

static byte zox_tst_link_table_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_link_table_check(ecs* world) {
    entity list[300];
    for (int i = 0; i < 300; i++) {
        list[i] = 1000 + i;
    }
    link_table table = { 0 };
    for (int loop = 0; loop < 3; loop++) {
        link_table_of(table, world, list, 299, zox_tst_lt_ask);
        zox_tst_check(link_table_get(&table, 299) == 1298 % 256, "the 299th is [%i]", link_table_get(&table, 299));
    }
    zox_tst_check(zox_tst_lt_asked == 2, "asked [%i] times, not once for no entity and once for the 299th", zox_tst_lt_asked);
    zox_tst_check(!link_table_get(&table, 0) && link_table_get(&table, 300) == 7, "none is [%i], past the list [%i]",
        link_table_get(&table, 0), link_table_get(&table, 300));
    link_table_of(table, world, list, 300, zox_tst_lt_ask);
    zox_tst_check(link_table_get(&table, 300) == 1299 % 256 && link_table_get(&table, 1) == 1000 % 256,
        "a longer list's 300th is [%i], its 1st [%i]", link_table_get(&table, 300), link_table_get(&table, 1));
    zox_tst_check(link_table_entity(&table, 300) == 1299 && !link_table_entity(&table, 0) && !link_table_entity(&table, 301),
        "its entities are [%i], [%i] at none, [%i] past it", (int) link_table_entity(&table, 300), (int) link_table_entity(&table, 0),
        (int) link_table_entity(&table, 301));
}
