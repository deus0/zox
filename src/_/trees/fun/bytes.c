byte trees_has_source(const trees_cursor* cursor) {
    return cursor->remaining && (*cursor->next == trees_prefab_source ||
        *cursor->next == trees_detached_prefab_source);
}

byte trees_take_dynamic(trees_cursor* cursor) {
    if (!cursor->remaining || *cursor->next != trees_dynamic_member) return 0;
    cursor->next++;
    cursor->remaining--;
    return 1;
}

byte trees_put(trees_buffer* buffer, const void* data, size_t size) {
    if (size > trees_max_size - buffer->length) return 0;
    const size_t required = buffer->length + size;
    if (required > buffer->capacity) {
        size_t capacity = buffer->capacity ? buffer->capacity : 256;
        while (capacity < required) capacity *= 2;
        byte* expanded = realloc(buffer->data, capacity);
        if (!expanded) return 0;
        buffer->data = expanded;
        buffer->capacity = capacity;
    }
    memcpy(buffer->data + buffer->length, data, size);
    buffer->length = required;
    return 1;
}

byte trees_put_byte(trees_buffer* buffer, byte value) {
    return trees_put(buffer, &value, 1);
}

static void trees_little_endian(byte* data, size_t size, byte lane) {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    for (size_t i = 0; i < size; i += lane) {
        for (size_t j = 0; j < lane / 2; j++) {
            const byte other = data[i + j];
            data[i + j] = data[i + lane - 1 - j];
            data[i + lane - 1 - j] = other;
        }
    }
#else
    (void) data;
    (void) size;
    (void) lane;
#endif
}

static byte trees_put_full_id(trees_buffer* buffer, ulong value) {
    byte bytes[8];
    for (size_t i = 0; i < sizeof(bytes); i++) bytes[i] = (byte) (value >> (8 * i));
    return trees_put(buffer, bytes, sizeof(bytes));
}

// 7 bits a byte, the lowest first, the top one set while more follow
byte trees_put_number(trees_buffer* buffer, ulong value) {
    for (; value > 127; value >>= 7) if (!trees_put_byte(buffer, (byte) (value | 128))) return 0;
    return trees_put_byte(buffer, (byte) value);
}

static byte trees_put_size(trees_buffer* buffer, ulong size) {
    return buffer->form.numbers ? trees_put_number(buffer, size) : trees_put_full_id(buffer, size);
}

// a thing by its ID, or a peer by its number. 0 if it was never told of it
byte trees_put_id(trees_buffer* buffer, ulong id) {
    if (!buffer->form.numbers) return trees_put_full_id(buffer, id);
    const ulong number = id ? trees_thing_number(buffer->form.numbers, id) : 0;
    return (number || !id) && trees_put_number(buffer, number);
}

// a thing as it comes: a peer is told which ID its number is
static byte trees_put_new_id(trees_buffer* buffer, ulong id, ulong parent) {
    trees_numbers* numbers = buffer->form.numbers;
    if (!numbers) return trees_put_full_id(buffer, id);
    const ulong number = trees_number_thing(numbers, id, parent ? trees_thing_number(numbers, parent) : 0);
    return number && trees_put_number(buffer, number) && trees_put_full_id(buffer, id);
}

// what a link is to. A peer may not have it yet, or never: then by its ID
static byte trees_put_target(trees_buffer* buffer, ulong id) {
    const byte known = !buffer->form.numbers || trees_thing_number(buffer->form.numbers, id);
    return known ? trees_put_id(buffer, id) : trees_put_number(buffer, 0) && trees_put_full_id(buffer, id);
}

static byte trees_put_name(ecs* world, trees_buffer* buffer, entity target) {
    const char* local_name = zox_get_name(target);
    if (!local_name) return 0;
    char* name = zox_get_namespace(target);
    if (!name) return 0;
    const size_t size = strlen(name);
    const byte written = size && size <= UINT8_MAX &&
        trees_put_byte(buffer, (byte) size) && trees_put(buffer, name, size);
    zox_free(name);
    return written;
}

// a prefab or a definition by its name, or a peer by its name's number: a new one's name goes in the fresh ones
byte trees_put_path(ecs* world, trees_buffer* buffer, entity target) {
    if (!target) return trees_put_byte(buffer, 0);
    trees_numbers* numbers = buffer->form.numbers;
    if (!numbers) return trees_put_name(world, buffer, target);
    ulong number = trees_name_number(numbers, target);
    if (!number) {
        const size_t before = numbers->fresh.length;
        number = numbers->name_count + 1;
        if (!trees_put_number(&numbers->fresh, number) || !trees_put_name(world, &numbers->fresh, target) ||
            !trees_add_name(numbers, target))
        {
            numbers->fresh.length = before;
            return 0;
        }
    }
    return trees_put_number(buffer, number);
}

