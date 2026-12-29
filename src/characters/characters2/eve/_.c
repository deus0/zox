// a frame's turn to be shown: it's what the character is drawn with
static void character2_frame_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_link(world, e, MeshTextureLink, zox_get_link(world, e, FlowFrameLink));
    }
}

static void zox_events_characters2(ecs* world) {
    zox_on_add(character2_frame_event, [none] (animations.FlowFrameLink, *), [none] characters2.Character2D);
}
