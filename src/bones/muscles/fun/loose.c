// A limb loose on its joint: carried off, stopped, turned or dropped, it's left behind, comes back past where it's held and settles
//  - on top of its pose, before its joint's limits, its muscle and what it touches: whatever asks for its pose has it still
//  - felt at each joint (a shoulder, an elbow, a wrist, the neck) by how its place and what it's on changed speed, so a hand
//    goes on after its arm
//  - held by its own weight (limb_loose_hold): how fast it swings is its length's and mass', a short one quick, a long one slow, one with
//    something heavy in its hand slower. Nothing's tuned for a body
//  - in steps short enough that any frame rate swings the same
#define loose_fastest 40.0f     // metres a second its place changes at, more it was put there
#define loose_steps 240.0f      // a second

// moment what it weighs by how far out (kg metres, the world's), held in its hand too
static float4 muscle_loose(joint_drive* drive, float3 moment, float inertia, float4 parent, float3 went, float3 turned, float share, float gravity, float dt) {
    const byte known = (drive->pose.x || drive->pose.y || drive->pose.z || drive->pose.w) &&
        float3_length(float3_sub(went, drive->went)) < loose_fastest;
    const float much = float3_length(moment);
    if (share <= 0 || inertia < 1e-9f || much < 1e-9f || !known) {
        drive->loose = drive->loose_speed = float3_zero;
    } else {
        const float3 left = float3_scale(float3_sub(drive->went, went), share);
        float3 kick = float3_scale(float3_cross(moment, left), 1 / inertia);
        const float3 along = float3_scale(moment, 1 / much);
        float3 spun = float3_scale(float3_sub(drive->turned, turned), share);
        spun = float3_sub(spun, float3_scale(along, float3_dot(spun, along)));     // (a twist about itself, it has nothing out there to feel it)
        kick = float4_rotate_float3(quaternion_inverse(parent), float3_add(kick, spun));
        drive->loose_speed = float3_add(drive->loose_speed, kick);
        const float pull = limb_loose_hold * fmaxf(gravity, 1) * much / inertia, drag = 2 * limb_loose_damp * sqrtf(pull);
        const int steps = int_max(1, (int) ceilf(dt * loose_steps));
        const float step = dt / steps;
        for (int i = 0; i < steps; i++) {
            const float3 back = float3_add(float3_scale(drive->loose, -pull), float3_scale(drive->loose_speed, -drag));
            drive->loose_speed = float3_add(drive->loose_speed, float3_scale(back, step));
            drive->loose = float3_add(drive->loose, float3_scale(drive->loose_speed, step));
        }
    }
    drive->went = went;
    drive->turned = turned;
    const float off = float3_length(drive->loose);
    // (the further off the less more it goes, never past its most)
    return off > 1e-5f ? quaternion_from_axis_angle(float3_scale(drive->loose, 1 / off), limb_loose_most * tanhf(off / limb_loose_most)) : quaternion_identity;
}
