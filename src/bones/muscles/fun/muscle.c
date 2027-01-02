// A joint's muscle: it turns its bone towards what's wanted of it, no harder than it can
//  - as strong as what it carries is heavy: muscle_strength times what holds its limb straight out against its weight. A
//    small limb is quick and a big one slow by that alone, nothing's tuned for a body
//  - it closes on its turn fast and slows in time to stop on it, going on with it as it moves: the same at any frame rate
//  - what pulls it off (a weight in the hand) holds it off by as much of muscle_give as it takes of its strength
//  - limp it has none: its weight swings it, its joint drags
#define muscle_strength 8.0f        // times its limb's own weight held out
#define muscle_give 0.05f           // radians all its strength holds off
#define muscle_wakes 0.8f            // seconds from limp to all their strength
#define muscle_plain 150.0f         // radians a second squared, a bone that weighs nothing (a fixture's)
#define muscle_quickest 1200.0f     // and at most: fingers weigh next to nothing
#define muscle_fastest 25.0f         // radians a second, no muscle turns a joint faster
#define limp_drag 7.0f              // of its spin, a second
#define trail_fall 0.06f            // seconds of its gravity a tentacle's falls at, in the air: what it weighs against its drag
#define hang_fall 0.25f             // and cloth that hangs, heavier
#define trail_pull 0.5f             // of its gap a second its weak muscles close
#define trail_fastest 4.0f          // metres a second it feels itself carried
#define trail_step 0.02f            // seconds, a longer frame is more of them

// radians a second squared it can turn its limb by, with a weight in its hand
static float muscle_quick(const joint_load* load, float held, float held_off, float gravity) {
    const float inertia = load->inertia + held * held_off * held_off;
    // how far out its weight is: its spread about its joint, not its middle's (a hand's own can be on its wrist)
    const float strength = sqrtf(load->mass * load->inertia) * fmaxf(gravity, 1) * muscle_strength;
    return inertia > 1e-9f && strength > 1e-9f ? fminf(strength / inertia, muscle_quickest) : muscle_plain;
}

// how fast its pose goes, as fast as it went the frame before too: a pose that jumped isn't going anywhere
static float3 muscle_goes(joint_drive* drive, float4 pose, float dt) {
    const byte known = drive->pose.x || drive->pose.y || drive->pose.z || drive->pose.w;
    const float3 goes = known ? float3_scale(physics3_rotation_turn(quaternion_rotate(quaternion_inverse(drive->pose), pose)), 1 / dt) : float3_zero;
    const float3 went = drive->speed;
    drive->pose = pose;
    drive->speed = goes;
    return float3_dot(goes, went) <= 0 ? float3_zero : float3_length(went) < float3_length(goes) ? went : goes;
}

// its spin by the end of this frame, its own axes: gap what's left to turn, goes its pose's own speed, pulled what
//  pulls it (radians a second squared), fastest the most it turns
static float3 muscle_spin(float3 spin, float3 gap, float3 goes, float3 pulled, float quick, float fastest, float dt) {
    const float rate = sqrtf(quick / muscle_give);
    // what its pose turned this frame goes by its speed: closed on as well, it ran a frame ahead of it
    gap = float3_add(float3_sub(gap, float3_scale(goes, dt)), float3_scale(pulled, muscle_give / quick));
    const float left = float3_length(gap);
    float3 wanted = goes;
    if (left > 1e-6f) {
        const float half = quick * dt * 0.5f;
        const float closes = fminf(left * (1 - expf(-rate * dt)) / dt, sqrtf(half * half + 2 * quick * left) - half);
        wanted = float3_add(goes, float3_scale(gap, closes / left));
    }
    const float fast = float3_length(wanted);
    wanted = fast > fastest ? float3_scale(wanted, fastest / fast) : wanted;
    const float3 change = float3_sub(wanted, spin);
    const float much = float3_length(change), most = quick * dt;
    return float3_add(spin, much > most ? float3_scale(change, most / much) : change);
}

// a limp one's: its limb's weight about its joint (its rotation the world's), down against up
static float3 limp_spin(float3 spin, const joint_load* load, float4 rotation, float3 up, float gravity, float dt) {
    if (load->inertia > 1e-9f) {
        const float3 lever = float4_rotate_float3(rotation, load->centre);
        const float3 pull = float3_scale(float3_cross(lever, up), -gravity * load->mass / load->inertia);
        spin = float3_add(spin, float3_scale(float4_rotate_float3(quaternion_inverse(rotation), pull), dt));
    }
    return float3_scale(spin, expf(-limp_drag * dt));
}

// a tentacle's bone after a frame, the world's: light and thin, the air stops it as soon as nothing moves it, so it goes as
//  fast as it's driven and no spin's kept. Its weight sinks it (falls, slowly), being carried leaves it behind (carried,
//  metres a second), its muscles pull it a little to its pose
static float4 trail_turned(float4 rotation, float4 pose, const joint_load* load, float3 falls, float3 carried, float dt) {
    const float each = load->inertia > 1e-9f ? load->mass / load->inertia : 0, fast = float3_length(carried);
    const float3 blown = float3_sub(falls, float3_scale(carried, fast > trail_fastest ? trail_fastest / fast : 1));
    const int steps = 1 + (int) (dt / trail_step);
    for (int i = 0; i < steps; i++) {
        const float3 lever = float4_rotate_float3(rotation, load->centre);
        const float3 gap = physics3_rotation_turn(quaternion_rotate(pose, quaternion_inverse(rotation)));
        const float3 turn = float3_scale(float3_add(float3_scale(float3_cross(lever, blown), each), float3_scale(gap, trail_pull)), dt / steps);
        const float much = float3_length(turn);
        if (much > 1e-7f) {
            rotation = quaternion_normalize2(quaternion_rotate(quaternion_from_axis_angle(float3_scale(turn, 1 / much), much), rotation));
        }
    }
    return rotation;
}
