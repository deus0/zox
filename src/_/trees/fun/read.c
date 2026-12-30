static byte trees_reset_field(ecs* world, const trees_form* form, entity member, entity definition) {
    const entity base = trees_defaults(world, form, member);
    if (!zox_copies_from_prefab(world, definition)) return 0;
    const void* value = base ? zox_get_id(base, definition) : NULL;
    if (value) {
        size_t size;
        const byte* bytes = trees_value_data(trees_value_schema(world, definition, form->tag), value, &size);
        return trees_set_value(world, member, definition, form->tag, bytes, size);
    }
    zox_remove_id(member, definition);
    return 1;
}

// a peer's value as it can be used: a string is ended. 0: a number that isn't one, or a place out of any world
static byte trees_sound_value(byte* value, trees_value_format format) {
    if (format.code == trees_value_string) {
        value[format.size - 1] = 0;
        return 1;
    }
    const byte floats = format.code == 8 || (format.code >= 22 && format.code <= 27);
    const byte doubles = format.code == 9 || (format.code >= 28 && format.code <= 30);
    for (size_t i = 0; (floats || doubles) && i < format.size; i += format.lane) {
        if (floats) {
            uint bits;
            float number;
            memcpy(&bits, value + i, 4);
            memcpy(&number, value + i, 4);
            if ((bits & 0x7f800000u) == 0x7f800000u) return 0;
            if (format.code == 23 && (number > trees_max_place || number < -trees_max_place)) return 0;
        } else {
            ulong bits;
            memcpy(&bits, value + i, 8);
            if ((bits & 0x7ff0000000000000ull) == 0x7ff0000000000000ull) return 0;
        }
    }
    return 1;
}

static byte trees_read_sound_value(ecs* world, entity member, const trees_field_record* field, entity tag) {
    const trees_value_format format = trees_value_schema(world, field->definition, tag);
    byte* native = malloc(field->size + 1);     // an empty list's too
    if (!native) return 0;
    memcpy(native, field->value, field->size);
    if (field->operation == trees_typed_value) trees_little_endian(native, field->size, format.lane);
    const byte ok = trees_sound_value(native, format) &&
        trees_set_value(world, member, field->definition, tag, native, field->size);
    free(native);
    return ok;
}

static byte trees_read_value(ecs* world, entity member, const trees_field_record* field, const trees_form* form) {
    const entity tag = form->tag;
    if (!trees_value_compatible(world, field, tag)) return 1;
    if (form->numbers) return trees_read_sound_value(world, member, field, tag);
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    if (field->operation == trees_typed_value) {
        byte* native = malloc(field->size + 1);
        if (!native) return 0;
        memcpy(native, field->value, field->size);
        trees_little_endian(native, field->size, trees_value_schema(world, field->definition, tag).lane);
        const byte ok = trees_set_value(world, member, field->definition, tag, native, field->size);
        free(native);
        return ok;
    }
#endif
    return trees_set_value(world, member, field->definition, tag, field->value, field->size);
}

// - member: 0, it isn't here: they're passed over
static byte trees_read_fields(
    ecs* world, trees_cursor* cursor, entity root, entity member, trees_replay_links* links)
{
    for (;;) {
        trees_field_record field;
        if (!trees_take_field(world, cursor, &field, 1)) return 0;
        if (field.operation == trees_end) return 1;
        const entity definition = field.definition;
        if (!definition || !member) continue;
        if (field.operation == trees_omit_prefab_child) {
            entity child;
            if (!trees_find_slot(world, &cursor->form, member, definition, &child) ||
                (child && zox_has(child, ID))) return 0;
            if (child) zox_delete(child);
            continue;
        }
        if (!trees_takes(world, &cursor->form, root, definition)) continue;
        const byte tag = !zox_component_size(world, definition);
        const byte linking = field.operation == trees_clear_links || field.operation == trees_link;
        if (cursor->form.link ? zox_has_id(definition, cursor->form.link) : tag && linking) {
            if (!linking) continue;
            if (!trees_replay_link_add(links, member, definition,
                field.operation == trees_link ? field.target : 0)) return 0;
            continue;
        }
        if (field.operation == trees_remove) {
            if (tag && !cursor->form.link && !trees_replay_link_add(links, member, definition, 0)) return 0;
            zox_remove_id(member, definition);
            continue;
        }
        if (field.operation == trees_reset) {
            if (!trees_value_size(world, definition, cursor->form.tag)) continue;
            if (!trees_reset_field(world, &cursor->form, member, definition)) return 0;
            continue;
        }
        if (field.operation == trees_tag) {
            if (!zox_component_size(world, definition)) zox_add_id(member, definition);
            continue;
        }
        if ((field.operation == trees_value || field.operation == trees_typed_value) &&
            !trees_read_value(world, member, &field, &cursor->form)) return 0;
    }
}

