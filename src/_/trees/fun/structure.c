// notes that member came to a tree or went from it, and what's under it that came with it. 0: there was no memory to
//  - mark: what marks a root, one within is a tree of its own. origin and depth are its own, 0 to begin with
byte trees_note_branch(
    ecs* world, trees_notes* notes, entity mark, entity member, byte leaving, ulong origin, uint depth)
{
    const ID* id = zox_get(member, ID);
    if (!id || !id->value || zox_is_prefab(member) || zox_has_id(member, mark)) return 1;
    if (depth >= 256) {
        notes->overflow = 1;
        return 0;
    }
    if (notes->branch_count == notes->branch_capacity) {
        const size_t next = notes->branch_capacity ? notes->branch_capacity * 2 : 16;
        trees_branch_note* branches = next > notes->branch_capacity && next <= SIZE_MAX / sizeof(*branches) ?
            realloc(notes->branches, next * sizeof(*branches)) : NULL;
        if (!branches) {
            notes->overflow = 1;
            return 0;
        }
        notes->branches = branches;
        notes->branch_capacity = next;
    }
    const size_t sequence = notes->branch_count;
    notes->branches[notes->branch_count++] = (trees_branch_note) {
        .member = member, .id = id->value, .sequence = sequence, .origin = origin, .leaving = leaving
    };
    // Removing the branch removes its descendants in replay. Entering a branch
    // can bring descendants whose identities were assigned outside the tree.
    if (leaving) return 1;
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (!trees_note_branch(world, notes, mark, children.entities[i],
                0, origin ? origin : id->value, depth + 1)) {
                zox_children_end(children);
                return 0;
            }
        }
    }
    return 1;
}

static int trees_branch_order(const void* left, const void* right) {
    const trees_branch_note* a = left;
    const trees_branch_note* b = right;
    if (a->id != b->id) return a->id < b->id ? -1 : 1;
    return (a->sequence > b->sequence) - (a->sequence < b->sequence);
}

static int trees_branch_depth(const void* left, const void* right) {
    const trees_branch_note* a = left;
    const trees_branch_note* b = right;
    return (a->depth > b->depth) - (a->depth < b->depth);
}

// Descendants already in the journal follow a moved ancestor without a new record.
static byte trees_redundant_branch(
    const trees_branch_note* pending, size_t count, const trees_branch_note* event)
{
    if (!event->origin) return 0;
    size_t low = 0, high = count;
    while (low < high) {
        const size_t mid = low + (high - low) / 2;
        if (pending[mid].id < event->origin) low = mid + 1;
        else high = mid;
    }
    return low < count && pending[low].id == event->origin && pending[low].leaving;
}

static byte trees_encode_structure(
    ecs* world, entity root, trees_buffer* buffer, trees_notes* notes, byte closing)
{
    trees_branch_note* pending = notes->branches;
    const size_t count = notes->branch_count;
    if (!count) return 1;
    qsort(pending, count, sizeof(*pending), trees_branch_order);
    trees_branch_note* changes = malloc(count * sizeof(*changes));
    if (!changes) return 0;
    trees_numbers* numbers = buffer->form.numbers;
    const ulong at = numbers ? trees_thing_number(numbers, zox_getv(root, ID)) : 0;
    size_t used = 0;
    for (size_t i = 0; i < count;) {
        if (trees_redundant_branch(pending, count, &pending[i])) {
            i++;
            continue;
        }
        const trees_branch_note first = pending[i++];
        trees_branch_note last = first;
        while (i < count && pending[i].id == first.id) {
            if (!trees_redundant_branch(pending, count, &pending[i])) last = pending[i];
            i++;
        }
        last.leaving = first.leaving;
        if (trees_root(world, last.member, buffer->form.root) != root || zox_getv(last.member, ID) != last.id) {
            if (!first.leaving) continue; // A branch that entered and left between writes.
            // a peer has it in another tree by now, that was written before this one
            if (numbers && !trees_number_within(numbers, trees_thing_number(numbers, last.id), at)) continue;
            last.member = 0;
            last.depth = UINT_MAX;
        } else {
            for (entity parent = last.member; parent != root; parent = zox_get_parent(world, parent)) {
                last.depth++;
            }
        }
        changes[used++] = last;
    }
    qsort(changes, used, sizeof(*changes), trees_branch_depth);
    byte ok = !used || trees_patch_header(buffer, trees_patch_structure);
    for (size_t i = 0; i < used && ok; i++) {
        const trees_branch_note* change = &changes[i];
        if (!change->member) {
            const ulong number = numbers ? trees_thing_number(numbers, change->id) : 0;
            if (numbers && !number) continue;   // it went with what it was under
            ok = trees_put_byte(buffer, trees_structure_remove) && trees_put_id(buffer, change->id);
            if (numbers) trees_drop_thing(numbers, number);
            continue;
        }
        const ulong parent = zox_getv(zox_get_parent(world, change->member), ID);
        if (change->leaving) {
            ok = trees_put_byte(buffer, trees_structure_move) &&
                trees_put_id(buffer, change->id) && trees_put_id(buffer, parent) &&
                (!numbers || trees_number_thing(numbers, change->id, trees_thing_number(numbers, parent)));
        } else {
            ok = trees_put_byte(buffer, trees_structure_add) &&
                trees_encode_node(world, buffer, root, change->member, change->id, parent, closing);
            // The new node already carries its eligible fields.
            for (size_t j = trees_first_field(notes->fields, notes->count, change->id);
                j < notes->count && notes->fields[j].id == change->id; j++) {
                notes->fields[j].unchanged = 1;
            }
        }
    }
    free(changes);
    return ok;
}

// All that's noted as one write, in memory. Sorted first (trees_sort_notes). Nothing to say leaves the buffer empty
byte trees_encode_changes(ecs* world, trees_buffer* buffer, entity root, trees_notes* notes, byte closing) {
    trees_buffer structure = { .form = buffer->form }, fields = { .form = buffer->form };
    byte ok = trees_encode_structure(world, root, &structure, notes, closing) &&
        trees_encode_fields(world, root, &fields, notes->fields, notes->count, closing);
    if (ok && structure.length && fields.length) {
        ok = trees_patch_header(buffer, trees_patch_transaction) &&
            trees_put_size(buffer, structure.length);
    }
    ok = ok && (!structure.length || trees_put(buffer, structure.data, structure.length)) &&
        (!fields.length || trees_put(buffer, fields.data, fields.length));
    free(structure.data);
    free(fields.data);
    return ok;
}

// what was noted is written, but for what the root's detail left out: it waits. sorted: how many there were as it was written
void trees_notes_written(
    ecs* world, trees_notes* notes, entity root, const trees_form* form, size_t sorted, byte closing)
{
    notes->overflow = 0;
    notes->branch_count = 0;
    size_t pending = 0;
    for (size_t i = 0; i < notes->count; i++) {
        trees_field_note field = notes->fields[i];
        if (i && i < sorted && !trees_field_order(&notes->fields[i - 1], &field)) continue;
        if (i >= sorted || (!closing && trees_root(world, field.member, form->root) == root &&
            zox_alive(field.definition) && zox_has_id(field.definition, form->tag) &&
            !trees_definition_eligible(world, form, root, field.definition, 0))) {
            field.unchanged = 0;
            notes->fields[pending++] = field;
        }
    }
    notes->count = pending;
}
