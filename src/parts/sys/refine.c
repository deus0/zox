// Character Res changed while there are bodies: parts and gear are made again at it by their graphs on the same entities
//  (models' model_refine), and each body is combined again
//  - lower too: read coarser, a finer model came out fat, bones showing in its skin
//  - their models are made again as the setting changes (eve/character_res.c), here each body waits for its own
//  - a body's old mesh draws till its new one's ready and its bones keep their pose, as when it puts a hat on

void body_again_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BodyAgain);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(BodyAgain, again);
        zox_sys_o(BodyDirty, dirty);
        const entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        if (zox_valid(chest_slot) && (body_parts_generating(world, chest_slot) || again->value-- > 0)) {
            continue;
        }
        zox_remove(e, BodyAgain);
        if (zox_valid(chest_slot)) {
            dirty->value = zox_generate_body_start;
        }
    }
    zox_sys_on_end();
} zoxd_system(body_again_system);
