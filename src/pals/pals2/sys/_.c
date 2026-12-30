#define pal2_guards 6.0f    // tiles round its owner, who's in them it goes for
#define pal2_heel 2.0f      // from its owner, further it goes back

// a pal's target: the enemy nearest it round its owner, its owner once it's off, none while its owner isn't played
void pal2_target_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Target, target);
        target->value = 0;
        const entity body = zox_get_parent(world, e), owner = zox_valid(body) ? zox_get_link(world, body, AllyLink) : 0;
        const entity terrain = is_npc2_prey(world, owner) ? zox_get_link(world, owner, TerrainLink) : 0;
        if (!zox_valid(terrain)) {
            continue;
        }
        const float tile = zox_getv(terrain, Scale1);
        const float2 at = zox_getv(body, Position2), home = zox_getv(owner, Position2);
        entity bodies[body2_most];
        const int count = find_bodies2_near(world, terrain, home, pal2_guards * tile, bodies, body2_most);
        float nearest = FLT_MAX;
        for (int j = 0; j < count; j++) {
            const float distance = float2_distance(at, zox_getv(bodies[j], Position2));
            if (distance < nearest && body2_hurts(world, body, bodies[j])) {
                nearest = distance;
                target->value = bodies[j];
            }
        }
        if (!target->value && float2_distance(at, home) > pal2_heel * tile) {
            target->value = owner;
        }
    }
    zox_sys_on_end();
} zoxd_system(pal2_target_system);

// a pal hits who it goes for once it's in reach
void pal2_bite_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ActivateBegin);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ActivateBegin, begin);
        const entity body = zox_get_parent(world, e), npc2 = zox_valid(body) ? zox_get_child_by_id(world, body, zox_id(Pal2)) : 0;
        const entity foe = zox_valid(npc2) && !timer_busy(world, e) ? zox_getv(npc2, Target) : 0;
        if (zox_valid(foe) && body2_hurts(world, body, foe) &&
            float2_distance(zox_getv(body, Position2), zox_getv(foe, Position2)) < zox_getv(e, SkillRange) + body2_radius(world, foe)) {
            begin->value = zox_dirty_trigger;
        }
    }
    zox_sys_on_end();
} zoxd_system(pal2_bite_system);

// as many pals as there are of the item
void pal2_item_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Quantity);
    zox_sys_out(SkillCount);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Quantity, quantity);
        zox_sys_o(SkillCount, count);
        count->value = quantity->value;
    }
    zox_sys_on_end();
} zoxd_system(pal2_item_system);

static void zox_systems_pals2(ecs* world) {
    zox_system(
        pal2_item_system,
        zoxp_update,
        [in] items.Quantity,
        [out] skills.SkillCount,
        [none] pals2.ItemPal2
    );
    zox_system(
        pal2_bite_system,
        zoxp_contacts,
        [out] timers.ActivateBegin,
        [none] skills.Melee
    );
    zox_system(
        pal2_target_system,
        zoxp_update,
        [out] core.Target,
        [none] pals2.Pal2
    );
}
