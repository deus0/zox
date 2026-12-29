// tst: pickup_dropper, an item dropped by hand waits for anyone, and longer for who dropped it (on_overlap_pickup)
//  - bare characters, each with an inventory: one drops one of its stack of three twice, a third drops its one and goes
//    (its link is to one gone): the other takes the second once pickup_delay has passed, the dropper not the first till
//    pickup_dropper_delay more has, the third the other takes as soon as the wait for anyone is over
//  - each tries the overlap every frame on a fixed clock, and the check reads when each first took
//  - run: bash bsh/tst.sh pickup_dropper
static entity zox_tst_pdr_drops[3], zox_tst_pdr_dropper, zox_tst_pdr_other;
static double zox_tst_pdr_start, zox_tst_pdr_taken[3];
static byte zox_tst_pdr_stack, zox_tst_pdr_made;

static entity zox_tst_pdr_character(ecs* world, entity realm, entity base, byte quantity, entity* slot) {
    const entity e = zox_new();
    zox_add(e, PickUpperer);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, ((float4) { 0, 0, 0, 1 }));
    zox_link(world, e, RealmLink, realm);
    const entity inventory = spawn_slots(world, e, 4);
    zox_add(inventory, Inventory);
    *slot = zox_get_child_by_id(world, inventory, zox_id(Slot));
    zox_set_link(world, *slot, DataLink, spawn_item_pickedup(world, base, e, quantity));
    return e;
}

static byte zox_tst_pickup_dropper_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (!zox_tst_pdr_made) {
        zox_tst_waiting = "the shader a dropped thing's cube is drawn with";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
            return 0;
        }
        const entity realm = zox_new(), base = zox_new();
        zox_add(base, Item);
        zox_setv(base, Quantity, 1);
        zox_make_prefab(base);
        entity slot, slot_other, slot_gone;
        zox_tst_pdr_dropper = zox_tst_pdr_character(world, realm, base, 3, &slot);
        zox_tst_pdr_other = zox_tst_pdr_character(world, realm, base, 1, &slot_other);
        const entity gone = zox_tst_pdr_character(world, realm, base, 1, &slot_gone);
        zox_tst_pdr_made = 1;
        zox_tst_pdr_start = zox_current_time;
        zox_tst_pdr_drops[0] = drop_slot_item(world, zox_tst_pdr_dropper, slot, 1);
        zox_tst_pdr_drops[1] = drop_slot_item(world, zox_tst_pdr_dropper, slot, 1);
        zox_tst_pdr_drops[2] = drop_slot_item(world, gone, slot_gone, 1);
        zox_tst_pdr_stack = zox_getv(zox_get_link(world, slot, DataLink), Quantity);
        zox_delete(gone);
        (void) slot_other;
        return 0;
    }
    for (byte i = 0; i < 3; i++) {
        const entity pickup = zox_tst_pdr_drops[i];
        if (zox_tst_pdr_taken[i] || !zox_valid(pickup)) {
            continue;
        }
        on_overlap_pickup(world, pickup, i == 0 ? zox_tst_pdr_dropper : zox_tst_pdr_other);
        if (zox_getv(pickup, PickedUp) != pickup_state_none) {
            zox_tst_pdr_taken[i] = zox_current_time - zox_tst_pdr_start;
        }
    }
    zox_tst_waiting = "the pickups to be taken";
    return zox_tst_pdr_taken[0] && zox_tst_pdr_taken[1] && zox_tst_pdr_taken[2];
}

static void zox_tst_pickup_dropper_check(ecs* world) {
    (void) world;
    zox_log("[tst] pickup_dropper stack [%i], taken after [%.3f] [%.3f] [%.3f]s", zox_tst_pdr_stack, zox_tst_pdr_taken[0],
        zox_tst_pdr_taken[1], zox_tst_pdr_taken[2]);
    zox_tst_check(zox_tst_pdr_stack == 1, "two dropped of three left a stack of [%i], not 1", zox_tst_pdr_stack);
    zox_tst_check(zox_tst_pdr_taken[1] >= pickup_delay - 0.02 && zox_tst_pdr_taken[1] < pickup_delay + 0.1,
        "another took it after [%.3f]s, not as soon as its wait of [%.3f]s was over", zox_tst_pdr_taken[1], pickup_delay);
    zox_tst_check(zox_tst_pdr_taken[2] < pickup_delay + 0.1, "with its dropper gone it was taken after [%.3f]s", zox_tst_pdr_taken[2]);
    zox_tst_check(zox_tst_pdr_taken[0] >= pickup_delay + pickup_dropper_delay - 0.02 && zox_tst_pdr_taken[0] < pickup_delay + pickup_dropper_delay + 0.1,
        "the dropper took it back after [%.3f]s, its wait [%.3f]s", zox_tst_pdr_taken[0], pickup_delay + pickup_dropper_delay);
}

void zox_tsts_pickup_dropper(ecs* world) {
    (void) world;
    zox_tst_add("pickup_dropper", zox_tst_pickup_dropper_ready, zox_tst_pickup_dropper_check, 10);
    zox_tst_set_setup("pickup_dropper", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("pickup_dropper");
    zox_tst_set_manual("pickup_dropper");
}
