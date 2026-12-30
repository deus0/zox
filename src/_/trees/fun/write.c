entity trees_defaults(ecs* world, const trees_form* form, entity member) {
    const entity source = zox_get_link_internal(world, member, form->slot);
    return source ? source : zox_getp(world, member);
}

byte trees_unmarked_slot(ecs* world, entity member, entity base, entity parent_defaults) {
    const entity base_owner = base ? zox_get_parent(world, base) : 0;
    const char* name = zox_get_name(member);
    for (entity prefab = parent_defaults; prefab; prefab = zox_getp(world, prefab)) {
        if (base_owner == prefab) return 1;
        if (name) {
            const entity child = zox_lookup_child(world, prefab, name);
            if (child && zox_getp(world, child) == base) return 1;
        }
    }
    return 0;
}

static byte trees_source_operation(ecs* world, const trees_form* form, entity member, entity source) {
    const entity owner = zox_get_parent(world, source);
    const entity parent = zox_get_parent(world, member);
    for (entity base = trees_defaults(world, form, parent); base; base = zox_getp(world, base)) {
        if (base == owner) return trees_prefab_source;
    }
    return trees_detached_prefab_source;
}

byte trees_find_slot(ecs* world, const trees_form* form, entity parent, entity source, entity* match) {
    *match = 0;
    iter children = zox_children(world, parent);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (zox_get_link_internal(world, child, form->slot) != source) continue;
            if (*match) {
                zox_children_end(children);
                return 0;
            }
            *match = child;
        }
    }
    return 1;
}

static byte trees_write_omitted_slots(
    ecs* world, trees_buffer* buffer, entity member, entity defaults)
{
    for (entity prefab = defaults; prefab; prefab = zox_getp(world, prefab)) {
        iter children = zox_children(world, prefab);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity source = zox_get_link_internal(world, children.entities[i], buffer->form.slot);
                if (!source) continue;
                entity live;
                if (!trees_find_slot(world, &buffer->form, member, source, &live) ||
                    (!live && (!trees_put_byte(buffer, trees_omit_prefab_child) ||
                        !trees_put_path(world, buffer, source)))) {
                    zox_children_end(children);
                    return 0;
                }
            }
        }
    }
    return 1;
}

// Flecs can enumerate a copied pair again through IsA.
entity trees_next_link(ecs* world, const trees_form* form, entity member, entity definition, int* index) {
    const entity base = zox_getp(world, member);
    for (entity target; (target = zox_get_link_index_internal(world, member, definition, (*index)++)); ) {
        if (!zox_is_linked_internal(world, member, definition, target) || (form->apart && zox_has_id(target, form->apart))) continue;
        if (base && zox_is_linked_internal(world, base, definition, target)) {
            int earlier = 0;
            while (earlier < *index - 1 &&
                zox_get_link_index_internal(world, member, definition, earlier) != target) earlier++;
            if (earlier != *index - 1) continue;
        }
        return target;
    }
    return 0;
}

// a target without an ID can't be named: the save fails, tried again once it has one; at its last (closing) it's left out,
//  logged, not the whole tree lost for it
static byte trees_write_links(
    ecs* world, trees_buffer* buffer, entity member, entity definition, entity base, byte closing)
{
    int index = 0;
    for (entity target; (target = trees_next_link(world, &buffer->form, member, definition, &index)); ) {
        if (base && zox_is_linked_internal(world, base, definition, target)) continue;
        const ID* identity = zox_get(target, ID);
        if (closing && (!identity || !identity->value)) {
            zox_loge("[trees] [%s]'s [%s] to [%s] is left out, it has no ID", zox_getn(member), zox_getn(definition), zox_getn(target));
            continue;
        }
        if (!identity || !identity->value ||
            !trees_put_byte(buffer, trees_link) ||
            !trees_put_path(world, buffer, definition) ||
            !trees_put_target(buffer, identity->value)) return 0;
    }
    return 1;
}

// whether member has it as a link. With no tag for those, one that has none any more is written as a tag that went
static byte trees_is_link(ecs* world, const trees_form* form, entity member, entity definition) {
    return form->link ? zox_has_id(definition, form->link) :
        !zox_component_size(world, definition) && zox_is_linked_any_internal(world, member, definition);
}

static byte trees_lost_prefab_links(ecs* world, const trees_form* form, entity member, entity definition, entity base) {
    if (!base) return 0;
    int index = 0;
    for (entity target; (target = trees_next_link(world, form, base, definition, &index)); ) {
        if (!zox_is_linked_internal(world, member, definition, target)) return 1;
    }
    return 0;
}

