// tst: npc_look_around, where an npc's head turns with nothing to look at (sys/glance.c)
//  - over ten minutes: both sides and ahead, never past its reach, no jumps; two npcs not the same
//  - run: bash bsh/tst.sh npc_look_around
static void zox_tst_look_around_check(ecs* world) {
    (void) world;
    float left = 0, right = 0, jump = 0, high = 0;
    int ahead = 0, same = 0;
    const int frames = 36000;
    float2 last = npc_look_around(77, 0);
    for (int i = 1; i <= frames; i++) {
        const float2 now = npc_look_around(77, i / 60.0), other = npc_look_around(78, i / 60.0);
        left = float_min(left, now.x);
        right = float_max(right, now.x);
        high = float_max(high, float_abs(now.y));
        jump = float_max(jump, float_abs(now.x - last.x));
        ahead += now.x == 0 && now.y == 0;
        same += now.x != 0 && now.x == other.x;
        last = now;
    }
    zox_tst_check(left < -0.8f * look_around_yaw && right > 0.8f * look_around_yaw, "it looks [%.2f] to [%.2f]", left, right);
    zox_tst_check(left >= -look_around_yaw && right <= look_around_yaw && high <= look_around_pitch, "past its reach [%.2f %.2f %.2f]", left, right, high);
    zox_tst_check(jump < 0.1f, "its head jumps [%.2f] in a frame", jump);
    zox_tst_check(ahead > frames / 5 && ahead < frames / 2, "ahead [%i] frames of [%i]", ahead, frames);
    zox_tst_check(!same, "two look the same way in [%i] frames", same);
}
