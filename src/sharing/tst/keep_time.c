// tst: network_keeps_time, a minimised window's time goes on in a room and stops out of one
//  - the app minimised (opengl_dispose_resources) alone, hosting, joined with the host gone, and out again, its window back
//    between each: only in a room does its time go on
//  - the room and who joined just deleted, nothing said to anyone: no way out of a room has to know of it
//  - the room deleted while it's minimised: its time stops
//  - a realm there is kept by the same (its game paused, games/fun): with the app, and let go with it
//  - run: bash bsh/tst.sh network_keeps_time
static byte zox_tst_keep_time_stage = 0;
static byte zox_tst_keep_time_net = 0;          // the fixture's stage
static entity zox_tst_keep_time_app = 0;        // the program's own, put back
static entity zox_tst_keep_time_room = 0;
static entity zox_tst_keep_time_player = 0;
static entity zox_tst_keep_time_realm = 0;
static byte zox_tst_keep_time_went[4];          // alone, hosting, joined, out

static byte zox_tst_keep_time_minimised(ecs* world) {
    opengl_dispose_resources(world);
    const byte went = updating_time;
    opengl_restore_resources(world);
    return went;
}

byte zox_tst_network_keeps_time_ready(ecs* world) {
    if (zox_tst_keep_time_stage == 0) {
        zox_tst_keep_time_app = main_app;
        main_app = zox_new();
        zox_add(main_app, App);
        zox_tst_keep_time_realm = zox_new();
        zox_add(zox_tst_keep_time_realm, Realm);
        zox_tst_keep_time_stage = 1;
        return 0;
    }
    if (zox_tst_keep_time_stage == 1) {
        zox_tst_keep_time_went[0] = zox_tst_keep_time_minimised(world);
        zox_tst_keep_time_stage = 2;
    }
    if (zox_tst_keep_time_stage == 2) {
        if (!zox_tst_netpeers_joined_ready(world, &zox_tst_keep_time_net, &zox_tst_keep_time_room, &zox_tst_keep_time_player, 1)) {
            return 0;
        }
        zox_tst_waiting = "the app to keep its time in a room";
        if (!zox_has(main_app, KeepsTime) || !zox_has(zox_tst_keep_time_realm, KeepsTime)) {
            return 0;
        }
        zox_tst_keep_time_went[1] = zox_tst_keep_time_minimised(world);
        zox_delete(zox_tst_keep_time_room);
        zox_tst_keep_time_stage = 3;
        return 0;
    }
    if (zox_tst_keep_time_stage < 6) {
        zox_tst_keep_time_stage++;      // the system has seen it gone
        return 0;
    }
    if (zox_tst_keep_time_stage == 6) {
        opengl_dispose_resources(world);
        zox_tst_keep_time_went[2] = updating_time;
        zox_delete(zox_tst_keep_time_player);
        zox_tst_keep_time_stage = 7;
        return 0;
    }
    zox_tst_waiting = "the app's time its own out of the room";
    if (zox_has(main_app, KeepsTime) || zox_has(zox_tst_keep_time_realm, KeepsTime)) {
        return 0;
    }
    zox_tst_keep_time_went[3] = updating_time;
    opengl_restore_resources(world);
    zox_delete(main_app);
    zox_delete(zox_tst_keep_time_realm);
    main_app = zox_tst_keep_time_app;
    return 1;
}

void zox_tst_network_keeps_time_check(ecs* world) {
    (void) world;
    zox_tst_check(!zox_tst_keep_time_went[0], "alone and minimised its time went on");
    zox_tst_check(zox_tst_keep_time_went[1], "a minimised host's time stopped");
    zox_tst_check(zox_tst_keep_time_went[2], "a minimised player's time stopped, joined with its host gone");
    zox_tst_check(!zox_tst_keep_time_went[3], "minimised and out of the room its time went on");
    zox_tst_check(updating_time, "its window back its time is stopped");
}
