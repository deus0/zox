// TODO: Move resource use out of this System
// NOTE: A melee skill used (Activate): its cost paid, its user's swing started; the damage lands at the swing's hit
//  (melee_hit, from the hit mark: eve/melee_hit.c), the windup is only animation
// its swing this use: one of its kinds (SkillSwings) at random, a punch without any
static inline byte melee_swing_pick(ecs* world, entity skill) {
    const byte kinds = zox_has(skill, SkillSwings) ? zox_getv(skill, SkillSwings) : 0;
    byte count = 0;
    for (byte k = 0; k < 8; k++) {
        count += (kinds >> k) & 1;
    }
    if (!count) {
        return zox_swing_punch;
    }
    byte pick = zox_rand() % count;
    for (byte k = 0; k < 8; k++) {
        if (((kinds >> k) & 1) && !pick--) {
            return k;
        }
    }
    return zox_swing_punch;
}

void melee_hit(ecs* world, entity e, entity user);     // below

void melee_system(iter* it) {
    byte dbg_log = 0;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SkillCost);
    (void) SkillCost_;
    zox_sys_in(Activate);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e()
        zox_sys_i(Activate, active);
        if (active->value != zox_dirty_active) {
            continue;
        }
        // user validation
        entity user = zox_get_parent(world, e);
        if (!zox_valid(user)) {
            zox_loge("Skill has Invalid User [%s]",
                zox_get_name(e));
            continue;
        }
        if (zox_has(user, Dead)) {
            if (dbg_log) {
                zox_logw("User [%s] is Dead, Cannot Attack.",
                    zox_get_name(user));
            }
            continue;
        }
        if (zox_has(user, Position2)) {     // no skeleton to swing: it hits at once
            if (skill_pay_cost(world, e, user)) {
                melee_hit(world, e, user);
            }
            continue;
        }
        // validate their components
        if (!raycast_of(world, user)) {
            zox_loge("User [%s]: Invalid Melee Components",
                zox_get_name(user));
            continue;
        }
        if (!skill_pay_cost(world, e, user)) {
            continue;
        }
        // the swing over its SwingTime (attack speed): its windup is animation, it hits at its hit mark (melee_hit,
        //  eve/melee_hit.c)
        //  one without a skeleton (a slime) pounces at it (sys/pounce.c)
        if (zox_valid(get_skeleton(world, user))) {
            skeleton_swing_begin(world, user, e, zox_current_time, zox_getv(e, SwingTime), melee_swing_pick(world, e),
                float3_zero);
        } else {
            pounce_begin(world, user, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(melee_system);

// the block its user aims at
static void melee_hit_block(ecs* world, entity user, const RaycastVoxelData* raycast) {
    if (raycast->voxel && raycast->hit_block && zox_has(raycast->chunk, TerrainChunk)) {
        entity block = raycast->hit_block;
        if (!zox_valid(block)) {
            zox_loge("TerrainChunk is valid but block is not.");
            return;
        }
        float block_damage = randf_range(1, 3);
        damage_terrain_block(world, user, raycast->chunk, raycast->positionl, block_damage, raycast->hit, raycast->normal);
        // Hit Bedrock!
        /*if (zox_has(block, BlockInvinsible)) {
            // cannot destroy voxel sound
            spawn_sound_effect(world, sound_effect_block_hard, user);
            return;
        }
        // effect our terrain here
        byte3 positionl = raycast->positionl;
        entity chunk = raycast->chunk;
        // First check Vode:
        VoxelNode* root = zox_getm(chunk, VoxelNode);
        VoxelNode* leaf = open_VoxelNode(root, raycast->depth, positionl, 0); //  getm
        // TODO: Subdivide Octree if not lowest level! we need it at lowest level for destruction
        if (!leaf) {
            zox_loge("Leaf is null in melee system");
            return;
        }
        byte linked = is_linked_VoxelNode(leaf);
        entity world_block;
        if (linked) {
            world_block = get_entity_VoxelNode(leaf);
        }
        // TODO: Refactor this damage into a damage system against blocks
        // Create new block health
        float block_health;
        if (!zox_valid(world_block) || !zox_has(world_block, StatValue)) {
            float2 health_start_range = zox_has(block, BlockHealth) ? zox_getv(block, BlockHealth) : (float2) { 1, 1 };
            block_health = randf_range(health_start_range.x, health_start_range.y);
        } else {
            block_health = zox_getv(world_block, StatValue);
        }
        block_health -= block_damage;
        if (block_health <= 0) {
            // Only dispose block if had to spawn health entity
            if (zox_valid(world_block)) {
                zox_delete(world_block);
                dispose_node_link_VoxelNode(leaf);
                if (dbg_log_block) {
                    zox_log("Disposing of Block");
                }
            }
            // finally remove from chunk
            VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = 0, .pos = positionl, .origin = zox_voxel_origin_player });
        } else {
            if (!zox_valid(world_block)) {
                // create health entity
                // TODO: Get health off meta or use prefab
                world_block = zox_new();
                zox_set_unique_name(world_block, "block_health");
                link_node_VoxelNode(leaf, world_block);
                zox_set(world_block, StatValue, { block_health });
                if (dbg_log_block) {
                    zox_log("- New Block Health [%s]:%f", zox_get_name(world_block), block_health);
                }
            } else if (!zox_has(world_block, StatValue)) {
                zox_set(world_block, StatValue, { block_health });
                if (dbg_log_block) {
                    zox_log("- Grass Block Health [%s]:%f", zox_get_name(world_block), block_health);
                }
            } else {
                StatValue* health = zox_getm(world_block, StatValue);
                health->value = block_health;
                if (dbg_log_block) {
                    zox_log("- Block Health [%s]:%f", zox_get_name(world_block), block_health);
                }
            }
        }
        // VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        // a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = 0, .pos = positionl });
        // add health to block child
        // destroy voxel sound
        spawn_sound_effect(world, sound_effect_block_hit, user);
        // hit block popup
        float3 popup_position = raycast->positionf;
        popup_position.x += randf_range(-0.15f, 0.15f);
        popup_position.z += randf_range(-0.15f, 0.15f);
        popup_position.y += randf_range(0.2f, 0.33f);
        char popup_text[64];
        sprintf(popup_text, "%i", (int) floor(block_damage));
        spawn_popup3_easy(world, popup_text, popup_color, popup_position, 2.5f, randf_range(4, 8));
        if (dbg_log) {
            zox_log("User [%s] hit block at []", zox_get_name(user));
        }*/
    }
}

// NOTE: A melee skill's hit, at its swing's hit mark: what the user aims at now takes the damage (a character, a
//  block), out of range or nothing a swing's sound
uint zox_melee_hits = 0;            // counted for tst punch_wind_up
uint zox_melee_player_hits = 0;     // only players', not an npc's fighting nearby
double zox_melee_hit_time = 0;      // the last's
double zox_melee_player_hit_time = 0;

void melee_hit(ecs* world, entity e, entity user) {
    zox_melee_hits++;
    zox_melee_hit_time = zox_current_time;
    if (zox_valid(user) && zox_valid(zox_get_link(world, user, PlayerLink))) {
        zox_melee_player_hits++;
        zox_melee_player_hit_time = zox_current_time;
    }
    if (zox_has(user, Dead)) {
        return;
    }
    const byte flat = zox_has(user, Position2), strikes = flat && zox_has(e, SkillStrikes);
    if (flat && !strikes) {
        spawn_swing2(world, e, user);
    } else if (!flat && !raycast_of(world, user)) {
        return;
    }
    melee_found found[body2_most];
    const int count = strikes ? find_strikes2(world, e, user, found) : flat ? find_melee2(world, e, user, found) : find_melee3(world, e, user, found);
    if (count <= 0) {
        spawn_sound_effect(world, count == melee_out_of_range ? sound_effect_out_of_range : sound_effect_swing, user);
        return;
    }
    for (int i = 0; i < count; i++) {
        if (strikes) {
            spawn_strike2(world, e, found[i].hit);
        }
        if (flat || zox_has(found[i].hit, Character3)) {
            skill_hit(world, e, user, found[i].hit, found[i].way);
        } else {
            melee_hit_block(world, user, raycast_of(world, user));
        }
    }
}