// a peer's number for it is kept with it: what comes after names it by that
static byte trees_identify(ecs* world, const trees_form* form, entity member, ulong key, ulong id) {
    return restore_entity_id(world, member, id) && (!form->numbers || trees_set_thing(form->numbers, key, id, member));
}

// one that comes from another of a peer's trees has its number still: it goes from there. 0: it can't be that
static byte trees_make_way(
    ecs* world, const trees_form* form, ulong key, ulong id, entity parent, trees_replay_links* links)
{
    const entity old = form->numbers ? trees_find(world, form, key) : 0;
    if (!old) return 1;
    if (!parent || zox_has_id(old, form->root) || zox_getv(old, ID) != id) return 0;
    for (entity above = parent; above; above = zox_get_parent(world, above)) if (above == old) return 0;
    if (!trees_replay_link_remove_branch(world, links, form, old, 0)) return 0;
    zox_delete(old);
    return 1;
}

// as deep as is written
static byte trees_too_deep(ecs* world, entity parent) {
    uint depth = 0;
    for (; parent && depth < 256; depth++) parent = zox_get_parent(world, parent);
    return depth >= 256;
}

static entity trees_spawn_member(
    ecs* world, const trees_form* form, ulong key, ulong id, entity base, entity parent)
{
    if (trees_too_deep(world, parent)) return 0;
    const entity member = zox_new();
    // Validate identity once, before applying prefab defaults or parenting.
    if (!trees_identify(world, form, member, key, id) || (parent && !zox_set_parent(world, member, parent))) {
        zox_delete(member);
        return 0;
    }
    if (!parent) {
        zox_add_id(member, form->root);
        zox_add(member, Loading);
    }
    if (base) zox_apply_prefab(member, base);
    return member;
}

static entity trees_restore_member(
    ecs* world, trees_cursor* cursor, ulong key, ulong id, entity base, entity parent)
{
    if (!trees_has_source(cursor)) {
        const byte dynamic = trees_take_dynamic(cursor);
        if (!parent && dynamic) return 0;
        if (parent && !dynamic && trees_defaults(world, &cursor->form, parent)) {
            iter children = zox_children(world, parent);
            while (zox_children_next(children)) {
                for (int i = 0; i < children.count; i++) {
                    const entity child = children.entities[i];
                    if (!zox_has(child, ID) && zox_getp(world, child) == base) {
                        zox_children_end(children);
                        return 0;
                    }
                }
            }
        }
        return trees_spawn_member(world, &cursor->form, key, id, base, parent);
    }
    const byte operation = *trees_take(cursor, 1);
    entity source;
    if (!parent || !trees_take_path_lookup(world, cursor, &source, 0)) return 0;
    if (!source) return trees_spawn_member(world, &cursor->form, key, id, base, parent);
    if (operation == trees_detached_prefab_source) {
        return zox_is_prefab(source) && trees_takes(world, &cursor->form, parent, source) ? trees_spawn_member(world, &cursor->form, key, id, source, parent) : 0;
    }
    entity matched;
    return trees_find_slot(world, &cursor->form, parent, source, &matched) && matched && !zox_has(matched, ID) &&
        trees_identify(world, &cursor->form, matched, key, id) ? matched : 0;
}

// a whole tree, its root first, or members of one that's here (*root). A new root is Loading till its caller says.
//  What fails leaves what it made: its caller's to delete
byte trees_replay(
    ecs* world, trees_cursor cursor, entity* root, trees_replay_links* links)
{
    ulong root_key = *root ? trees_key(&cursor.form, zox_getv(*root, ID)) : 0;
    while (cursor.remaining) {
        ulong key, id, parent_key;
        entity base;
        if (!trees_take_new_id(&cursor, &key, &id) || !trees_take_id(&cursor, &parent_key) ||
            !trees_take_node_base(world, &cursor, &base) || (base && !zox_is_prefab(base)) ||
            (base && !trees_takes(world, &cursor.form, *root, base))) return 0;
        if (!!parent_key != !!*root) return 0;
        const entity parent = *root && parent_key == root_key ?
            *root : trees_find(world, &cursor.form, parent_key);
        if (*root && (!parent || trees_root(world, parent, cursor.form.root) != *root)) return 0;
        if (!trees_make_way(world, &cursor.form, key, id, parent, links)) return 0;
        const entity member = trees_restore_member(world, &cursor, key, id, base, parent);
        if (!member) return 0;
        if (!parent) {
            *root = member;
            root_key = key;
        }
        if (!trees_read_fields(world, &cursor, *root, member, links)) return 0;
    }
    return *root != 0;
}

// one whose parent isn't here
static byte trees_pass_over(ecs* world, trees_cursor* cursor, trees_replay_links* links) {
    entity source;
    if (trees_has_source(cursor)) {
        if (!trees_take(cursor, 1) || !trees_take_path_lookup(world, cursor, &source, 0)) return 0;
    } else {
        trees_take_dynamic(cursor);
    }
    return trees_read_fields(world, cursor, 0, 0, links);
}

