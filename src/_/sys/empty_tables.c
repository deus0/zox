// deletes the tables a load left empty (three of four), a millisecond's a frame till done (doc/flecs/speed.md)
//  - each worker walks every table a system's query matches, empty ones too
//  - asked for once a load, never each so often: one that's needed again is made again, and that's slow
//  - two walks: one marks the empty tables, the next deletes those still so
//  - off, with no merge, till it's asked for
#define zox_empty_tables_seconds 0.001

void empty_tables_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    int2 walk = zox_getv(it->system, EmptyTablesWalk);
    walk.x = zox_tables_delete_empty(world, walk.x, zox_empty_tables_seconds);
    walk.y += !walk.x;
    zox_setm(it->system, EmptyTablesWalk, walk);
    if (walk.y == 2) {
        zox_disable(it->system);
    }
    zox_sys_on_end();
} zoxd_system(empty_tables_system);

void delete_empty_tables(ecs* world) {
    zox_set(zox_id(empty_tables_system), EmptyTablesWalk, { { 0, 0 } });
    zox_enable(zox_id(empty_tables_system));
}
