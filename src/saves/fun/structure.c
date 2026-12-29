// who came to a saved tree and who went, noted for its journal
static void save_journal_note_branch(ecs* world, entity member, entity parent, byte leaving) {
    const entity root = save_tree_owner(world, parent);
    if (!root) return;
    const SaveJournal* journal = zox_get(root, SaveJournal);
    if (!journal || !journal->value) return;
    save_journal_state* state = journal->value;
    trees_notes* notes = &state->notes;
    const size_t before = notes->branch_count;
    const byte lost = notes->overflow;
    // before its first write there's the whole tree to come
    if (state->committed && !trees_note_branch(world, notes, zox_id(Saver), member, leaving, 0, 0) && !lost) {
        zox_loge("Could not queue changes for Saver [%llu]", (unsigned long long) root);
    }
    if (notes->overflow || notes->branch_count != before) zox_add(root, SaveDirty);
}

static void save_journal_structure_changed(iter* it) {
    zox_sys_world();
    const byte leaving = it->event == EcsOnRemove;
    const entity pair_parent = zox_has_id_flag(it->event_id, PAIR) ? zox_pair_second(world, it->event_id) : 0;
    for (int i = 0; i < it->count; i++) {
        const entity member = it->entities[i];
        save_journal_note_branch(world, member, pair_parent ? pair_parent : zox_get_parent(world, member), leaving);
    }
}

static void save_journal_parent_replaced(iter* it) {
    zox_sys_world();
    const ParentChanged* change = it->param;
    if (!change) return;
    for (int i = 0; i < it->count; i++) {
        save_journal_note_branch(world, it->entities[i], change->value.x, 1);
        save_journal_note_branch(world, it->entities[i], change->value.y, 0);
    }
}
