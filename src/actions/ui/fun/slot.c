// a character's actionbar slot by its place, 0 if it has none
entity get_actionbar_slot(ecs* world, entity character, byte index) {
    const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    if (!zox_valid(actionbar)) {
        return 0;
    }
    iter it = zox_children(world, actionbar);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity slot = it.entities[i];
            if (zox_has(slot, Slot) && zox_getv(slot, ChildIndex) == index) {
                zox_children_end(it);
                return slot;
            }
        }
    }
    return 0;
}

// the actionbar slot a character has picked, 0 if it has none
entity get_picked_slot(ecs* world, entity character) {
    return zox_has(character, ActionIndex) ? get_actionbar_slot(world, character, zox_getv(character, ActionIndex)) : 0;
}
