const int max_mouse_delta = 120;
const float begin_rotate_power = 0.46; // 0.62
#define camera_quaternion_speed 0.004f // 0.01f

void free_camera_rotate_system(iter* it) {
    zox_sys_on_begin();
    double rotate_power = begin_rotate_power * zox_delta_time * degreesToRadians * 32.0;
#ifdef zox_web
    rotate_power *= 10.0;
#endif
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZevicePointerDelta);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZevicePointerDelta, pixels);
        const int2 delta = pixels->value;
        const entity camera = zox_get_link(world, get_input_action_player(world, e), CameraLink);
        if (!zox_valid(camera) || !zox_has(camera, Roaming) || int_abs(delta.x) + int_abs(delta.y) >= max_mouse_delta) {
            continue;
        }
        Euler* euler = zox_getm(camera, Euler);
        euler->value = float3_add(euler->value, (float3) { delta.y * rotate_power, -delta.x * rotate_power, 0 });
    }
    zox_sys_on_end();
} zoxd_system(free_camera_rotate_system);
