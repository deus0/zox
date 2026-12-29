// what a 2D character does as the flow it plays, and how fast it goes for its strides (animations/com/flow.c)
//  - a word a kind of doing, as its graph's file calls its flows
//  - in the air its turn is how fast it rises or falls: from its start, leaping up, by its middle, the top, to its end, falling. Down
//    a step it goes on walking
//  - on the ground a turn round and a landing are flows played once (FlowOnce) if its graph has them, then it goes on
typedef enum { character2_idle, character2_walk, character2_air, character2_turn, character2_land } character2_doing;
static const char* const character2_flows[] = { "idle", "walk", "air", "turn", "land" };
#define character2_still 0.25f      // its own widths a second: under it, it stands
#define character2_leap 1.6f        // its own widths up, a leap's: as fast as it starts is a turn's start
#define character2_step 0.9f        // it falls so far before it's in the air

// what it does on the ground: once round or down, till that's played
static byte character2_grounded_doing(ecs* world, entity e, byte doing, byte turned, float turn, float speed) {
    const byte once = turned ? character2_turn : doing == character2_air ? character2_land : 0;
    const entity group = once ? zox_get_link(world, e, FlowGroupLink) : 0;
    if (group && find_flow(world, group, character2_flows[once])) {
        return once;
    }
    return (doing == character2_turn || doing == character2_land) && turn < 1 ? doing : speed > character2_still ? character2_walk : character2_idle;
}

void character2_flow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Velocity2D);
    zox_sys_in(Scale1);
    zox_sys_in(FlipX);
    zox_sys_in(PictureFlip);
    zox_sys_in(Grounded);
    zox_sys_in(Gravity2D);
    zox_sys_out(FlowSpeed);
    zox_sys_out(FlowTurn);
    zox_sys_out(Character2Doing);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Velocity2D, velocity);
        zox_sys_i(Scale1, scale);
        zox_sys_i(FlipX, flip);
        zox_sys_i(PictureFlip, shown);
        zox_sys_o(FlowSpeed, speed);
        zox_sys_o(FlowTurn, turn);
        zox_sys_o(Character2Doing, doing);
        const float2 v = velocity->value;
        const float gravity = Gravity2D_ ? float_abs(Gravity2D_[i].value.y) : 0, wide = float_max(scale->value, 0.01f);
        speed->value = (gravity ? float_abs(v.x) : sqrtf(v.x * v.x + v.y * v.y)) / wide;
        const byte falls = gravity && Grounded_ && !Grounded_[i].value &&
            (doing->value == character2_air || v.y > 0 || v.y < -sqrtf(2 * gravity * character2_step * wide));
        const byte turned = shown->value != flip->value;
        if (turned) {
            zox_setv(e, PictureFlip, flip->value);     // with its new flow's first frame, not before it
        }
        const byte now = falls ? character2_air : character2_grounded_doing(world, e, doing->value, turned, turn->value, speed->value);
        if (falls) {
            turn->value = clampf(0.5f - 0.5f * v.y / sqrtf(2 * gravity * character2_leap * wide), 0, 0.999f);
        } else if (turned && now == doing->value && now == character2_turn) {
            turn->value = 0;        // round again before it was round
        }
        if (now != doing->value) {
            doing->value = now;
            play_flow_from(world, e, character2_flows[now], falls ? turn->value : 0);
        }
    }
    zox_sys_on_end();
} zoxd_system(character2_flow_system);
