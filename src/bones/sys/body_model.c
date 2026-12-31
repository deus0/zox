// a model that's built: its skeleton's bones made where its lines are, each line's things put on its bone
void body_model_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LocalPosition3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LocalPosition3D, local);
        body_bone_place bones[body_model_bones];
        entity pieces[body_model_bones];
        const entity skeleton = zox_get_parent(world, e), character = zox_get_parent(world, skeleton), eyes = zox_get_link(world, e, BodyEyesLink);
        const int count = body_model_read(world, e, bones, pieces);
        body_bones_make(world, character, skeleton, bones, count, -2 * local->value.y);
        for (int j = 0; j < count; j++) {
            body_model_wear(world, &bones[j], pieces[j], eyes);
        }
        zox_remove(e, BodyOfModel);
        zox_remove(e, Build);           // its things are its bones' now, not to be built again
        zox_remove(e, BuilderDone);
        zox_logv("[body] [%s] has [%i] bones", zox_get(e, ZoxName)->value, count);
    }
    zox_sys_on_end();
} zoxd_system(body_model_system);
