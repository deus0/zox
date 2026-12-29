// Why a tree can't be written, in plain words: which member, of what, and what's wrong with it. Asked for once a write
//  failed (the writers only say no), it looks for what they refuse (src/_/trees)

static const char* save_why_name(ecs* world, entity e) {
    const ZoxName* name = zox_get(e, ZoxName);
    const char* called = name && name->value ? name->value : zox_get_name(e);
    return called ? called : "something with no name";
}

// a prefab or a definition is written by its path: it needs a name (zox_set_persistent_name), the whole 255 at most
static const char* save_why_path(ecs* world, entity e) {
    if (!zox_get_name(e)) return "has no name to save it by";
    char* path = zox_get_namespace(e);
    const byte fits = path && strlen(path) <= UINT8_MAX;
    zox_free(path);
    return fits ? NULL : "has too long a path";
}

static byte save_why_member(ecs* world, entity root, entity member, char* why, size_t size) {
    const trees_form form = save_file_form();
    const char* called = save_why_name(world, member);
    const entity base = zox_getp(world, member);
    if (base) {
        const char* wrong = !zox_is_prefab(base) ? "isn't a prefab" :
            zox_has_multiple_prefab_bases(world, member) ? "is one of two" : save_why_path(world, base);
        if (wrong) {
            snprintf(why, size, "[%s]: what it's made from [%s] %s", called, save_why_name(world, base), wrong);
            return 1;
        }
    }
    const entity parent_defaults = member == root || zox_get_link(world, member, SavePrefabSource) ? 0 :
        trees_defaults(world, &form, zox_get_parent(world, member));
    if (parent_defaults && trees_unmarked_slot(world, member, base, parent_defaults)) {
        snprintf(why, size, "[%s]: a slot of its prefab's that isn't marked as saved", called);
        return 1;
    }
    byte found = 0;
    iter definitions = zox_each(world, Saved);
    while (zox_each_next(definitions)) {
        for (int i = 0; i < definitions.count && !found; i++) {
            const entity definition = definitions.entities[i];
            const char* wrong = save_why_path(world, definition);
            if (wrong && zox_has_id(member, definition)) {
                snprintf(why, size, "[%s]: its [%s] %s", called, save_why_name(world, definition), wrong);
                found = 1;
            }
            int index = 0;
            for (entity target; !found && zox_has(definition, SavedLink) &&
                (target = trees_next_link(world, &form, member, definition, &index)); )
            {
                const ID* id = zox_get(target, ID);
                if (!id || !id->value) {
                    snprintf(why, size, "[%s]: its [%s] to [%s], which has no ID", called, save_why_name(world, definition),
                        save_why_name(world, target));
                    found = 1;
                }
            }
        }
    }
    return found;
}

static byte save_why_tree(ecs* world, entity root, entity member, char* why, size_t size) {
    const ID* id = zox_get(member, ID);
    if (!id || !id->value || zox_is_prefab(member) || (member != root && zox_has(member, Saver))) return 0;
    if (save_why_member(world, root, member, why, size)) return 1;
    byte found = 0;
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count && !found; i++) {
            found = save_why_tree(world, root, children.entities[i], why, size);
        }
    }
    return found;
}

// why root's journal doesn't write; 0: nothing in its tree, its file then (errno)
byte save_journal_why(ecs* world, entity root, char* why, size_t size) {
    const SaveJournal* journal = zox_get(root, SaveJournal);
    if (journal && journal->value && journal->value->committed && journal->value->notes.overflow) {
        snprintf(why, size, "no memory was left to keep its changes");
        return 1;
    }
    if (save_journal_identifying(world, root)) {
        snprintf(why, size, "something of its still waits for its ID");
        return 1;
    }
    return save_why_tree(world, root, root, why, size);
}
