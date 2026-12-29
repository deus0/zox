// The caller supplies changed definitions and owns a stream positioned at the committed end.
byte save_tree_append_fields(
    ecs* world, FILE* file, entity member, const entity* definitions, size_t count)
{
    const entity root = save_tree_owner(world, member);
    if (!file || !root || (count && !definitions)) return 0;
    trees_buffer buffer = { .form = save_file_form() };
    byte ok = 1;
    for (size_t i = 0; i < count && ok; i++) {
        const entity definition = definitions[i];
        if (definition == zox_id(ID) || !save_definition_at_lod(world, root, definition)) continue;
        if (!buffer.length) {
            ok = trees_patch_header(&buffer, trees_patch_fields) &&
                trees_put_id(&buffer, zox_getv(member, ID));
        }
        ok = ok && trees_write_definition(world, &buffer, member, definition, zox_getp(world, member), 1, 0);
    }
    if (ok && buffer.length) {
        ok = trees_put_byte(&buffer, trees_end) && save_frame_write(file, buffer.data, buffer.length);
    }
    free(buffer.data);
    return ok;
}

byte save_tree_append_branch(ecs* world, FILE* file, entity member) {
    const entity root = save_tree_owner(world, member);
    if (!file || !root || root == member) return 0;
    const ulong parent = zox_getv(zox_get_parent(world, member), ID);
    trees_buffer buffer = { .form = save_file_form() };
    const byte ok = trees_patch_header(&buffer, trees_patch_branch) &&
        trees_encode(world, &buffer, root, member, parent, 1, 0) &&
        save_frame_write(file, buffer.data, buffer.length);
    free(buffer.data);
    return ok;
}

// Used with the removed descendant's identity, which can outlive its ECS entity.
byte save_tree_append_removal(FILE* file, ulong id) {
    if (!file || !id) return 0;
    trees_buffer buffer = { .form = save_file_form() };
    const byte ok = trees_patch_header(&buffer, trees_patch_remove) &&
        trees_put_id(&buffer, id) && save_frame_write(file, buffer.data, buffer.length);
    free(buffer.data);
    return ok;
}
