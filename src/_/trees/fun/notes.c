// notes that member's definition changed: its value is read as it's written. 0: there was no memory to
byte trees_note_field(ecs* world, trees_notes* notes, entity member, entity definition) {
    const trees_field_note* last = notes->count ? &notes->fields[notes->count - 1] : NULL;
    if (last && last->member == member && last->definition == definition) return 1;
    if (notes->count == notes->capacity) {
        size_t next = notes->capacity ? notes->capacity * 2 : 16;
#ifdef zox_tests
        if (notes->fail_field_growth) next = 0;
#endif
        trees_field_note* fields = next > notes->capacity && next <= SIZE_MAX / sizeof(*fields) ?
            realloc(notes->fields, next * sizeof(*fields)) : NULL;
        if (!fields) {
            notes->overflow = 1;
            return 0;
        }
        notes->fields = fields;
        notes->capacity = next;
    }
    notes->fields[notes->count++] = (trees_field_note) {
        .member = member, .definition = definition, .id = zox_getv(member, ID)
    };
    return 1;
}

static int trees_field_order(const void* left, const void* right) {
    const trees_field_note* a = left;
    const trees_field_note* b = right;
    if (a->id != b->id) return a->id < b->id ? -1 : 1;
    if (a->member != b->member) return a->member < b->member ? -1 : 1;
    return (a->definition > b->definition) - (a->definition < b->definition);
}

void trees_sort_notes(trees_notes* notes) {
    if (notes->count > 1) qsort(notes->fields, notes->count, sizeof(*notes->fields), trees_field_order);
}

// the first of a member's sorted fields
size_t trees_first_field(const trees_field_note* fields, size_t count, ulong id) {
    size_t low = 0, high = count;
    while (low < high) {
        const size_t middle = low + (high - low) / 2;
        if (fields[middle].id < id) low = middle + 1;
        else high = middle;
    }
    return low;
}

static byte trees_encode_fields(
    ecs* world, entity root, trees_buffer* buffer, const trees_field_note* fields, size_t count, byte closing)
{
    entity member = 0;
    entity base = 0;
    byte ok = 1;
    for (size_t i = 0; i < count && ok; i++) {
        const trees_field_note* field = &fields[i];
        if (field->unchanged || (i && !trees_field_order(field - 1, field)) ||
            !trees_definition_eligible(world, &buffer->form, root, field->definition, closing)) continue;
        if (field->member != member) {
            if (trees_root(world, field->member, buffer->form.root) != root) continue;
            ok = buffer->length ? trees_put_byte(buffer, trees_end) :
                trees_patch_header(buffer, trees_patch_batch_fields);
            member = field->member;
            base = trees_defaults(world, &buffer->form, member);
            ok = ok && trees_put_id(buffer, zox_getv(member, ID));
        }
        ok = ok && trees_write_definition(world, buffer, member, field->definition, base, 1, closing);
    }
    return ok && (!buffer->length || trees_put_byte(buffer, trees_end));
}
