// a loose body with no terrain: its box out of the solid ones (SolidBox) and stopped there, a level made of them
//  - one on a terrain is its terrain's (terrains/*/collisions)
//  - a few at once (a floor and two walls), the deepest first; what it lies on holds it by dry friction
#define loose_box_passes 6

// the deepest it's in: 0 when it's in none
static byte loose_box_deepest(const collider_boxes3* boxes, const obb* box, int* in, float3* normal, float* depth) {
    const float reach = float3_length(box->half);
    *depth = 0;
    for (int i = 0; i < boxes->count; i++) {
        const obb* other = &boxes->boxes[i];
        const float3 off = float3_sub(box->centre, other->centre);
        float3 out;
        float deep;
        if (fabsf(float3_dot(off, other->axes[0])) > other->half.x + reach || fabsf(float3_dot(off, other->axes[1])) > other->half.y + reach ||
            fabsf(float3_dot(off, other->axes[2])) > other->half.z + reach || !obb_contact(box, other, &out, &deep) || deep <= *depth) {
            continue;
        }
        *in = i;
        *normal = out;
        *depth = deep;
    }
    return *depth > 0;
}

// what gravity slides it by in a frame, its grip holds (as terrains/poly/collisions/sys/box.c)
static void loose_box_grip(const float3 came, const float3 normal, const float gravity, const float dt, float3* position, float3* velocity) {
    const float pressed = fmaxf(0, float3_dot(float3_sub(*velocity, came), normal));
    const float3 slides = physics3_flatten(*velocity, normal);
    if (float3_length(slides) <= loose_ground_grip * fminf(pressed, gravity * dt)) {
        *velocity = float3_sub(*velocity, slides);
        *position = float3_sub(*position, float3_scale(slides, dt * 0.5f));     // it came that way from rest
    }
}

void loose_box_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Bounds3D);
    zox_sys_in(Rotation3D);
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Omega3D);
    zox_sys_out(Grounded);
    zox_sys_out(GroundNormal);
    const float dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    collider_boxes3 all = collider_boxes3_gather(world);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_valid(zox_get_link(world, e, TerrainLink))) {
            continue;
        }
        zox_sys_i(Bounds3D, half);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Omega3D, omega);
        zox_sys_o(Grounded, grounded);
        zox_sys_o(GroundNormal, ground);
        const float3 gravity = zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero;
        const float3 up = physics3_up(gravity);
        const byte holed = zox_has(e, ColliderHole);
        collider_boxes3 open = holed ? collider_boxes3_open(&all, &zox_get(e, ColliderHole)->value) : all;
        obb box = obb_new(position->value, rotation->value, half->value);
        byte lies = 0;
        for (byte pass = 0; pass < loose_box_passes; pass++) {
            int in;
            float3 normal, points[8];
            float depth, depths[8];
            if (!loose_box_deepest(&open, &box, &in, &normal, &depth)) {
                break;
            }
            int count = obb_touching(&box, &open.boxes[in], normal, physics3_patch * 0.5f + depth, points, depths);
            for (int k = 0; k < count; k++) {
                points[k] = physics3_world_to_body(rotation->value, float3_sub(points[k], box.centre));
            }
            if (!count) {
                points[count++] = physics3_world_to_body(rotation->value, float3_scale(normal, -obb_reach(&box, normal)));
            }
            const float3 came = velocity->value;
            physics3_impulses(rotation->value, half->value, points, count, normal, 0, 1, &velocity->value, &omega->value);
            position->value = float3_add(position->value, float3_scale(normal, depth));
            if (float3_dot(normal, up) > 0.7f) {
                lies = 1;
                ground->value = normal;
                loose_box_grip(came, normal, float3_length(gravity), dt, &position->value, &velocity->value);
            }
            box.centre = position->value;
        }
        grounded->value = lies ? ground_state_grounded : ground_state_air;
        if (holed) {
            collider_boxes3_dispose(&open);
        }
    }
    collider_boxes3_dispose(&all);
    zox_sys_on_end();
} zoxd_system(loose_box_collision_system);
