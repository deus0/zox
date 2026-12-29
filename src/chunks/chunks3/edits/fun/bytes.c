// Edits of one place as bytes, the same in a file and as they're sent
//  - [version][the place, 3 numbers][how many kinds][each: its ID's length and letters][how many edits]
//    [each: position 3, its kind + 1 or 0 air, what more it has, then that]
//  - a block goes by its ID (block_id_of), said once: its number in the realm may be another on the other side, or the next time
#define chunk_edits_version 1
#define chunk_edits_most 2048       // in one: an entry of a connection's journal has room for 64 kB
#define chunk_edits_kinds 255
enum { chunk_edit_has_data = 1, chunk_edit_has_placer = 2, chunk_edit_has_active = 4, chunk_edit_has_waits = 8, chunk_edit_has_known = 15 };

static ulong chunk_edits_zigzag(int value) {
    return ((uint) value << 1) ^ (uint) (value >> 31);
}

static int chunk_edits_unzigzag(ulong bits) {
    return (int) ((uint) bits >> 1) ^ -(int) (bits & 1);
}

static byte chunk_edits_put_place(trees_buffer* to, int3 place) {
    return trees_put_number(to, chunk_edits_zigzag(place.x)) && trees_put_number(to, chunk_edits_zigzag(place.y)) &&
        trees_put_number(to, chunk_edits_zigzag(place.z));
}

static byte chunk_edits_take_place(trees_cursor* from, int3* place) {
    ulong x, y, z;
    if (!trees_take_number(from, &x) || !trees_take_number(from, &y) || !trees_take_number(from, &z)) {
        return 0;
    }
    *place = (int3) { chunk_edits_unzigzag(x), chunk_edits_unzigzag(y), chunk_edits_unzigzag(z) };
    return 1;
}

static int chunk_edits_kind(const entity* kinds, int count, entity block) {
    int kind = 0;
    while (kind < count && kinds[kind] != block) {
        kind++;
    }
    return kind;
}

static byte chunk_edits_put_one(trees_buffer* to, const ChunkEdit* edit, byte kind) {
    const byte values[] = { edit->data, edit->placer, edit->active };
    byte has = edit->state & chunk_edit_waits ? chunk_edit_has_waits : 0;
    for (byte i = 0; i < 3; i++) {
        has |= values[i] ? 1 << i : 0;
    }
    byte ok = trees_put_byte(to, edit->position.x) && trees_put_byte(to, edit->position.y) && trees_put_byte(to, edit->position.z) &&
        trees_put_byte(to, kind) && trees_put_byte(to, has);
    for (byte i = 0; i < 3; i++) {
        ok = ok && (!values[i] || trees_put_byte(to, values[i]));
    }
    return ok;
}

// how many went in, from the first: the rest go in another. 0 if there's no memory
int chunk_edits_write(ecs* world, trees_buffer* to, int3 place, const ChunkEdit* edits, int count) {
    entity kinds[chunk_edits_kinds];
    int kinds_count = 0, went = 0;
    for (; went < count && went < chunk_edits_most; went++) {
        const entity block = edits[went].block;
        if (!block || chunk_edits_kind(kinds, kinds_count, block) < kinds_count) {
            continue;
        }
        if (kinds_count == chunk_edits_kinds) {
            break;
        }
        kinds[kinds_count++] = block;
    }
    byte ok = trees_put_byte(to, chunk_edits_version) && chunk_edits_put_place(to, place) && trees_put_byte(to, kinds_count);
    for (int i = 0; i < kinds_count; i++) {
        const char* id = zox_valid(kinds[i]) && zox_get_name(kinds[i]) ? zox_get_name(kinds[i]) : "";
        const size_t length = strlen(id) < block_id_max ? strlen(id) : 0;
        ok = ok && trees_put_byte(to, length) && trees_put(to, id, length);
    }
    ok = ok && trees_put_number(to, went);
    for (int i = 0; i < went; i++) {
        ok = ok && chunk_edits_put_one(to, &edits[i], edits[i].block ? 1 + chunk_edits_kind(kinds, kinds_count, edits[i].block) : 0);
    }
    return ok ? went : 0;
}

// a realm's block by its ID, 0 if it has none of it
static entity chunk_edits_block(ecs* world, const BlockLinks* blocks, const byte* id, int length) {
    for (int i = 0; blocks && length && i < blocks->length; i++) {
        const char* name = zox_valid(blocks->value[i]) ? zox_get_name(blocks->value[i]) : NULL;
        if (name && strlen(name) == (size_t) length && !memcmp(name, id, length)) {
            return blocks->value[i];
        }
    }
    return 0;
}

static byte chunk_edits_take_one(trees_cursor* from, int length, ChunkEdit* edit, byte* kind) {
    const byte* fixed = trees_take(from, 5);
    if (!fixed || fixed[0] >= length || fixed[1] >= length || fixed[2] >= length || fixed[4] & ~chunk_edit_has_known) {
        return 0;
    }
    byte values[3] = { 0 };
    for (byte i = 0; i < 3; i++) {
        const byte* value = fixed[4] & 1 << i ? trees_take(from, 1) : &values[i];
        if (!value) {
            return 0;
        }
        values[i] = *value;
    }
    *kind = fixed[3];
    *edit = (ChunkEdit) { .position = { fixed[0], fixed[1], fixed[2] }, .data = values[0], .placer = values[1], .active = values[2],
        .state = fixed[4] & chunk_edit_has_waits ? chunk_edit_waits : 0 };
    return 1;
}

// edits read from bytes, each added to edits: 0 if they can't be, and nothing's to be made of what was
//  - length: of a chunk's side. blocks: the realm's
//  - unknown: how many were of blocks the realm hasn't. Those are left out
byte chunk_edits_read(ecs* world, trees_cursor* from, const BlockLinks* blocks, int length, int3* place, ChunkEdits* edits, int* unknown) {
    const byte* version = trees_take(from, 1);
    const byte* count = version && *version == chunk_edits_version && chunk_edits_take_place(from, place) ? trees_take(from, 1) : NULL;
    if (!count) {
        return 0;
    }
    entity kinds[chunk_edits_kinds];
    for (int i = 0; i < *count; i++) {
        const byte* size = trees_take(from, 1);
        const byte* id = size ? trees_take(from, *size) : NULL;
        if (!id) {
            return 0;
        }
        kinds[i] = chunk_edits_block(world, blocks, id, *size);
    }
    ulong many;
    if (!trees_take_number(from, &many) || many > chunk_edits_most) {
        return 0;
    }
    for (ulong i = 0; i < many; i++) {
        ChunkEdit edit;
        byte kind;
        if (!chunk_edits_take_one(from, length, &edit, &kind) || kind > *count) {
            return 0;
        }
        edit.block = kind ? kinds[kind - 1] : 0;
        if (kind && !edit.block) {
            (*unknown)++;
        } else {
            add_to_ChunkEdits(edits, edit);     // a block is there once, as it was kept
        }
    }
    return !from->remaining;
}
