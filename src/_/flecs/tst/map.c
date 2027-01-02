// tst: map, flecs' hashmap under its wrapper (mcr/map.c)
//  - 20000 keys alike in their low 32 bits, every one its own value as it grows; half removed, the others stay; put again replaces
//  - run: bash bsh/tst.sh map
#define zox_tst_map_count 20000

static inline ulong zox_tst_map_key(ulong i) {
    return (i << 32) | 7;
}

static void zox_tst_map_check(ecs* world) {
    (void) world;
    zox_map map;
    zox_map_begin(&map);
    zox_tst_check(!zox_map_find(&map, 7), "an empty map has a value");
    for (ulong i = 0; i < zox_tst_map_count; i++) {
        zox_map_put(&map, zox_tst_map_key(i), i + 1);
    }
    int wrong = 0, stayed = 0;
    for (ulong i = 0; i < zox_tst_map_count; i++) {
        wrong += zox_map_find(&map, zox_tst_map_key(i)) != i + 1;
    }
    zox_tst_check(!wrong, "[%i] of [%i] keys haven't their own value", wrong, zox_tst_map_count);
    for (ulong i = 0; i < zox_tst_map_count; i += 2) {
        zox_map_remove(&map, zox_tst_map_key(i));
    }
    zox_map_remove(&map, zox_tst_map_key(0));   // not there any more
    zox_map_put(&map, zox_tst_map_key(1), 99);
    for (ulong i = 0; i < zox_tst_map_count; i++) {
        const ulong value = zox_map_find(&map, zox_tst_map_key(i));
        stayed += i % 2 == 0 && value;
        wrong += i % 2 && value != (i == 1 ? 99 : i + 1);
    }
    zox_tst_check(!stayed, "[%i] removed are still there", stayed);
    zox_tst_check(!wrong, "[%i] kept lost their value as others were removed", wrong);
    zox_map_end(&map);
}
