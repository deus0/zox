// a frame's turn to be shown: it's what a 2D picture (a character's, a pickup's) is drawn with
static void picture2_frame_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_link(world, e, MeshTextureLink, zox_get_link(world, e, FlowFrameLink));
    }
}

static void zox_events_characters2(ecs* world) {
    zox_on_add(picture2_frame_event, [none] (animations.FlowFrameLink, *), [none] rendering2.FlipX);
}