byte trees_write_definition(
    ecs* world, trees_buffer* buffer, entity member, entity definition, entity base, byte patch, byte closing)
{
    if (!zox_copies_from_prefab(world, definition)) base = 0;
    if (trees_is_link(world, &buffer->form, member, definition)) {
        if (patch || trees_lost_prefab_links(world, &buffer->form, member, definition, base)) {
            if (!trees_put_byte(buffer, trees_clear_links) ||
                !trees_put_path(world, buffer, definition)) return 0;
            base = 0;
        }
        return trees_write_links(world, buffer, member, definition, base, closing);
    }
    if (!zox_has_id(member, definition)) {
        const byte lost = base && (zox_has_id(base, definition) || trees_is_link(world, &buffer->form, base, definition));
        return (!patch && !lost) ||
            (trees_put_byte(buffer, trees_remove) &&
            trees_put_path(world, buffer, definition));
    }
    if (!zox_component_size(world, definition)) {
        return (!patch && base && zox_has_id(base, definition)) ||
            (trees_put_byte(buffer, trees_tag) && trees_put_path(world, buffer, definition));
    }
    const trees_value_format format = trees_value_schema(world, definition, buffer->form.tag);
    const void* value = zox_get_id(member, definition);
    if (!format.size || !value) return 0;
    const void* inherited = base ? zox_get_id(base, definition) : NULL;
    if (inherited && trees_same_value(world, definition, value, inherited)) {
        return !patch || (trees_put_byte(buffer, trees_reset) &&
            trees_put_path(world, buffer, definition));
    }
    size_t size;
    const byte* bytes = trees_value_data(format, value, &size);
    if (size > trees_max_size) return 0;
    byte header[5] = { format.code };
    for (int i = 0; i < 4; i++) header[i + 1] = (byte) (size >> (8 * i));
    if (!trees_put_byte(buffer, trees_typed_value) || !trees_put_path(world, buffer, definition) ||
        !trees_put(buffer, header, sizeof(header)) || (size && !trees_put(buffer, bytes, size))) return 0;
    trees_little_endian(buffer->data + buffer->length - size, size, format.lane);
    return 1;
}

static byte trees_encode_node(
    ecs* world, trees_buffer* buffer, entity root, entity member, ulong id, ulong parent, byte all_detail)
{
    const entity base = zox_getp(world, member);
    const entity source = parent ? zox_get_link_internal(world, member, buffer->form.slot) : 0;
    if ((base && (!zox_is_prefab(base) || zox_has_multiple_prefab_bases(world, member))) ||
        (base && !trees_takes(world, &buffer->form, root, base)) || !trees_put_new_id(buffer, id, parent) || !trees_put_id(buffer, parent) ||
        !trees_put_path(world, buffer, base == source ? 0 : base)) return 0;
    if (source && (!trees_takes(world, &buffer->form, root, source) || !trees_put_byte(buffer, trees_source_operation(world, &buffer->form, member, source)) ||
        !trees_put_path(world, buffer, source))) return 0;
    if (parent && !source) {
        const entity parent_defaults = trees_defaults(world, &buffer->form, zox_get_parent(world, member));
        if (parent_defaults && (trees_unmarked_slot(world, member, base, parent_defaults) ||
            !trees_put_byte(buffer, trees_dynamic_member))) return 0;
    }
    const entity defaults = source ? source : base;
    if (defaults && !trees_write_omitted_slots(world, buffer, member, defaults)) return 0;

    iter definitions = zox_each_id(world, buffer->form.tag);
    while (zox_each_next(definitions)) {
        for (int i = 0; i < definitions.count; i++) {
            const entity definition = definitions.entities[i];
            if (definition == zox_id(ID) ||
                !trees_definition_eligible(world, &buffer->form, root, definition, all_detail)) continue;
            if (!trees_write_definition(world, buffer, member, definition, defaults, 0, all_detail)) {
                zox_children_end(definitions);
                return 0;
            }
        }
    }
    return trees_put_byte(buffer, trees_end);
}

// a member and all under it, its parent's ID first (0: it's the root)
byte trees_encode(
    ecs* world, trees_buffer* buffer, entity root, entity member, ulong parent, uint depth, byte all_detail)
{
    const ID* identity = zox_get(member, ID);
    if (!identity || !identity->value || zox_is_prefab(member) ||
        (member != root && zox_has_id(member, buffer->form.root))) return 1;
    if (depth >= 256 ||
        !trees_encode_node(world, buffer, root, member, identity->value, parent, all_detail)) return 0;
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (!trees_encode(world, buffer, root, children.entities[i], identity->value, depth + 1, all_detail)) {
                zox_children_end(children);
                return 0;
            }
        }
    }
    return 1;
}
