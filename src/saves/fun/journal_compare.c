// Compare pending fields against the committed stream, without a second
// in-memory copy of the saved state. The pending queue is ordered by ID.
typedef struct {
    size_t field;
    byte* seen;
    size_t count;
    size_t matches;
    byte known;
    byte extra;
} save_journal_link_match;

typedef struct {
    trees_field_note* fields;
    size_t count;
    save_journal_link_match* links;
    size_t link_count;
} save_journal_comparison;

static int save_journal_match_order(const void* left, const void* right) {
    const save_journal_link_match* a = left;
    const save_journal_link_match* b = right;
    return (a->field > b->field) - (a->field < b->field);
}

static save_journal_link_match* save_journal_find_match(save_journal_comparison comparison, size_t field) {
    const save_journal_link_match key = { .field = field };
    return comparison.link_count ?
        bsearch(&key, comparison.links, comparison.link_count, sizeof(*comparison.links), save_journal_match_order) :
        NULL;
}

static void save_journal_clear_match(save_journal_link_match* match) {
    if (match->count) memset(match->seen, 0, match->count);
    match->matches = 0;
    match->extra = 0;
    match->known = 1;
}

static void save_journal_match_target(
    ecs* world, const trees_field_note* pending, save_journal_link_match* match, entity inherited, ulong id)
{
    const trees_form form = save_file_form();
    if (zox_has_id(pending->definition, EcsExclusive)) save_journal_clear_match(match);
    int index = 0;
    for (size_t i = 0; i < match->count; i++) {
        const entity target = trees_next_link(world, &form, pending->member, pending->definition, &index);
        if (inherited ? target == inherited : target && zox_has(target, ID) && zox_getv(target, ID) == id) {
            if (!match->seen[i]) {
                match->seen[i] = 1;
                match->matches++;
            }
            return;
        }
    }
    match->extra = 1;
}

static size_t save_journal_first_field(save_journal_comparison comparison, ulong id) {
    return trees_first_field(comparison.fields, comparison.count, id);
}

static byte save_journal_matches_prefab(ecs* world, const trees_field_note* pending, entity base) {
    const entity definition = pending->definition;
    const entity inherited = base && zox_copies_from_prefab(world, definition) ? base : 0;
    if (!zox_component_size(world, definition)) {
        return zox_has_id(pending->member, definition) ==
            (inherited && zox_has_id(inherited, definition));
    }
    const void* live = zox_get_id(pending->member, definition);
    const void* saved = inherited ? zox_get_id(inherited, definition) : NULL;
    return live && saved ? trees_same_value(world, definition, live, saved) : live == saved;
}

static byte save_journal_matches_value(ecs* world, entity member, const trees_field_record* field) {
    const void* value = zox_get_id(member, field->definition);
    if (!value || !trees_value_compatible(world, field, zox_id(Saved))) return 0;
    size_t size;
    const byte* current = trees_value_data(trees_value_schema(world, field->definition, zox_id(Saved)), value, &size);
    if (size != field->size) return 0;
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    if (field->operation == trees_typed_value) {
        const byte lane = trees_value_schema(world, field->definition, zox_id(Saved)).lane;
        for (size_t i = 0; i < field->size; i += lane) {
            for (size_t j = 0; j < lane; j++) {
                if (current[i + j] != field->value[i + lane - 1 - j]) return 0;
            }
        }
        return 1;
    }
#endif
    return !size || !memcmp(current, field->value, size);
}

static byte save_journal_compare_member(
    ecs* world, trees_cursor* cursor, save_journal_comparison comparison, ulong id, byte node)
{
    const trees_form form = cursor->form;
    const size_t first = save_journal_first_field(comparison, id);
    size_t end = first;
    while (end < comparison.count && comparison.fields[end].id == id) end++;
    if (node) {
        if (!trees_take(cursor, 8)) return 0; // Parent ID.
        if (first == end) {
            if (!trees_skip_path(cursor)) return 0;
            trees_take_dynamic(cursor);
            if (trees_has_source(cursor)) {
                trees_take(cursor, 1);
                if (!trees_skip_path(cursor)) return 0;
            }
        } else {
            entity base;
            if (!trees_take_node_base(world, cursor, &base)) return 0;
            trees_take_dynamic(cursor);
            if (trees_has_source(cursor)) {
                trees_take(cursor, 1);
                entity source;
                if (!trees_take_path_lookup(world, cursor, &source, 0)) return 0;
                if (source) base = source;
            }
            for (size_t i = first; i < end; i++) {
                trees_field_note* pending = &comparison.fields[i];
                save_journal_link_match* match = save_journal_find_match(comparison, i);
                if (match) {
                    save_journal_clear_match(match);
                    if (base && zox_copies_from_prefab(world, pending->definition)) {
                        int index = 0;
                        for (entity target; (target = trees_next_link(world, &form, base, pending->definition, &index)); ) {
                            save_journal_match_target(world, pending, match, target, 0);
                        }
                    }
                    continue;
                }
                pending->unchanged = zox_alive(pending->member) &&
                    zox_alive(pending->definition) && !zox_has(pending->definition, SavedLink) &&
                    save_journal_matches_prefab(world, pending, base);
            }
        }
    }
    for (;;) {
        trees_field_record field;
        if (!trees_take_field(world, cursor, &field, first != end)) return 0;
        if (field.operation == trees_end) return 1;
        for (size_t i = first; i < end; i++) {
            trees_field_note* pending = &comparison.fields[i];
            if (pending->definition != field.definition || !zox_alive(pending->member)) continue;
            if (field.operation == trees_link || field.operation == trees_clear_links) {
                save_journal_link_match* match = save_journal_find_match(comparison, i);
                if (match) {
                    if (field.operation == trees_clear_links) save_journal_clear_match(match);
                    else save_journal_match_target(world, pending, match, 0, field.target);
                }
                continue;
            }
            if (field.operation == trees_value || field.operation == trees_typed_value) {
                pending->unchanged = save_journal_matches_value(world, pending->member, &field);
            } else if (field.operation == trees_reset) {
                pending->unchanged = trees_value_size(world, field.definition, zox_id(Saved)) &&
                    save_journal_matches_prefab(world, pending, trees_defaults(world, &form, pending->member));
            } else if (field.operation == trees_remove) {
                pending->unchanged = !zox_has_id(pending->member, field.definition);
            } else if (field.operation == trees_tag) {
                pending->unchanged = zox_has_id(pending->member, field.definition);
            }
        }
    }
}

