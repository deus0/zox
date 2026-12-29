// what ai says of an npc: who it is, what it does and why, where to, who it goes round, whom it sees, the ground it's on, its brain
static int npc_says_it(ecs* world, entity npc, char* text, int size) {
    char who[32];
    const char* kind = character_kind(world, npc);
    npc_says_who(world, npc, who, sizeof(who));
    return zox_has(npc, ZoxName) ? snprintf(text, size, "%s, %s %s", who, npc_says_a(kind), kind) : snprintf(text, size, "%s", who);
}

static int npc_says_does(ecs* world, entity npc, char* text, int size) {
    static const char* const does[] = { "stands", "wanders", "flees", "fights", "goes along", "on its way" };
    const byte behaviour = zox_getv(npc, Behaviour);
    return snprintf(text, size, "%s", zox_has(npc, Dead) ? "dead" : zox_has(npc, Sleeping) ? "sleeps" :
        zox_has(npc, DisableMovement) ? "held still" : does[behaviour]);
}

// who it's in a talk with, 0 nobody
static entity npc_says_talks(ecs* world, entity npc) {
    zox_each_linked(world, SpeakerLinks, npc, process) {
        const entity a = get_speaker_a(world, process);
        return a == npc ? get_speaker_b(world, process) : a;
    }
    return 0;
}

// by what decided it (sys/), 0 where a way or a place to stay was asked for elsewhere: they say
static int npc_says_why(ecs* world, entity npc, char* text, int size) {
    char who[32];
    npc_says_who(world, zox_get_link(world, npc, AttackerLink), who, sizeof(who));
    switch (zox_getv(npc, Behaviour)) {
        case zox_behaviour_attack:
            return snprintf(text, size, "%s is its foe", who);
        case zox_behaviour_flee:
            return snprintf(text, size, zox_has(npc, Coward) ? "a coward, from %s" : "badly hurt, from %s", who);
        case zox_behaviour_follow:
            return zox_valid(npc_says_talks(world, npc)) ? snprintf(text, size, "in a talk") : 0;
        case zox_behaviour_wander:
            if (zox_has(npc, HomePosition) && wander_is_far(zox_getv(npc, Position3D), zox_getv(npc, HomePosition))) {
                return snprintf(text, size, "too far off, back home");
            }
            return snprintf(text, size, zox_has(npc, Critter) && npc_strays((uint) npc, zox_current_time) ? "strays for a while" : "nothing's up");
        case zox_behaviour_idle:
            return zox_has(npc, Stays) ? 0 : snprintf(text, size, "nothing's up");
        default:
            return 0;
    }
}

static int npc_says_to(ecs* world, entity npc, char* text, int size) {
    const byte behaviour = zox_getv(npc, Behaviour);
    const byte fights = behaviour == zox_behaviour_attack;
    const entity other = fights ? zox_get_link(world, npc, AttackerLink) : zox_get_link(world, npc, FollowTarget);
    if (fights || behaviour == zox_behaviour_follow) {
        char who[32];
        return zox_valid(other) && zox_has(other, Position3D) ? snprintf(text, size, "%s, %.0f m off", npc_says_who(world, other, who, sizeof(who)),
            npc_says_off(world, npc, zox_getv(other, Position3D))) : 0;
    }
    if (behaviour == zox_behaviour_idle) {
        return 0;
    }
    const PathWaypoints* way = zox_get(npc, PathWaypoints);
    if (behaviour != zox_behaviour_path || !way || !way->length) {
        return snprintf(text, size, "%.0f m ahead", npc_says_off(world, npc, zox_getv(npc, TargetPosition)));
    }
    float metres = npc_says_off(world, npc, way->value[0]);
    for (int i = 1; i < way->length; i++) {
        metres += float3_distance(way->value[i - 1], way->value[i]);
    }
    const int turns = way->length - 1;
    return turns ? snprintf(text, size, "%.0f m to go, %i turn%s", metres, turns, turns == 1 ? "" : "s") : snprintf(text, size, "%.0f m to go", metres);
}

// who's in its straight way as it looks (way_round_system), the first it comes to, 0 nobody
static entity npc_says_in_way(ecs* world, entity npc) {
    const float3 at = zox_getv(npc, Position3D), half = zox_getv(npc, Bounds3D), target = zox_getv(npc, TargetPosition);
    const float3 to = { target.x - at.x, 0, target.z - at.z };
    if (float3_length(to) < 0.01f) {
        return 0;
    }
    const float3 straight = float3_normalize(to);
    const WayLook look = { npc, at, (half.x + half.z) / 2, character3_top_speed(world, npc).y, way_look };
    float least = way_look;
    entity first = 0;
    zox_each_begin(Character);
        float frees = way_look;
        way_free_one(world, &look, e, &straight, 1, &frees);
        if (frees < least) {
            least = frees;
            first = e;
        }
    zox_each_end();
    return first;
}

static int npc_says_round(ecs* world, entity npc, char* text, int size) {
    const WayRound* round = zox_get(npc, WayRound);
    if (!round || !way_is_going(zox_getv(npc, Behaviour)) || (!round->turn && round->slowed < 1)) {
        return 0;
    }
    const entity other = npc_says_in_way(world, npc);
    char who[32];
    npc_says_who(world, other, who, sizeof(who));
    if (round->slowed >= 1 && !round->turn) {
        return snprintf(text, size, "waits for %s", other ? who : "the way to clear");
    }
    return snprintf(text, size, "%s%s%.0f %s", other ? who : "", other ? ", " : "", fabsf(round->turn) * 180 / (float) M_PI, round->turn > 0 ? "right" : "left");
}

static int npc_says_sees(ecs* world, entity npc, char* text, int size) {
    const entity seen = zox_has(npc, Target) ? zox_getv(npc, Target) : 0;
    char who[32];
    return zox_valid(seen) && zox_has(seen, Position3D) ? snprintf(text, size, "%s, %.0f m off", npc_says_who(world, seen, who, sizeof(who)),
        npc_says_off(world, npc, zox_getv(seen, Position3D))) : 0;
}

// the ground's heat to it (navi)
static int npc_says_on(ecs* world, entity npc, char* text, int size) {
    const entity terrain = zox_get_link(world, npc, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(npc, Bounds3D)) {
        return 0;
    }
    const byte heat = navi_heat_at(world, terrain, navi_feet(zox_getv(npc, Position3D), zox_getv(npc, Bounds3D), zox_getv(terrain, BlockScale)));
    return snprintf(text, size, "%s", heat == navi_unknown ? "ground not worked out" : heat == navi_none ? "nowhere to stand" :
        heat < navi_mild ? "cold ground" : heat < navi_warm ? "open ground" : heat < navi_hot ? "warm ground" : "a road or doorway");
}

static int npc_says_brain(ecs* world, entity npc, char* text, int size) {
    const entity brain = zox_get_link(world, npc, BrainLink);
    return zox_valid(brain) ? snprintf(text, size, "steers it, %u neurons", zox_get_children_count(world, brain)) : 0;
}

static void npc_says_ai(ecs* world) {
    npc_says_add(world, "who", npc_says_it);
    npc_says_add(world, "does", npc_says_does);
    npc_says_add(world, "why", npc_says_why);
    npc_says_add(world, "to", npc_says_to);
    npc_says_add(world, "round", npc_says_round);
    npc_says_add(world, "sees", npc_says_sees);
    npc_says_add(world, "on", npc_says_on);
    npc_says_add(world, "brain", npc_says_brain);
}
