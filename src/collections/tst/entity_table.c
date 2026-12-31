// tst: entity_table, a byte about each entity a function meets, asked once as it's met
//  - 150 of them asked for three times: each asked once, whatever places their ids fall on. None is 0 and never asked
//  - more than it has places for: each its own still, two whose ids fall on one place too
//  - a deleted one is 0
//  - run: bash bsh/tst.sh entity_table

// a table by hand, what each of the ids from 0 (none) to 9 is: 0 for those not said
#define zox_tst_entity_table(name, ...) \
    entity_table name = { .length = 9, .entities = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 }, .values = { __VA_ARGS__ } }

static int zox_tst_et_asked = 0;

static byte zox_tst_et_ask(ecs* world, entity e) {
    (void) world;
    zox_tst_et_asked++;
    return 1 + e % 250;
}

static byte zox_tst_entity_table_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_entity_table_check(ecs* world) {
    entity list[entity_table_places + 1];
    for (int i = 0; i <= entity_table_places; i++) {
        list[i] = zox_new();
    }
    entity_table table = { 0 };
    int wrong = 0;
    for (int loop = 0; loop < 3; loop++) {
        entity_table_of(&table, world, zox_tst_et_ask);
        for (int i = 0; i < 150; i++) {
            wrong += entity_table_get(&table, list[i]) != 1 + list[i] % 250;
        }
    }
    zox_tst_check(!wrong && zox_tst_et_asked == 150, "[%i] answers are wrong, [%i] asked of 150", wrong, zox_tst_et_asked);
    zox_tst_check(!entity_table_get(&table, 0) && zox_tst_et_asked == 150, "none is [%i]", entity_table_get(&table, 0));
    for (int loop = 0; loop < 2; loop++) {
        for (int i = 0; i <= entity_table_places; i++) {
            wrong += entity_table_get(&table, list[i]) != 1 + list[i] % 250;
        }
    }
    zox_tst_check(!wrong, "[%i] answers are wrong past its places", wrong);
    zox_delete(list[1]);
    entity_table fresh = { 0 };
    entity_table_of(&fresh, world, zox_tst_et_ask);
    zox_tst_check(!entity_table_get(&fresh, list[1]), "a deleted one is [%i]", entity_table_get(&fresh, list[1]));
    for (int i = 0; i <= entity_table_places; i++) {
        if (zox_valid(list[i])) {
            zox_delete(list[i]);
        }
    }
}
