// tst: drop_action, a player's drop (sys/drop.c) drops what its picked actionbar slot holds into the world
//  - bare: a player, its drop action, a character with an actionbar and a stack of three in its picked slot
//  - pressed and still held nothing is dropped, let go in a tap the stack goes down by one, a pickup of one that links
//    who dropped it; held on, the rest drops as one pickup; a slot that's not the picked one is never touched
//  - run: bash bsh/tst.sh drop_action
static byte zox_tst_da_made;
static entity zox_tst_da_realm, zox_tst_da_base;

static byte zox_tst_drop_action_ready(ecs* world) {
    zox_tst_waiting = "the shader a dropped thing's cube is drawn with";
    return zox_valid(main_app) && zox_has(main_app, ShadersReady);
}

// what's on the ground by the character, counting the quantities
static int zox_tst_da_dropped(ecs* world, entity character, int* pickups) {
    int quantity = 0;
    *pickups = 0;
    zox_each_child(world, zox_tst_da_realm, zox_id(Pickup), pickup) {
        if (zox_get_link(world, pickup, PickupDropper) == character) {
            (*pickups)++;
            quantity += zox_getv(pickup, Quantity);
        }
    }
    return quantity;
}

static void zox_tst_drop_action_check(ecs* world) {
    zox_tst_da_realm = zox_new();
    zox_tst_da_base = zox_new();
    zox_add(zox_tst_da_base, Item);
    zox_setv(zox_tst_da_base, Quantity, 1);
    zox_make_prefab(zox_tst_da_base);
    const entity player = zox_new(), actions = zox_new(), action = zox_new(), character = zox_new();
    zox_add(actions, InputActions);
    zox_set_parent(world, actions, player);
    zox_add(action, ActionDrop);
    zox_setv(action, ZeviceButton, 0);
    zox_set_parent(world, action, actions);
    zox_setv(character, Position3D, float3_zero);
    zox_setv(character, Rotation3D, ((float4) { 0, 0, 0, 1 }));
    zox_setv(character, ActionIndex, 1);
    zox_link(world, character, RealmLink, zox_tst_da_realm);
    zox_set_link(world, player, CharacterLink, character);
    zox_add(spawn_slots(world, character, 3), Actionbar);
    const entity other = get_actionbar_slot(world, character, 0), picked = get_actionbar_slot(world, character, 1);
    zox_tst_check(other && picked && other != picked, "an actionbar's slots weren't found by their place");
    const entity item = spawn_item_pickedup(world, zox_tst_da_base, character, 3);
    zox_set_link(world, picked, DataLink, item);
    zox_set_link(world, other, DataLink, spawn_item_pickedup(world, zox_tst_da_base, character, 3));
    int pickups;
    // pressed, still held: nothing yet
    zox_setv(action, ZeviceButton, process_input_button(0, 1));
    zox_add(action, KeyDown);
    zox_run(world, zox_id(player_drop_system));
    zox_tst_check(zox_getv(item, Quantity) == 3 && !zox_tst_da_dropped(world, character, &pickups), "pressed and held, it already dropped");
    // let go: one
    zox_setv(action, ZeviceButton, process_input_button(0, 0));
    zox_run(world, zox_id(player_drop_system));
    zox_tst_check(zox_getv(item, Quantity) == 2, "a tap left the stack at [%i], not 2", zox_getv(item, Quantity));
    zox_tst_check(zox_tst_da_dropped(world, character, &pickups) == 1 && pickups == 1, "a tap dropped [%i] in [%i] pickups, not one of one",
        zox_tst_da_dropped(world, character, &pickups), pickups);
    // held on: the rest
    zox_setv(action, ZeviceButton, process_input_button(0, 1));
    zox_remove(action, KeyDown);
    zox_add(action, KeyDown);
    zox_setv(action, DropPressed, zox_current_time - drop_hold_time - 0.1);
    zox_run(world, zox_id(player_drop_system));
    zox_tst_check(zox_getv(item, Quantity) == 0, "held on, the stack left is [%i], not none", zox_getv(item, Quantity));
    zox_tst_check(zox_tst_da_dropped(world, character, &pickups) == 3 && pickups == 2, "held on, [%i] were dropped in [%i] pickups, not 3 in 2",
        zox_tst_da_dropped(world, character, &pickups), pickups);
    zox_tst_check(zox_getv(zox_get_link(world, other, DataLink), Quantity) == 3, "a slot not picked lost items");
    // and kept held it doesn't drop again
    zox_run(world, zox_id(player_drop_system));
    zox_tst_check(zox_tst_da_dropped(world, character, &pickups) == 3, "held on, it dropped again");
}

