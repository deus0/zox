// tst: float_height, one that floats (characters/floats) alone over flat ground, answered for its probe here
//  - at 10, 30 and 60 frames a second it holds its height, by its beats never still and never far off it, the same at each
//  - shoved, it's knocked off and is back at its height
//  - run: bash bsh/tst.sh float_height
#define zox_tst_float_height 1.2f
#define zox_tst_float_settles 12.0f     // seconds
#define zox_tst_float_seconds 26.0f     // ten beats
#define zox_tst_float_shove ((float3) { 2.5f, -2, 0 })

static entity zox_tst_float_spawn(ecs* world) {
    const entity e = zox_new();
    zox_setv(e, Position3D, ((float3) { 0, zox_tst_float_height * 0.5f, 0 }));
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Gravity3D, zox_default_gravity);
    zox_setv(e, Seed, 7);
    zox_setv(e, Grounded, 0);
    zox_add(e, Frictioned);
    float_begin(world, e, zox_tst_float_height);
    return e;
}

// a frame of it, the ground at 0: its height
static float zox_tst_float_run(ecs* world, entity e, double dt) {
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    zox_run(world, zox_id(float_system));
    surface_probe* probe = &zox_getm(e, SurfaceProbe)->value;
    if (probe->from.y > 0 && probe->to.y < 0) {
        surface_probe_found(probe, 0, (float3) { probe->from.x, 0, probe->from.z }, float3_up);
    }
    zox_run(world, zox_id(gravity3_system));
    zox_run(world, zox_id(friction3_system));
    zox_delta_time = delta;
    return zox_getv(e, Position3D).y;
}

void zox_tst_float_height_check(ecs* world) {
    const int rates[] = { 10, 30, 60 };
    float means[3];
    for (byte r = 0; r < 3; r++) {
        const double dt = 1.0 / rates[r];
        const entity e = zox_tst_float_spawn(world);
        for (int f = 0; f < zox_tst_float_settles * rates[r]; f++) {
            zox_tst_float_run(world, e, dt);
        }
        float least = 1000, most = -1000, sum = 0;
        const int frames = zox_tst_float_seconds * rates[r];
        for (int f = 0; f < frames; f++) {
            const float y = zox_tst_float_run(world, e, dt);
            least = fminf(least, y);
            most = fmaxf(most, y);
            sum += y / frames;
        }
        means[r] = sum;
        zox_log("[float_height] at [%i] a second its height [%.3f], from [%.3f] to [%.3f]", rates[r], sum, least, most);
        zox_tst_check(fabsf(sum - zox_tst_float_height) < 0.08f, "at [%i] a second it floats at [%.2f]", rates[r], sum);
        zox_tst_check(most - least > 0.04f && most - least < 0.5f, "at [%i] a second it moves [%.2f] up and down", rates[r], most - least);
        const float3 before = zox_getv(e, Position3D);
        const double delta = zox_delta_time;
        zox_delta_time = dt;
        physics3_kick(world, e, zox_tst_float_shove);
        zox_delta_time = delta;
        float knocked = 0;
        for (int f = 0; f < 8 * rates[r]; f++) {
            knocked = fmaxf(knocked, before.y - zox_tst_float_run(world, e, dt));
        }
        const float3 after = zox_getv(e, Position3D);
        zox_log("[float_height] shoved it went [%.2f] down, [%.2f] off, and is at [%.2f]", knocked, after.x - before.x, after.y);
        zox_tst_check(knocked > 0.3f && after.x - before.x > 1, "shoved at [%i] a second it only went [%.2f] down", rates[r], knocked);
        zox_tst_check(fabsf(after.y - zox_tst_float_height) < 0.3f, "shoved at [%i] a second it stays at [%.2f]", rates[r], after.y);
        zox_delete(e);
    }
    zox_tst_check(fabsf(means[0] - means[2]) < 0.05f, "it floats at [%.2f] at 10 a second and [%.2f] at 60", means[0], means[2]);
}
