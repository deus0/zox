// humanoid: a person built from a table of parts and a table of joints: how a game says what its people are made of
//  bash bsh/build.sh humanoid --run
#define humanoid_seed 666
static const color skin = { 205, 150, 115, 255 }, eyes = { 60, 120, 190, 255 }, bone = { 235, 225, 200, 255 };

// what a person is made of: each part's slot, and its size, 1 as wide as a part can be. A left one is used for both sides
static const struct { const char* name; byte slot; float3 size; } person_parts[] = {
    { "chest", zox_slot_core, { 0.56f, 0.56f, 0.44f } },
    { "head", zox_slot_head, { 0.82f, 0.82f, 0.82f } },
    { "hips", zox_slot_hips, { 0.92f, 0.4f, 0.6f } },
    { "thigh", zox_slot_lthigh, { 0.54f, 0.8f, 0.54f } },
    { "calf", zox_slot_lcalf, { 0.46f, 0.86f, 0.46f } },
    { "foot", zox_slot_lfoot, { 0.4f, 0.3f, 0.8f } },
    { "shoulder", zox_slot_lshoulder, { 0.48f, 0.48f, 0.48f } },
    { "upper arm", zox_slot_lbicep, { 0.42f, 0.62f, 0.42f } },
    { "forearm", zox_slot_lforearm, { 0.4f, 0.68f, 0.4f } },
    { "hand", zox_slot_lhand, { 0.3f, 0.32f, 0.2f } },
};
#define person_parts_count (sizeof(person_parts) / sizeof(*person_parts))

// where the next part joins: from which part, into which slot, at which end of it, and how far off that in voxels
static const struct { byte from, slot, right_slot, anchor, right_anchor; int3 offset; } person_joints[] = {
    { zox_slot_core, zox_slot_head, 0, body_anchor_top, 0, { 0, 0, 0 } },
    { zox_slot_core, zox_slot_hips, 0, body_anchor_bottom, 0, { 0, 4, 0 } },
    { zox_slot_core, zox_slot_lshoulder, zox_slot_rshoulder, body_anchor_left, body_anchor_right, { 2, 5, 0 } },
    { zox_slot_hips, zox_slot_lthigh, zox_slot_rthigh, body_anchor_bottom, body_anchor_bottom, { 4, 3, 0 } },
    { zox_slot_lthigh, zox_slot_lcalf, zox_slot_rcalf, body_anchor_bottom, body_anchor_bottom, { 0, 3, 0 } },
    { zox_slot_lcalf, zox_slot_lfoot, zox_slot_rfoot, body_anchor_bottom, body_anchor_bottom, { 0, 1, 4 } },
    { zox_slot_lshoulder, zox_slot_lbicep, zox_slot_rbicep, body_anchor_bottom, body_anchor_bottom, { -1, 4, 0 } },
    { zox_slot_lbicep, zox_slot_lforearm, zox_slot_rforearm, body_anchor_bottom, body_anchor_bottom, { 0, 3, 0 } },
    { zox_slot_lforearm, zox_slot_lhand, zox_slot_rhand, body_anchor_bottom, body_anchor_bottom, { 0, 1, 1 } },
};

// a part's shape, a node graph its model is made by
static entity spawn_part_shape(ecs* world, entity realm, byte slot, byte3 size) {
    const byte depth = nodegraph_max_depth;
    const part_shape shape = { size, 0.7f, { 1, 1 } };      // a limb's end is 0.7 as wide as its top
    switch (slot) {
        case zox_slot_core: return spawn_blueprint_chest(world, realm, shape, depth, skin, bone, body_build_middle);
        case zox_slot_head: return spawn_blueprint_head_in_realm(world, realm, size, depth, skin, eyes, bone);
        case zox_slot_hips: return spawn_blueprint_hips(world, shape, depth, skin, bone, body_build_middle);
        case zox_slot_lfoot: return spawn_blueprint_foot(world, realm, size, depth, skin, bone, 1);
        case zox_slot_lhand: return spawn_blueprint_flesh_box(world, size, depth, skin, bone, 1);
        default: return spawn_blueprint_limb(world, realm, shape, depth, skin, bone, 1, body_build_middle);
    }
}

// the realm's parts, each an item: every character of the realm with a skeleton is built from them
static void spawn_person_parts(ecs* world, entity realm) {
    for (byte i = 0; i < person_parts_count; i++) {
        const byte slot = person_parts[i].slot;
        const byte3 size = byte3_scale3f(byte3_single(octree_size(nodegraph_max_depth)), person_parts[i].size);
        const entity part = spawn_realm_body_part2(world, realm, i + 1, slot == zox_slot_core ? body_limb_depth() + 1 : body_limb_depth(),
            person_parts[i].name, slot, spawn_part_shape(world, realm, slot, size), person_parts[i].size, 0).x;
        if (slot == zox_slot_head) {
            zox_add(part, Head);
        }
        for (byte j = 0; j < sizeof(person_joints) / sizeof(*person_joints); j++) {
            const int3 at = person_joints[j].offset;
            if (person_joints[j].from != slot) {
                continue;
            }
            const byte sides = person_joints[j].right_slot != 0;
            spawn_part_slot_definition(world, part, 0, person_joints[j].slot, person_joints[j].anchor, at, 0,
                sides ? part_side_left : part_side_any);
            if (sides) {
                spawn_part_slot_definition(world, part, 0, person_joints[j].right_slot, person_joints[j].right_anchor,
                    (int3) { -at.x, at.y, at.z }, 0, part_side_right);
            }
        }
    }
}

// once the window, the player's camera and the shaders are ready
void humanoid_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity realm = spawn_realm(world, zox_get_child_by_id(world, e, zox_id(Game)), humanoid_seed);
        spawn_person_parts(world, realm);
        // the prefab has a skeleton: the engine builds its body from its realm's parts, and moves its bones
        // the camera starts at z 3 and looks down -z
        const entity person = spawn_character3(world, prefab_character3_skeleton, realm, 0, humanoid_seed, 0, 0,
            (float3) { 0, 0, 2.4f }, quaternion_identity, "person");
        zox_add(person, DisableGravity);        // there's no ground to stand on
        add_eternal_euler(world, person, (float3) { 0, 30, 0 });    // degrees a second
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "humanoid";
    zox_game_camera_mode = zox_camera_state_first_person;   // without one it has no field of view, and sees nothing
    render_sun_direction = (float3) { 0.5f, 1, 0.8f };
    render_sun_light = float3_single(0.8f);
    render_ambient_light = float3_single(0.2f);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);   // each player gets a camera and a canvas
    zox_on_add(humanoid_start_event, [none] apps.ScreenReady);
}

// It shows a person of voxels with blue eyes, turning slowly
