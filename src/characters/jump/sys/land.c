// pushed off (Jump at 0), a jump lands on the first ground it's on, then its clock goes on till it's over
//  - before the forces: a push ends at 0 with its body still on the ground, till the physics move it
void jump_land_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(Grounded);
    zox_sys_out(Jump);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Grounded, grounded);
        zox_sys_o(Jump, jump);
        if (delta_time <= 0 || jump->value > 0 || is_jump_over(world, e, jump->value)) {
            continue;
        }
        if (!jump->value) {
            if (grounded->value != ground_state_grounded) {
                continue;
            }
            zox_add(e, Landed);
        }
        jump->value -= delta_time;
    }
    zox_sys_on_end();
} zoxd_system(jump_land_system);
