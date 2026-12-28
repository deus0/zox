// a player has a character (their game loaded after its chunks, a respawn): their turrets are on its side
void turret_on_character(iter* it) {
    zox_sys_world();
    entity_array_d* turrets = zox_each_collect(world, zox_id(Turret));
    for (size_t i = 0; i < turrets->size; i++) {
        turret_side(world, turrets->data[i], turret_data_of(world, turrets->data[i]).placer);
    }
    dispose_entity_array_d(turrets);
}
