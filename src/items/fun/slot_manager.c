// what an empty slot was given since the last merge, NULL if nothing: the item has nothing on it till then, not its Quantity either
static SlotGiven* slot_given_waiting(ecs* world, entity slot) {
    if (!zox_has(slot, SlotGiven)) {
        return NULL;
    }
    SlotGiven* given = zox_getm(slot, SlotGiven);
    return zox_valid(given->value.item) && !zox_has(given->value.item, Quantity) ? given : NULL;
}

// puts an item in a slot manager (an inventory, an actionbar): stacked onto one holding it, else a new one in an
//  empty slot, 1 if it went in (picking things up, quest rewards); it was in pickups, quests reached up for it
//  - counts are written in place and a new item's slot says so (SlotGiven): many can be given in one frame
byte add_item_to_slot_manager(
    ecs* world,
    entity smanager,
    entity user,
    entity base_item,
    byte value)
{
    if (!zox_valid(smanager) ||
        !zox_valid(user) ||
        !zox_valid(base_item) ||
        !value)
    {
        return 0;
    }
    if (item_stacks(world, base_item)) {
        iter children = zox_children(world, smanager);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity slot = children.entities[i];
                if (!zox_has(slot, Slot)) {
                    continue;
                }
                const entity item = zox_get_link(world, slot, DataLink);
                SlotGiven* given = zox_valid(item) ? NULL : slot_given_waiting(world, slot);
                if (given && given->value.kind == base_item && given->value.count + value <= max_stack_quantity) {
                    zox_children_end(children);
                    given->value.count += value;
                    zox_setv(given->value.item, Quantity, given->value.count);
                    return 1;
                }
                if (!zox_valid(item) || !zox_has(item, Quantity) ||
                    zox_get_prefab(world, item) != base_item) {
                    continue;
                }
                const byte quantity = zox_getv(item, Quantity);
                if (quantity + value > max_stack_quantity) {
                    continue;
                }
                zox_children_end(children);
                zox_setm(item, Quantity, quantity + value);
                zox_add(item, QuantityDirty);
                zox_add(slot, DataDirty);
                return 1;
            }
        }
    } else if (value > 1) {
        zox_loge("Trying to stack an item [%s] that doesn't stack!", zox_getn(base_item));
        value = 1;
    }
    uint skip = 0;
    entity add_slot = zox_get_empty_slot(world, smanager);
    while (zox_valid(add_slot) && slot_given_waiting(world, add_slot)) {
        add_slot = zox_get_empty_slot_n(world, smanager, ++skip);
    }
    if (zox_valid(add_slot)) {
        entity new_item = spawn_item_pickedup(
            world,
            base_item,
            user,
            value);
        zox_set_link(world, add_slot, DataLink, new_item);
        zox_add(add_slot, DataDirty);
        if (zox_has(add_slot, SlotGiven)) {
            zox_setm(add_slot, SlotGiven, ((slot_given) { .item = new_item, .kind = base_item, .count = value }));
        }
        return 1;
    }
    return 0;
}

// the one way to give a character count of an item (picked up, a reward, /give): its actionbar (GivenFirst) first, then
//  its inventory; one that doesn't stack is given once. 1 if it went in, else the giver keeps it (a pickup, a drop)
byte give_item(ecs* world, entity character, entity item, byte count) {
    if (!zox_valid(character) || !zox_valid(item) || !count) {
        return 0;
    }
    const byte value = item_stacks(world, item) ? count : 1;
    return add_item_to_slot_manager(world, zox_get_child_by_id(world, character, zox_id(GivenFirst)), character, item, value) ||
        add_item_to_slot_manager(world, zox_get_child_by_id(world, character, zox_id(Inventory)), character, item, value);
}