const byte* trees_take(trees_cursor* cursor, size_t size) {
    if (size > cursor->remaining) return NULL;
    const byte* data = cursor->next;
    cursor->next += size;
    cursor->remaining -= size;
    return data;
}

static byte trees_take_full_id(trees_cursor* cursor, ulong* value) {
    const byte* bytes = trees_take(cursor, 8);
    if (!bytes) return 0;
    *value = 0;
    for (int i = 0; i < 8; i++) *value |= (ulong) bytes[i] << (8 * i);
    return 1;
}

byte trees_take_number(trees_cursor* cursor, ulong* value) {
    *value = 0;
    for (int shift = 0; shift < 35; shift += 7) {
        const byte* bits = trees_take(cursor, 1);
        if (!bits) return 0;
        *value |= (ulong) (*bits & 127) << shift;
        if (*bits < 128) return 1;
    }
    return 0;
}

static byte trees_take_size(trees_cursor* cursor, ulong* size) {
    return cursor->form.numbers ? trees_take_number(cursor, size) : trees_take_full_id(cursor, size);
}

// what names a thing here, an ID in full or a peer's number: trees_find has the thing
byte trees_take_id(trees_cursor* cursor, ulong* key) {
    return trees_take_size(cursor, key);
}

// what a thing here is named by, 0 if it has no number
static ulong trees_key(const trees_form* form, ulong id) {
    return form->numbers ? trees_thing_number(form->numbers, id) : id;
}

entity trees_find(ecs* world, const trees_form* form, ulong key) {
    if (!form->numbers) return resolve_entity_id(world, key);
    const entity e = key && key <= form->numbers->thing_count ? form->numbers->things[key - 1].e : 0;
    return zox_alive(e) ? e : 0;
}

// one that comes
static byte trees_take_new_id(trees_cursor* cursor, ulong* key, ulong* id) {
    if (!trees_take_id(cursor, key) || !*key) return 0;
    if (!cursor->form.numbers) {
        *id = *key;
        return 1;
    }
    return trees_take_full_id(cursor, id) && *id;
}

// the ID of what a link is to. A peer's number that never came gives 0
static byte trees_take_target(trees_cursor* cursor, ulong* id) {
    const trees_numbers* numbers = cursor->form.numbers;
    ulong number;
    if (!numbers) return trees_take_full_id(cursor, id) && *id;
    if (!trees_take_number(cursor, &number)) return 0;
    if (!number) return trees_take_full_id(cursor, id) && *id;
    *id = number <= numbers->thing_count ? numbers->things[number - 1].id : 0;
    return 1;
}

// what a link is to, here: one of theirs, or any
static entity trees_find_target(ecs* world, const trees_form* form, ulong id) {
    const ulong number = form->numbers ? trees_thing_number(form->numbers, id) : 0;
    const entity e = number ? form->numbers->things[number - 1].e : 0;
    return zox_alive(e) ? e : resolve_entity_id(world, id);
}

// an older journal's prefab, named by what it was called (its ZoxName) before it had a key of its own (an ore's
//  coin: glintor_coin, now ore_0_coin): its parent's prefab child whose name, as a key, is the path's last part
//  - the parent's children, iterated: no table; the next snapshot writes its key (a journal migrates as it saves)
//  - a former name made unique (glintor_coin_2) isn't found
static entity trees_lookup_former(ecs* world, char* path) {
    char* last = strrchr(path, '.');
    if (!last || last == path) return 0;
    *last = 0;
    const entity parent = zox_lookup_namespace(world, path);
    *last = '.';
    if (!parent) return 0;
    entity found = 0;
    iter it = zox_children(world, parent);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            const entity child = it.entities[i];
            const ZoxName* former = zox_get(child, ZoxName);
            char key[64];
            if (former && zox_is_prefab(child) && zox_persistent_key(former->value, key, sizeof(key)) &&
                !strcmp(key, last + 1))
            {
                found = child;
            }
        }
    }
    if (found) zox_log("trees, [%s] is now [%s] (a key of its own)", path, zox_get_name(found));
    return found;
}

