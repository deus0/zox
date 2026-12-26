// tst: music_realm_restart, a realm generated again has one set of instruments, not another beside the old
//  - run: bash bsh/tst.sh music_realm_restart
static entity zox_tst_music_realm_restart_realm;
static byte zox_tst_music_realm_restart_started_again;

byte zox_tst_music_realm_restart_ready(ecs* world) {
    if (!zox_tst_music_realm_restart_realm) {
        zox_tst_music_realm_restart_realm = zox_ins(world, prefab_realm);
        realm_generate_start(world, zox_tst_music_realm_restart_realm);
        return 0;
    }
    if (!zox_has(zox_tst_music_realm_restart_realm, Generating)) {
        if (!zox_tst_music_realm_restart_started_again) {
            zox_tst_music_realm_restart_started_again = 1;
            zox_tst_waiting = "the realm to generate again";
            realm_generate_start(world, zox_tst_music_realm_restart_realm);
            return 0;
        }
        return 1;
    }
    zox_tst_waiting = "the realm to generate";
    return 0;
}

void zox_tst_music_realm_restart_check(ecs* world) {
    int count = 0;
    zox_each_child(world, zox_tst_music_realm_restart_realm, zox_id(Instruments), old) {
        count++;
    }
    zox_tst_check(count == 1, "a realm generated again has %i instrument holders", count);
}
