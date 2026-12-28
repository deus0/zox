// A chest opened: its contents (made and its loot rolled the first time), its window beside the inventory, its lid
//  swung open; shut again from its window (Escape, its window closed, walking off, dying)
#define chest_slots_count 16
const char* chest_window_header = "Chest";

// the group its loot is of: its own (its dungeon's), else its block kind's; 0 none, it's empty
static inline entity chest_loot_group(ecs* world, entity vox, entity kind) {
    const entity own = zox_valid(vox) ? zox_get_link(world, vox, LootLink) : 0;
    return own ? own : zox_get_link(world, kind, LootLink);
}

// a group's loot made its contents', in its slots (chest_slots_count)
static inline void chest_fill(ecs* world, entity contents, const entity* slots, entity group, uint seed) {
    LootItem_array_d* loot = loot_roll(world, group, seed);
    if (loot->size > chest_slots_count) {
        zox_logw("loot group [%s] gave [%i] things, a chest holds [%i]", zox_getn(group), (int) loot->size, chest_slots_count);
    }
    for (size_t i = 0; i < loot->size && i < chest_slots_count; i++) {
        const entity item = spawn_user_item(world, contents, loot->data[i].item);
        zox_setv(item, Quantity, loot->data[i].quantity);
        zox_set_link(world, slots[i], DataLink, item);
    }
    dispose_LootItem_array_d(loot);
}

// a chest's contents in its chunk at its block, 0 if it was never opened (or its chunk reloaded)
static inline entity chest_contents_at(ecs* world, entity chunk, byte3 local) {
    iter it = zox_children(world, chunk);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, ChestContents) && byte3_equals(zox_getv(e, VoxelLocalPosition), local)) {
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}

// its contents made: an entity in its chunk (gone with it) holding its slots; its loot rolled into them unless it
//  was looted before (its block's active bit, saved with its chunk), then it's marked looted
static inline entity chest_contents_make(ecs* world, entity terrain, entity realm, entity chunk, byte3 local, int3 block, entity group) {
    const entity e = zox_new();
    zox_add(e, ChestContents);
    zox_set(e, VoxelLocalPosition, { local });
    zox_set_parent_non_fragment(world, e, chunk);
    // spawn_slots' own, kept: deferred (opened from a system), its children aren't found till next frame
    const entity slots = zox_new();
    zox_add(slots, SlotManager);
    zox_set_parent_non_fragment(world, slots, e);
    entity slot_list[chest_slots_count];
    for (byte i = 0; i < chest_slots_count; i++) {
        slot_list[i] = spawn_slot_non_fragment(world, slots, i);
    }
    zox_set_link(world, e, ChestSlotsLink, slots);
    if (!terrain_active_at(world, terrain, block)) {
        if (group) {
            chest_fill(world, e, slot_list, group, position_seed(zox_has(realm, Seed) ? zox_getv(realm, Seed) : 0, block));
        }
        block_toggle(world, terrain, realm, block);     // looted: its active bit on, saved with its chunk
    }
    return e;
}

// puts a character to opening the chest at block (from a worker too: deferred), chest_use_system does the rest
void chest_use(ecs* world, entity character, int3 block) {
    zox_set(character, ChestUseBlock, { block });
    zox_add(character, ChestUse);
}

// its window: its contents' slots in a grid, at the screen's left; the inventory's in the middle
static inline entity spawn_chest_window(ecs* world, entity player, entity contents) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    const entity e = spawn_datagrid_slots(world, prefab_window, prefab_frame, prefab_icon, prefab_label2, 5 * ui_scale,
        canvas, character, zox_get_link(world, contents, ChestSlotsLink), byte2_single(4), chest_window_header,
        default_fill_color_frame_item, default_fill_color_frame_item, (float2) { 0, 0.5f }, (int2) { 8 * ui_scale, 0 },
        zox_id(ItemFrame), 0, 0, (ClickEvent) { data_ui_item_event });
    zox_add(e, ChestWindow);
    zox_set_link(world, e, ChestContentsLink, contents);
    zox_set_link(world, e, PlayerLink, player);
    return e;
}

