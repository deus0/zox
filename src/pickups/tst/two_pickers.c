// tst: pickup_two_pickers, two that touch a pickup in the same frame: one of them is given it, once
//  - a 3D pickup (sphere_collide_system) and a 2D one (pickup2_touch_system), two pickers standing on both, each with an inventory:
//    what they hold together is the two. The 2D one comes once the 3D one is taken, as two taken in one frame are counted as one (todo/bugs.md)
//  - run: bash bsh/tst.sh pickup_two_pickers
static entity zox_tst_p2p_base, zox_tst_p2p_pickup, zox_tst_p2p_inventories[2];
static byte zox_tst_p2p_taken;

static int zox_tst_p2p_quantity(ecs* world) {
    int quantity = 0;
    for (byte i = 0; i < 2; i++) {
        entity slots[4];
        const uint count = zox_get_children_by_id(world, zox_tst_p2p_inventories[i], slots, 4, zox_id(Slot));
        for (uint j = 0; j < count; j++) {
            const entity item = zox_get_link(world, slots[j], DataLink);
            quantity += zox_valid(item) && zox_has(item, Quantity) ? zox_getv(item, Quantity) : 0;
        }
    }
    return quantity;
}

static void zox_tst_p2p_sphere(ecs* world, entity e, byte flat) {
    zox_setv(e, SphereRadius, 0.5f);
    zox_setv(e, CollisionDisabled, 0);
    if (flat) {
        zox_setv(e, Position2, float2_zero);
    } else {
        zox_setv(e, Position3D, float3_zero);
        zox_add(e, SphereCollider);
    }
}

static void zox_tst_p2p_pickers(ecs* world) {
    zox_tst_p2p_base = zox_new();
    zox_add(zox_tst_p2p_base, Item);
    zox_setv(zox_tst_p2p_base, Quantity, 1);
    zox_make_prefab(zox_tst_p2p_base);
    for (byte i = 0; i < 2; i++) {
        const entity user = zox_new();
        zox_add(user, PickUpperer);
        zox_tst_p2p_sphere(world, user, 0);
        zox_tst_p2p_sphere(world, user, 1);
        zox_tst_p2p_inventories[i] = spawn_slots(world, user, 4);
        zox_add(zox_tst_p2p_inventories[i], Inventory);
    }
}

static void zox_tst_p2p_spawn(ecs* world, byte flat) {
    zox_tst_p2p_pickup = zox_new();
    zox_add(zox_tst_p2p_pickup, Pickup);
    zox_setv(zox_tst_p2p_pickup, Quantity, 1);
    zox_setv(zox_tst_p2p_pickup, PickedUp, pickup_state_none);
    zox_link(world, zox_tst_p2p_pickup, ItemLink, zox_tst_p2p_base);
    if (!flat) {
        zox_setv(zox_tst_p2p_pickup, OverlapEvent, &on_overlap_pickup);
    }
    zox_tst_p2p_sphere(world, zox_tst_p2p_pickup, flat);
}

static byte zox_tst_p2p_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    zox_tst_waiting = "both pickups to be taken";
    if (!zox_tst_p2p_pickup) {
        zox_tst_p2p_pickers(world);
        zox_tst_p2p_spawn(world, 0);
    } else if (!zox_valid(zox_tst_p2p_pickup) && ++zox_tst_p2p_taken == 1) {
        zox_tst_p2p_spawn(world, 1);
    }
    return zox_tst_p2p_taken == 2;
}

static void zox_tst_p2p_check(ecs* world) {
    const int quantity = zox_tst_p2p_quantity(world);
    zox_tst_check(quantity == 2, "two pickups of one gave [%i] items", quantity);
}

void zox_tsts_pickup_two_pickers(ecs* world) {
    (void) world;
    zox_tst_add("pickup_two_pickers", zox_tst_p2p_ready, zox_tst_p2p_check, 10);
}