static byte trees_take_name(ecs* world, trees_cursor* cursor, entity* target, byte allow_empty) {
    const byte* size = trees_take(cursor, 1);
    if (!size) return 0;
    *target = 0;
    if (!*size) return allow_empty;
    const byte* bytes = trees_take(cursor, *size);
    if (!bytes || memchr(bytes, 0, *size)) return 0;
    char name[UINT8_MAX + 2];
    name[0] = '.';
    memcpy(name + 1, bytes, *size);
    name[1 + *size] = 0;
    *target = zox_lookup_namespace(world, name);
    if (!*target && !cursor->form.numbers) *target = trees_lookup_former(world, name);
    if (!*target) zox_logw("trees, no prefab [%s] (renamed?)", name);
    return 1;
}

byte trees_take_path_lookup(ecs* world, trees_cursor* cursor, entity* target, byte allow_empty) {
    const trees_numbers* numbers = cursor->form.numbers;
    if (!numbers) return trees_take_name(world, cursor, target, allow_empty);
    ulong number;
    *target = 0;
    if (!trees_take_number(cursor, &number) || number > numbers->name_count) return 0;
    if (!number) return allow_empty;
    const entity named = numbers->names[number - 1];
    if (zox_alive(named)) *target = named;
    return 1;
}

// the names a peer numbered since it last sent any (its fresh ones), in order. One that's nothing here is kept as nothing:
//  what's of it is passed over, as a file's is
byte trees_take_names(ecs* world, trees_cursor cursor) {
    trees_numbers* numbers = cursor.form.numbers;
    while (numbers && cursor.remaining) {
        ulong number;
        entity target;
        if (!trees_take_number(&cursor, &number) || number != numbers->name_count + 1 ||
            !trees_take_name(world, &cursor, &target, 0) || !trees_add_name(numbers, target)) return 0;
    }
    return numbers != NULL;
}

byte trees_take_node_base(ecs* world, trees_cursor* cursor, entity* target) {
    if (!cursor->remaining) return 0;
    const byte named = *cursor->next;
    if (!trees_take_path_lookup(world, cursor, target, 1)) return 0;
    // A saved slot can outlive its prefab definition.
    return !named || *target || trees_has_source(cursor);
}

byte trees_value_compatible(ecs* world, const trees_field_record* field, entity tag) {
    const trees_value_format format = trees_value_schema(world, field->definition, tag);
    if (format.code == trees_value_list) return field->operation == trees_typed_value && field->schema == format.code;
    return field->size == format.size && (field->operation == trees_typed_value ?
        field->schema == format.code : format.code <= trees_value_legacy_last);
}

byte trees_skip_path(trees_cursor* cursor) {
    ulong number;
    if (cursor->form.numbers) return trees_take_number(cursor, &number);
    const byte* size = trees_take(cursor, 1);
    return size && trees_take(cursor, *size);
}

// Decode the record once for replay and for read-only journal comparison.
byte trees_take_field(
    ecs* world, trees_cursor* cursor, trees_field_record* field, byte lookup)
{
    const byte* operation = trees_take(cursor, 1);
    if (!operation || *operation == trees_prefab_source || *operation > trees_omit_prefab_child) return 0;
    field->operation = *operation;
    if (*operation == trees_end) return 1;
    if (lookup) {
        if (!trees_take_path_lookup(world, cursor, &field->definition, 0) ||
            field->definition == zox_id(ID)) return 0;
        if (*operation != trees_omit_prefab_child &&
            (!field->definition || !zox_has_id(field->definition, cursor->form.tag))) field->definition = 0;
    } else if (!trees_skip_path(cursor)) {
        return 0;
    }
    if (*operation == trees_link) {
        if (!trees_take_target(cursor, &field->target)) return 0;
        if (!field->target) field->definition = 0;
        return 1;
    }
    if (*operation == trees_typed_value) {
        const byte* header = trees_take(cursor, 5);
        if (!header || !header[0]) return 0;
        field->schema = header[0];
        field->size = 0;
        for (int i = 0; i < 4; i++) field->size |= (size_t) header[i + 1] << (8 * i);
        return (field->size || field->schema == trees_value_list) && (field->value = trees_take(cursor, field->size));
    }
    if (*operation != trees_value) return 1;
    const byte* size = trees_take(cursor, 1);
    if (!size || !*size) return 0;
    field->size = *size;
    field->value = trees_take(cursor, *size);
    return field->value != NULL;
}

// A zero entity ID distinguishes patch frames from the initial snapshot.
byte trees_patch_header(trees_buffer* buffer, byte operation) {
    return trees_put_id(buffer, 0) && trees_put_byte(buffer, operation);
}