// a chest opened (ChestUse) by a player's character: its contents, its window and the inventory's, its lid swung
//  open; its player's mouse let go, its controls off (zox_player_state_looting)
//  - its contents made, its window waits a frame: its slots and their loot are deferred till then
static inline void chest_use_open(ecs* world, entity e) {
    const entity player = zox_get_link(world, e, PlayerLink);
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(player) || !zox_valid(terrain) || zox_valid(zox_get_link(world, player, ChestWindowLink))) {
        zox_remove(e, ChestUse);
        return;
    }
    const entity realm = zox_get_parent(world, terrain);
    const int3 block = zox_getv(e, ChestUseBlock);
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    const entity kind = zox_valid(chunk) ? realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, block)) : 0;
    if (!zox_valid(kind) || !zox_has(kind, BlockChest)) {
        zox_remove(e, ChestUse);
        return;
    }
    const entity vox = terrain_vode_at(world, terrain, block);
    if (zox_valid(vox) && zox_has(vox, Generating)) {
        return;     // its loot's group is being found (dungeons)
    }
    const entity contents = chest_contents_at(world, chunk, local);
    if (!contents) {
        chest_contents_make(world, terrain, realm, chunk, local, block, chest_loot_group(world, vox, kind));
        return;     // opened next frame
    }
    zox_remove(e, ChestUse);
    const entity window = spawn_chest_window(world, player, contents);
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity inventory = zox_get_child_by_id(world, canvas, zox_id(MenuItems));
    entity opened = 0;
    if (!zox_valid(inventory) || zox_has(inventory, UIClosing)) {
        opened = spawn_menu_inventory(world, player);
    }
    zox_set_link(world, window, ChestOpenedInventory, opened);
    if (zox_valid(vox) && zox_has(vox, ChestOpen)) {
        zox_setv(vox, ChestOpen, 1);
        spawn_sound_effect_at(world, sound_effect_door_open, zox_getv(vox, ChestRestPosition));
    }
    zox_set_link(world, window, ChestVoxLink, vox);
    zox_set(window, ChestUseBlock, { block });
    zox_set_link(world, player, ChestWindowLink, window);
    block_window_begins(world, player, e);
}

// a chest's item becomes its character's: saved with it (its ID: a slot linking one without failed every save after)
static inline void chest_item_taken(ecs* world, entity item, entity character) {
    zox_set_parent_non_fragment(world, item, character);
    save_identify_child(world, item, character);
}

// items in a player's slots that are its chest's (its contents' children) become its character's, items in its
//  chest's slots its contents': a transfer moves a slot's link, not its owner (a taken item went with the chunk)
//  - its slot managers are Dirty: what they hold is counted again (quests)
static inline void chest_items_owned(ecs* world, entity character, entity contents) {
    const entity chest_slots = zox_get_link(world, contents, ChestSlotsLink);
    entity slots[zox_children_capacity];
    uint count = zox_valid(chest_slots) ? zox_get_children_by_id(world, chest_slots, slots, zox_children_capacity, zox_id(Slot)) : 0;
    for (uint i = 0; i < count; i++) {
        const entity item = zox_get_link(world, slots[i], DataLink);
        if (zox_valid(item) && zox_get_parent(world, item) == character) {
            zox_set_parent_non_fragment(world, item, contents);
        }
    }
    entity managers[zox_children_capacity];
    const uint managers_count = zox_get_children(world, character, managers, zox_children_capacity);
    for (uint m = 0; m < managers_count; m++) {
        count = zox_get_children_by_id(world, managers[m], slots, zox_children_capacity, zox_id(Slot));
        for (uint i = 0; i < count; i++) {
            const entity item = zox_get_link(world, slots[i], DataLink);
            if (zox_valid(item) && zox_get_parent(world, item) == contents) {
                chest_item_taken(world, item, character);
            }
        }
        if (count) {
            zox_add(managers[m], Dirty);
        }
    }
}

// shuts a player's open chest: its windows popped out, its lid swung shut, its items owned, its controls back
void chest_close(ecs* world, entity player) {
    const entity window = zox_get_link(world, player, ChestWindowLink);
    zox_set_link(world, player, ChestWindowLink, 0);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(window)) {
        const entity contents = zox_get_link(world, window, ChestContentsLink);
        // an item still held by its mouse: its character's
        const entity mouse = get_player_data_mouse(world, player);
        const entity held = zox_valid(mouse) ? zox_get_link(world, mouse, DataLink) : 0;
        if (zox_valid(held) && zox_valid(contents) && zox_get_parent(world, held) == contents && zox_valid(character)) {
            chest_item_taken(world, held, character);
        }
        if (zox_valid(character) && zox_valid(contents)) {
            chest_items_owned(world, character, contents);
        }
        const entity vox = zox_get_link(world, window, ChestVoxLink);
        if (zox_valid(vox) && zox_has(vox, ChestOpen)) {
            zox_setv(vox, ChestOpen, 0);
            spawn_sound_effect_at(world, sound_effect_door_close, zox_getv(vox, ChestRestPosition));
        }
        const entity opened = zox_get_link(world, window, ChestOpenedInventory);
        if (zox_valid(opened) && !zox_has(opened, UIClosing)) {
            ui_pop_out(world, opened);
        }
        if (!zox_has(window, UIClosing)) {
            ui_pop_out(world, window);
        }
    }
    block_window_ends(world, player);
}
