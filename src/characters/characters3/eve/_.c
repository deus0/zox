// Placed lasts until the merge its observers run at
void character_placed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], Placed);
    }
}

// a character moved enough to save: its journal hears of it here at the merge, the one place its pending list is written
void character_save_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        save_member_changed(world, e, zox_id(Position3D));
        save_member_changed(world, e, zox_id(Rotation3D));
        zox_remove(e, PlaceMoved);
    }
}

void zox_events_characters3(ecs* world) {
    zox_on_add(character_placed_event, [none] characters3.Placed);
    zox_on_add(character_save_event, [none] characters3.PlaceMoved, [none] saves.SaveJournal);
}
