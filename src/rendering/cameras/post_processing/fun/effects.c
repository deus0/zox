// an effect's setting on every camera there with the effect's values (a component of theirs): its tag on or off
static void cameras_set_effect(ecs* world, entity values, entity tag, byte enabled) {
    entity_array_d* cameras = zox_each_collect(world, values);
    for (size_t i = 0; i < cameras->size; i++) {
        if (enabled) {
            zox_add_id(cameras->data[i], tag);
        } else {
            zox_remove_id(cameras->data[i], tag);
        }
    }
    dispose_entity_array_d(cameras);
}
