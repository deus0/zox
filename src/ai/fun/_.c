void set_character3_npc(ecs* world, entity c, byte npc) {
    if (npc) {
        zox_add(c, Npc);
        zox_add(c, Jumper);
        zox_set(c, Behaviour, { zox_behaviour_idle });
        zox_set(c, DefaultBehaviour, { zox_behaviour_wander });
        zox_set(c, TargetPosition, { float3_zero });
        zox_set(c, MoveToBuffer, { default_npc_follow_distance });
    } else {
        zox_add(c, Npc);
        zox_add(c, Jumper);
        zox_remove(c, Behaviour);
        zox_remove(c, DefaultBehaviour);
        zox_remove(c, TargetPosition);
        zox_remove(c, MoveToBuffer);
    }
}

int count_entities_npc(ecs *world) {
    return zox_count_types(Npc);
}

void follow_target(ecs* world, entity e, entity target, float distance) {
    zox_set(e, Behaviour, { zox_behaviour_follow });
    zox_set_link(world, e, FollowTarget, target);
    zox_set(e, MoveToBuffer, { distance });
    zox_remove(e, Running);     // it walks, unless who leads it says (pals/sys/follow.c)
}

void unfollow(ecs* world, entity e) {
    if (!zox_valid(e)) {
        return;
    }
    zox_set(e, Behaviour, { zox_behaviour_idle });
    zox_set_link(world, e, FollowTarget, 0);
    zox_set(e, MoveToBuffer, { default_npc_follow_distance });
}
