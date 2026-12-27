// tst: empty_tables, the tables an entity left are deleted once asked for, over some frames (src/_/sys/empty_tables.c)
//  - 64 of them, one for each tag added to an entity. The one it's in stays, and its tags
//  - run: bash bsh/tst.sh empty_tables
#define zox_tst_empty_tables 64
static entity zox_tst_empty_tables_e;
static entity zox_tst_empty_tables_tags[zox_tst_empty_tables];
static int zox_tst_empty_tables_before;

static byte zox_tst_empty_tables_ready(ecs* world) {
    if (!zox_tst_empty_tables_e) {
        zox_tst_empty_tables_e = zox_new();
        for (byte i = 0; i < zox_tst_empty_tables; i++) {
            zox_tst_empty_tables_tags[i] = zox_new();
            zox_add_id(zox_tst_empty_tables_e, zox_tst_empty_tables_tags[i]);
        }
        zox_tst_empty_tables_before = zox_get_tables_count(world);
        delete_empty_tables(world);
    }
    zox_tst_waiting = "the walks over the tables";
    return zox_is_disabled(zox_id(empty_tables_system));
}

static void zox_tst_empty_tables_check(ecs* world) {
    const int count = zox_get_tables_count(world);
    zox_tst_check(count <= zox_tst_empty_tables_before - zox_tst_empty_tables + 1, "[%i] tables of [%i] are left", count,
        zox_tst_empty_tables_before);
    byte tags = 0;
    for (byte i = 0; i < zox_tst_empty_tables; i++) {
        tags += zox_has_id(zox_tst_empty_tables_e, zox_tst_empty_tables_tags[i]);
    }
    zox_tst_check(tags == zox_tst_empty_tables, "the entity has [%i] of its [%i] tags", tags, zox_tst_empty_tables);
}
