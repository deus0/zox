// what a 2D character does as the flow it plays, and how fast it goes for its strides (animations/com/flow.c)
//  - a word a kind of doing, as its graph's file calls its flows
typedef enum { character2_idle, character2_walk, character2_air } character2_doing;
static const char* const character2_flows[] = { "idle", "walk", "air" };
#define character2_still 0.25f      // its own widths a second: under it, it stands

void character2_flow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Velocity2D);
    zox_sys_in(Scale1);
    zox_sys_in(Grounded);
    zox_sys_is(Gravity2D);
    zox_sys_out(FlowSpeed);
    zox_sys_out(Character2Doing);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Velocity2D, velocity);
        zox_sys_i(Scale1, scale);
        zox_sys_o(FlowSpeed, speed);
        zox_sys_o(Character2Doing, doing);
        const float2 v = velocity->value;
        speed->value = (is_Gravity2D ? float_abs(v.x) : sqrtf(v.x * v.x + v.y * v.y)) / float_max(scale->value, 0.01f);
        const byte now = is_Gravity2D && Grounded_ && !Grounded_[i].value ? character2_air :
            speed->value > character2_still ? character2_walk : character2_idle;
        if (now != doing->value) {
            doing->value = now;
            play_flow(world, e, character2_flows[now]);
        }
    }
    zox_sys_on_end();
} zoxd_system(character2_flow_system);
