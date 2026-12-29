// each player on through its flow, by its turns a second or by how far it went, and the frame it's at shown
void flow_step_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FlowSpeed);
    zox_sys_in(FlowStride);
    zox_sys_in(Rate);
    zox_sys_in(AnimationLinks);
    zox_sys_out(FlowTurn);
    zox_sys_is(FlowOnce);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FlowSpeed, speed);
        zox_sys_i(FlowStride, stride);
        zox_sys_i(Rate, rate);
        zox_sys_i(AnimationLinks, frames);
        zox_sys_o(FlowTurn, turn);
        if (!frames->length) {
            continue;
        }
        turn->value += delta_time * (stride->value > 0 ? speed->value / stride->value : rate->value);
        turn->value = is_FlowOnce ? float_min(1, turn->value) : turn->value - floorf(turn->value);
        const entity frame = flow_frame(frames, turn->value);
        if (frame != zox_get_link(world, e, FlowFrameLink)) {
            zox_link(world, e, FlowFrameLink, frame);
        }
    }
    zox_sys_on_end();
} zoxd_system(flow_step_system);