static void zox_tsts_drop_action(ecs* world) {
    (void) world;
    zox_tst_add("drop_action", zox_tst_drop_action_ready, zox_tst_drop_action_check, 10);
    zox_tst_set_setup("drop_action", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("drop_action");
    zox_tst_set_manual("drop_action");
}

// tst: drop_thrown, a drop run by the game's own frames, on a floor: it's thrown ahead of its dropper and lies there
//  - a bare player and character on the terrain collision tests' floor (its top at y 2), facing z, its drop let go: the
//    system itself (its phase, its spawns deferred) makes the pickup, waited on till it's grounded
//  - run: bash bsh/tst.sh drop_thrown
static entity zox_tst_dt_realm;

static byte zox_tst_dt_floor(const int3 block) {
    return block.y < 4;
}

static entity zox_tst_dt_pickup(ecs* world) {
    zox_each_child(world, zox_tst_dt_realm, zox_id(Pickup), pickup) {
        return pickup;
    }
    return 0;
}

static byte zox_tst_drop_thrown_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (!zox_tst_dt_realm) {
        zox_tst_waiting = "the shader a dropped thing's cube is drawn with";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
            return 0;
        }
        const int3 chunks[] = { { 0, 0, 0 } };
        const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_dt_floor);
        zox_tst_dt_realm = zox_new();
        const entity base = zox_new();
        zox_add(base, Item);
        zox_setv(base, Quantity, 1);
        zox_make_prefab(base);
        const entity player = zox_new(), actions = zox_new(), action = zox_new(), character = zox_new();
        zox_add(actions, InputActions);
        zox_set_parent(world, actions, player);
        zox_add(action, ActionDrop);
        zox_setv(action, ZeviceButton, 0);
        zox_set_parent(world, action, actions);
        zox_setv(character, Position3D, ((float3) { 4, 3, 2 }));
        zox_setv(character, Rotation3D, ((float4) { 0, 0, 0, 1 }));
        zox_setv(character, ActionIndex, 0);
        zox_link(world, character, RealmLink, zox_tst_dt_realm);
        zox_link(world, character, TerrainLink, terrain);
        zox_set_link(world, player, CharacterLink, character);
        zox_add(spawn_slots(world, character, 1), Actionbar);
        zox_set_link(world, get_actionbar_slot(world, character, 0), DataLink, spawn_item_pickedup(world, base, character, 1));
        zox_setv(action, DropPressed, zox_current_time);
        return 0;
    }
    zox_tst_waiting = "the thrown item to lie on the floor";
    const entity pickup = zox_tst_dt_pickup(world);
    return pickup && zox_has(pickup, Grounded) && zox_getv(pickup, Grounded) == ground_state_grounded &&
        float3_length(zox_getv(pickup, Velocity3D)) < 0.05f;
}

static void zox_tst_drop_thrown_check(ecs* world) {
    const float3 at = zox_getv(zox_tst_dt_pickup(world), Position3D);
    zox_log("[tst] drop_thrown lies at [%.2f %.2f %.2f]", at.x, at.y, at.z);
    zox_tst_check(at.z > 2.7f, "it lies at z [%.2f], not ahead of its dropper at z 2", at.z);
    zox_tst_check(fabsf(at.x - 4) < 0.3f, "it went sideways, to x [%.2f] from 4", at.x);
    zox_tst_check(at.y > 2 && at.y < 2.3f, "it doesn't lie on the floor (y 2), at y [%.2f]", at.y);
}

static void zox_tsts_drop_thrown(ecs* world) {
    (void) world;
    zox_tst_add("drop_thrown", zox_tst_drop_thrown_ready, zox_tst_drop_thrown_check, 10);
    zox_tst_set_setup("drop_thrown", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("drop_thrown");
    zox_tst_set_manual("drop_thrown");
}
