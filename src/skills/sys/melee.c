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
    if (raycast->hit_block && zox_has(raycast->chunk, TerrainChunk)) {
        entity block = raycast->hit_block;
        if (!zox_valid(block)) {
            zox_loge("TerrainChunk is valid but block is not.");
            return;
        }
        float block_damage = randf_range(1, 3);
        damage_terrain_block(world, user, raycast->chunk, raycast->positionl, block_damage, raycast->hit, raycast->normal);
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
