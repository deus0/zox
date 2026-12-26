// Npcs glance at players: a humanoid npc's head (a skeleton with a head bone) looks at the player it sees (its
//  Target, sys/sight.c), and ahead again once it doesn't (bones/sys/head_look.c turns it)
//  - with no one to look at it looks around: its head turned a way for a while, half the time ahead, on to the next
//    (npc_look_around). Not asleep
//  - not while following someone (FollowTarget, a dialogue: its speakers look at each other); a place to walk to isn't someone
//  - boneless npcs (slimes) don't, see the todo (tumble towards the player)
#define look_around_seconds 2.6     // a way held, the turn to it in it
#define look_around_turn 0.7        // seconds a turn takes
#define look_around_yaw 0.9f        // radians to either side, at most
#define look_around_pitch 0.2f      // and up or down

// the way it looks in a stretch of time, one after another: ahead for half of them
static inline float2 look_around_way(uint seed, uint stretch) {
    const uint r = position_seed(seed, (int3) { stretch, 0, 0 });
    return r % 2 ? float2_zero : (float2) { look_around_yaw * ((r >> 1 & 255) / 127.5f - 1), look_around_pitch * ((r >> 9 & 255) / 127.5f - 1) };
}

// where its head's turned at a time (yaw, pitch): from who it is and when alone, nothing kept
float2 npc_look_around(uint seed, double time) {
    const double at = time / look_around_seconds + seed % 64 / 64.0;
    const uint stretch = (uint) at;
    const float turned = float_smoothstep((at - stretch) * look_around_seconds / look_around_turn);
    const float2 from = look_around_way(seed, stretch), to = look_around_way(seed, stretch + 1);
    return (float2) { from.x + (to.x - from.x) * turned, from.y + (to.y - from.y) * turned };
}

void npc_glance_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, sight);
        const entity skeleton = get_skeleton(world, e);
        const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
        if (!zox_valid(head)) {
            continue;
        }
        const entity follows = zox_get_link(world, e, FollowTarget);
        const byte is_with = zox_valid(follows) && zox_has(follows, Character);
        zox_getm(skeleton, LookAround)->value = is_with || zox_has(e, Sleeping) ? float2_zero : npc_look_around((uint) e, zox_current_time);
        if (is_with) {
            continue;
        }
        const entity look = zox_valid(sight->value) ? sight->value : 0;
        if (zox_getv(skeleton, LookTarget) != look) {
            zox_setv(skeleton, LookTarget, look);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_glance_system);