static byte trees_replay_structure(
    ecs* world, trees_cursor cursor, entity root, trees_replay_links* links)
{
    while (cursor.remaining) {
        const byte* operation = trees_take(&cursor, 1);
        ulong key, id = 0;
        if (!operation || (*operation == trees_structure_add ? !trees_take_new_id(&cursor, &key, &id) :
            !trees_take_id(&cursor, &key) || !key)) return 0;
        const entity member = *operation == trees_structure_add ? 0 : trees_find(world, &cursor.form, key);
        if (member && (member == root || trees_root(world, member, cursor.form.root) != root)) return 0;
        if (*operation == trees_structure_remove) {
            if (member) {
                if (!trees_replay_link_remove_branch(world, links, &cursor.form, member, 0)) return 0;
                zox_delete(member);
            }
            continue;
        }
        ulong parent_key;
        if (!trees_take_id(&cursor, &parent_key) || !parent_key) return 0;
        const entity parent = trees_find(world, &cursor.form, parent_key);
        // a peer's was here and went, by something of ours
        const byte passed = !parent && cursor.form.numbers;
        if (!passed && (!parent || trees_root(world, parent, cursor.form.root) != root)) return 0;
        if (*operation == trees_structure_move) {
            if (passed || (!member && cursor.form.numbers)) continue;
            if (!member) return 0;
            for (entity ancestor = parent; ancestor; ancestor = zox_get_parent(world, ancestor)) {
                if (ancestor == member) return 0;
            }
            if (!zox_set_parent(world, member, parent)) return 0;
            continue;
        }
        entity base;
        if (*operation != trees_structure_add || !trees_take_node_base(world, &cursor, &base) ||
            (base && !zox_is_prefab(base)) || (base && !trees_takes(world, &cursor.form, root, base))) return 0;
        if (passed) {
            if (!trees_pass_over(world, &cursor, links)) return 0;
            continue;
        }
        if (!trees_make_way(world, &cursor.form, key, id, parent, links)) return 0;
        const entity added = trees_restore_member(world, &cursor, key, id, base, parent);
        if (!added || !trees_read_fields(world, &cursor, root, added, links)) return 0;
    }
    return 1;
}

// changes to a tree that's here: one write's of them. What fails leaves what it did, as with a whole one
byte trees_apply_patch(
    ecs* world, trees_cursor cursor, entity* root, trees_replay_links* links)
{
    ulong marker;
    if (!trees_take_id(&cursor, &marker) || marker) return 0;
    const byte* operation = trees_take(&cursor, 1);
    if (!operation) return 0;
    if (*operation == trees_patch_branch) {
        return cursor.remaining && trees_replay(world, cursor, root, links);
    }
    if (*operation == trees_patch_structure) {
        return cursor.remaining && trees_replay_structure(world, cursor, *root, links);
    }
    if (*operation == trees_patch_transaction) {
        ulong size;
        if (!trees_take_size(&cursor, &size) || !size || size >= cursor.remaining) return 0;
        const byte* structure = trees_take(&cursor, (size_t) size);
        const size_t size_offset = cursor.form.numbers ? 1 : 8;     // past its marker
        if (size <= size_offset || cursor.remaining <= size_offset ||
            structure[size_offset] != trees_patch_structure ||
            cursor.next[size_offset] != trees_patch_batch_fields) return 0;
        const trees_cursor structural = { structure, (size_t) size, cursor.form };
        return trees_apply_patch(world, structural, root, links) &&
            trees_apply_patch(world, cursor, root, links);
    }
    if (*operation == trees_patch_batch_fields) {
        while (cursor.remaining) {
            ulong key;
            if (!trees_take_id(&cursor, &key) || !key) return 0;
            const entity member = trees_find(world, &cursor.form, key);
            if ((member ? trees_root(world, member, cursor.form.root) != *root : !cursor.form.numbers) ||
                !trees_read_fields(world, &cursor, *root, member, links)) return 0;
        }
        return 1;
    }
    ulong key;
    if (!trees_take_id(&cursor, &key) || !key) return 0;
    const entity member = trees_find(world, &cursor.form, key);
    if (member && trees_root(world, member, cursor.form.root) != *root) return 0;
    if (*operation == trees_patch_remove) {
        if (cursor.remaining || member == *root) return 0;
        if (member) {
            if (!trees_replay_link_remove_branch(world, links, &cursor.form, member, 0)) return 0;
            zox_delete(member);
        }
        return 1;
    }
    if (*operation != trees_patch_fields || !member) return 0;
    return trees_read_fields(world, &cursor, *root, member, links) && !cursor.remaining;
}