static byte save_journal_compare_members(
    ecs* world, trees_cursor cursor, save_journal_comparison comparison, byte kind)
{
    while (cursor.remaining) {
        byte node = kind == trees_patch_branch;
        byte operation = 0;
        if (kind == trees_patch_structure) {
            operation = *trees_take(&cursor, 1);
            if (operation < trees_structure_add || operation > trees_structure_remove) return 0;
            node = operation == trees_structure_add;
        }
        ulong id;
        if (!trees_take_id(&cursor, &id) || !id) return 0;
        if (operation == trees_structure_remove) {
            for (size_t i = save_journal_first_field(comparison, id);
                i < comparison.count && comparison.fields[i].id == id; i++) {
                comparison.fields[i].unchanged = 0;
            }
        } else if (operation == trees_structure_move) {
            if (!trees_take(&cursor, 8)) return 0;
        } else if (!save_journal_compare_member(world, &cursor, comparison, id, node)) {
            return 0;
        }
        if (kind == trees_patch_fields) return !cursor.remaining;
    }
    return 1;
}

static byte save_journal_compare_patch(ecs* world, trees_cursor cursor, save_journal_comparison comparison) {
    ulong marker;
    if (!trees_take_id(&cursor, &marker) || marker) return 0;
    const byte* kind = trees_take(&cursor, 1);
    if (!kind) return 0;
    if (*kind == trees_patch_transaction) {
        ulong size;
        if (!trees_take_id(&cursor, &size) || size <= 8 || size >= cursor.remaining) return 0;
        const byte* structure = trees_take(&cursor, (size_t) size);
        const trees_cursor first = { structure, (size_t) size, cursor.form };
        return cursor.remaining > 8 && structure[8] == trees_patch_structure &&
            cursor.next[8] == trees_patch_batch_fields &&
            save_journal_compare_patch(world, first, comparison) &&
            save_journal_compare_patch(world, cursor, comparison);
    }
    if (*kind == trees_patch_remove) {
        ulong id;
        if (!trees_take_id(&cursor, &id) || cursor.remaining) return 0;
        for (size_t i = save_journal_first_field(comparison, id);
            i < comparison.count && comparison.fields[i].id == id; i++) {
            comparison.fields[i].unchanged = 0;
        }
        return 1;
    }
    return (*kind == trees_patch_branch || *kind == trees_patch_structure ||
        *kind == trees_patch_fields || *kind == trees_patch_batch_fields) &&
        save_journal_compare_members(world, cursor, comparison, *kind);
}

static byte save_journal_compare(
    ecs* world, entity root, FILE* file, save_journal_state* state, byte closing)
{
    const trees_form form = save_file_form();
    byte compare = 0;
    size_t link_count = 0;
    for (size_t i = 0; i < state->notes.count; i++) {
        trees_field_note* field = &state->notes.fields[i];
        field->unchanged = 0;
        if (!zox_alive(field->member) ||
            !trees_definition_eligible(world, &form, root, field->definition, closing)) continue;
        compare = 1;
        link_count += zox_has(field->definition, SavedLink);
    }
    if (!compare) return 1;
    if (fseek(file, 0, SEEK_SET) != 0) return 0;
    save_journal_comparison comparison = { .fields = state->notes.fields, .count = state->notes.count };
    byte ok = 1;
    if (link_count) {
        comparison.links = calloc(link_count, sizeof(*comparison.links));
        ok = comparison.links != NULL;
        for (size_t i = 0; i < state->notes.count && ok; i++) {
            const trees_field_note* field = &state->notes.fields[i];
            if (!zox_alive(field->member) ||
                !trees_definition_eligible(world, &form, root, field->definition, closing) ||
                !zox_has(field->definition, SavedLink)) continue;
            save_journal_link_match* match = &comparison.links[comparison.link_count++];
            match->field = i;
            int index = 0;
            while (trees_next_link(world, &form, field->member, field->definition, &index)) match->count++;
            if (match->count) {
                match->seen = calloc(match->count, 1);
                ok = match->seen != NULL;
            }
        }
    }
    long position = 0;
    while (ok && position < state->committed) {
        byte* data;
        size_t length;
        const enum save_frame_result result = save_frame_read(file, &data, &length);
        const trees_cursor cursor = { data, length, form };
        ok = result == save_frame_ready && (position ?
            save_journal_compare_patch(world, cursor, comparison) :
            save_journal_compare_members(world, cursor, comparison, trees_patch_branch));
        free(data);
        position = ftell(file);
        if (position < 0 || position > state->committed) ok = 0;
    }
    for (size_t i = 0; i < comparison.link_count; i++) {
        const save_journal_link_match* match = &comparison.links[i];
        comparison.fields[match->field].unchanged =
            match->known && !match->extra && match->matches == match->count;
        free(match->seen);
    }
    free(comparison.links);
    return ok && position == state->committed && fseek(file, state->committed, SEEK_SET) == 0;
}
