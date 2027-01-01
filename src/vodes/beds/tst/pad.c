// tst: bed_pad, a gamepad gets out of bed: a player asleep in a bed of no world at all, its canvas the ui fixture's
//  - playing, its navigator's off. Asleep it's on, with "Wake" selected
//  - B wakes it, as "Wake" does
//  - run: bash bsh/tst.sh bed_pad
static entity zox_tst_bed_sleeper(ecs* world, entity player) {
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, 4);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    const entity e = zox_new();
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_link(world, e, TerrainLink, terrain);
    if (player) {
        zox_link(world, e, PlayerLink, player);
        zox_link(world, player, CharacterLink, e);
    }
    return e;
}

static byte zox_tst_bed_pad_ready(ecs* world) {
    static int step;
    static entity sleeper;
    zox_tst_progress(step);
    switch (step) {
        case 0:
            zox_tst_waiting = "the fixture canvas";
            if (!zox_tst_ui_fixture_canvas(world)) {
                return 0;
            }
            zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
            zox_remove(zox_tst_pad, Disabled);
            zox_remove(zox_tst_pad, Navigator);
            zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
            zox_setv(dbg_player, PlayerState, zox_player_state_playing);
            sleeper = zox_tst_bed_sleeper(world, dbg_player);
            break;
        case 1:
            character_sleep(world, sleeper, int3_zero);
            break;
        case 2: {
            zox_tst_waiting = "the pad on Wake";
            const entity target = zox_getv(zox_tst_pad, Target);
            if (!zox_valid(target) || !zox_get_parent_by_id(world, target, zox_id(SleepUI))) {
                return 0;
            }
            zox_tst_check(zox_getv(target, ClickEvent) == &button_event_wake, "it selects something else than Wake");
            zox_tst_pad_held[zox_btn_b] = 1;
            break;
        }
        case 3:
            zox_tst_pad_held[zox_btn_b] = 0;
            break;
        case 4:
            zox_tst_waiting = "B to wake it";
            if (zox_has(sleeper, Sleeping)) {
                return 0;
            }
            zox_delete(sleeper);
            return 1;
    }
    step++;
    return 0;
}
