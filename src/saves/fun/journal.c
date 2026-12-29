// Queue metadata only. Values remain in their owning entities until serialization.
// save_journal_trace: each newly queued field logged (its member, its prefab, the field), to find what writes
//  (player_game_saves sets it while it stands still, a grown journal names its cause)
byte save_journal_trace = 0;

static inline const char* save_journal_name(ecs* world, entity e) {
    const char* name = zox_valid(e) && zox_alive(e) ? ecs_get_name(world, e) : NULL;
    return name ? name : "-";
}

static byte save_journal_dirty(ecs* world, entity member, entity definition) {
    const entity root = save_tree_owner(world, member);
    if (!root || definition == zox_id(ID) || !zox_alive(definition) ||
        !zox_has(definition, Saved)) return 0;
    const SaveJournal* journal = zox_get(root, SaveJournal);
    if (!journal || !journal->value) return 0;
    save_journal_state* state = journal->value;
    const size_t before = state->notes.count;
    const byte lost = state->notes.overflow;
    zox_add(root, SaveDirty);
    if (!trees_note_field(world, &state->notes, member, definition)) {
        if (!lost) zox_logw("Could not queue changes for Saver [%llu]", (unsigned long long) root);
        return 0;
    }
    if (save_journal_trace && state->notes.count != before) {
        zox_log("[journal] queued [%s] of [%llu] (prefab [%s], parent [%s])", save_journal_name(world, definition),
            (unsigned long long) member, save_journal_name(world, zox_getp(world, member)),
            save_journal_name(world, zox_get_parent(world, member)));
    }
    return 1;
}

// a member's saved value changed where no set tells it (physics moves a character without one): saves alone told,
//  not every observer of the component (a set reads as a placement: xr's view snapped to its body)
//  - main thread, a writable world (its journal's pending list)
byte save_member_changed(ecs* world, entity member, entity definition) {
    return save_journal_dirty(world, member, definition);
}

static void save_journal_field_changed(iter* it) {
    zox_sys_world();
    const entity definition = zox_has_id_flag(it->event_id, PAIR) ?
        zox_pair_first(world, it->event_id) : it->event_id;
    for (int i = 0; i < it->count; i++) {
        save_journal_dirty(world, it->entities[i], definition);
    }
}

static void save_journal_queue_detail(ecs* world, entity member, byte previous, byte detail) {
    const ID* identity = zox_get(member, ID);
    if (!identity || !identity->value || zox_is_prefab(member)) return;
    const entity base = zox_getp(world, member);
    iter definitions = zox_each(world, Saved);
    while (zox_each_next(definitions)) {
        for (int i = 0; i < definitions.count; i++) {
            const entity definition = definitions.entities[i];
            const byte minimum = save_detail_level(world, definition);
            if (minimum <= previous || minimum > detail) continue;
            const entity field = zox_has(definition, SavedLink) ? zox_relationship_pattern(definition) : definition;
            if (zox_has_id(member, field) ||
                (base && zox_copies_from_prefab(world, definition) && zox_has_id(base, field))) {
                save_journal_dirty(world, member, definition);
            }
        }
    }
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (!zox_has(child, Saver)) save_journal_queue_detail(world, child, previous, detail);
        }
    }
}

static void save_journal_detail_changed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity root = it->entities[i];
        const SaveJournal* journal = zox_get(root, SaveJournal);
        if (!journal || !journal->value) continue;
        save_journal_state* state = journal->value;
        const byte previous = state->detail;
        state->detail = it->event == EcsOnRemove ? 0 : save_detail_level(world, root);
        if (state->committed && state->detail > previous) {
            save_journal_queue_detail(world, root, previous, state->detail);
        }
        if (it->event != EcsOnRemove && state->notes.count) zox_add(root, SaveDirty);
    }
}

static void save_journal_watch(ecs* world, entity definition) {
    if (definition == zox_id(ID) || zox_has(definition, SaveWatched)) return;
    const byte link = zox_has(definition, SavedLink);
    const entity event = link || !zox_component_size(world, definition) ? EcsOnAdd : EcsOnSet;
    const entity term = link ? zox_relationship_pattern(definition) : definition;
    if (zox_observe_id_changes(world, term, event, save_journal_field_changed)) {
        zox_add(definition, SaveWatched);
    }
}

static entity save_journal_unwatched(ecs* world) {
    iter definitions = zox_each(world, Saved);
    while (zox_each_next(definitions)) {
        for (int i = 0; i < definitions.count; i++) {
            const entity definition = definitions.entities[i];
            if (definition == zox_id(ID) || zox_has(definition, SaveWatched)) continue;
            zox_children_end(definitions);
            return definition;
        }
    }
    return 0;
}

static byte save_journal_watch_all(ecs* world) {
    for (entity definition; (definition = save_journal_unwatched(world)); ) {
        save_journal_watch(world, definition);
        if (!zox_has(definition, SaveWatched)) return 0;
    }
    return 1;
}

// Begin owning a new journal. Exclusive creation prevents overwriting an existing save.
byte save_journal_bind(ecs* world, entity root, const char* path) {
    if (!path || !*path || !zox_world_writable(world) || !root || save_tree_owner(world, root) != root ||
        zox_has(root, SaveJournal) || zox_has(root, FileLink)) return 0;
    if (!save_journal_watch_all(world)) return 0;
    save_journal_state* state = calloc(1, sizeof(*state));
    if (!state) return 0;
    state->detail = save_detail_level(world, root);
    FILE* file = save_journal_open_managed(path, 1);
    if (!file) {
        free(state);
        return 0;
    }
    zox_setv(root, FileLink, file);
    zox_setv(root, SaveJournal, state);
    zox_add(root, SaveDirty);
    return 1;
}

typedef struct {
    FILE* file;
    save_journal_state* state;
    long snapshot;
} save_journal_opening;

// Load mutually linked journals together, publishing Loaded only after all
// identities, links and file ownership have been established.
byte save_journal_load_many(ecs* world, const char* const* paths, size_t count, entity* roots) {
    if (!count) return 1;
    if (!roots || count > SIZE_MAX / sizeof(save_journal_opening)) return 0;
    memset(roots, 0, count * sizeof(*roots));
    if (!paths || !zox_world_writable(world) || !save_journal_watch_all(world)) return 0;
    save_journal_opening* opening = calloc(count, sizeof(*opening));
    if (!opening) return 0;
    trees_replay_links links = { 0 };
    const trees_form form = save_file_form();
    byte ok = 1;
    for (size_t i = 0; i < count && ok; i++) {
        save_journal_opening* entry = &opening[i];
        if (paths[i] && *paths[i]) entry->file = save_journal_open_managed(paths[i], 0);
        entry->state = calloc(1, sizeof(*entry->state));
        ok = entry->file && entry->state;
        if (ok) {
            roots[i] = save_tree_read_prefix(world, entry->file,
                &entry->state->committed, &entry->snapshot, &links);
            ok = roots[i] != 0;
        }
    }
    ok = ok && trees_replay_links_resolve(world, &links, &form);
    free(links.records);
    for (size_t i = 0; i < count && ok; i++) {
        save_journal_opening* entry = &opening[i];
        const long end = ftell(entry->file);
        const long committed = entry->state->committed;
        ok = end == committed ? fseek(entry->file, end, SEEK_SET) == 0 :
            end > committed && save_frame_discard_tail(entry->file, committed);
    }
    for (size_t i = 0; i < count; i++) {
        save_journal_opening* entry = &opening[i];
        if (ok) {
            if (entry->snapshot > 0 && entry->state->committed > entry->snapshot) {
                save_tree_rewrite_journal(world, roots[i], paths[i], &entry->file, &entry->state->committed, 0);
            }
            zox_setv(roots[i], FileLink, entry->file);
            zox_setv(roots[i], SaveJournal, entry->state);
        } else {
            if (roots[i]) zox_delete(roots[i]);
            roots[i] = 0;
            if (entry->file) fclose(entry->file);
            free(entry->state);
        }
    }
    free(opening);
    if (ok) {
        for (size_t i = 0; i < count; i++) save_tree_publish_loaded(world, roots[i]);
    }
    return ok;
}

entity save_journal_load(ecs* world, const char* path) {
    entity root = 0;
    save_journal_load_many(world, &path, 1, &root);
    return root;
}

static byte save_journal_write_pending(
    ecs* world, entity root, FILE* file, save_journal_state* state, byte closing)
{
    trees_buffer buffer = { .form = save_file_form() };
    const byte ok = trees_encode_changes(world, &buffer, root, &state->notes, closing) &&
        (!buffer.length || save_frame_write(file, buffer.data, buffer.length));
    free(buffer.data);
    return ok;
}

byte save_journal_why(ecs* world, entity root, char* why, size_t size);    // why.c

static byte save_journal_flush_detail(
    ecs* world, entity root, FILE* file, save_journal_state* state, byte closing)
{
    if (!file || !state || (state->committed && state->notes.overflow)) return 0;
    if (state->failed) {
        clearerr(file);
        if (!save_frame_discard_tail(file, state->committed)) return 0;
    }
    errno = 0;
    const size_t count = state->notes.count;
    trees_sort_notes(&state->notes);
    const byte written = state->committed ? save_journal_compare(world, root, file, state, closing) &&
        save_journal_write_pending(world, root, file, state, closing) :
        save_tree_write_detail(world, root, file, closing);
    const long end = written ? ftell(file) : -1;
    byte synced = 1;
    if (end > state->committed) {
#ifdef zox_tests
        const double sync_start = get_time_ms();
#endif
        synced = save_tree_sync(file);
#ifdef zox_tests
        state->sync_ms += get_time_ms() - sync_start;
#endif
    }
    if (end < state->committed || !synced) {
        if (!state->failed) {
            char why[256];
            const int error = errno;     // write, flush or sync set it (0 before them)
            zox_logw("[saves] a journal of [%s] couldn't be written, it's tried again: %s", zox_getn(root),
                save_journal_why(world, root, why, sizeof(why)) ? why : error ? strerror(error) : "its file failed");
            errno = error;
        }
        state->failed = 1;
        return 0;
    }
    state->committed = end;
    state->failed = 0;
    const trees_form form = save_file_form();
    trees_notes_written(world, &state->notes, root, &form, count, closing);
    return 1;
}

static byte save_journal_flush(ecs* world, entity root, FILE* file, save_journal_state* state) {
    return save_journal_flush_detail(world, root, file, state, 0);
}

// writes a root's pending changes now: a disabled one's journal, that save_journal_system passes by
byte save_journal_flush_now(ecs* world, entity root) {
    const SaveJournal* journal = zox_get(root, SaveJournal);
    const FileLink* file = zox_get(root, FileLink);
    if (!journal || !file || !save_journal_flush(world, root, file->value, journal->value)) return 0;
    zox_remove(root, SaveDirty);
    return 1;
}

static byte save_journal_finish(ecs* world, entity root) {
    const SaveJournal* journal = zox_get(root, SaveJournal);
    const FileLink* file = zox_get(root, FileLink);
    return journal && file && save_journal_flush_detail(world, root, file->value, journal->value, 1);
}

static byte save_journal_finish_roots(ecs* world, entity subtree) {
    byte saved = 1;
    iter journals = zox_each(world, SaveJournal);
    while (zox_each_next(journals)) {
        for (int i = 0; i < journals.count; i++) {
            const entity root = journals.entities[i];
            if (subtree) {
                entity ancestor = root;
                while (ancestor && ancestor != subtree) ancestor = zox_get_parent(world, ancestor);
                if (!ancestor) continue;
            }
            if (!save_journal_finish(world, root)) {
                zox_logw("Could not flush journal for Saver %llu", (unsigned long long) root);
                saved = 0;
            }
        }
    }
    return saved;
}

// a member under root still waiting for its ID (SaveIdentify): unsaved yet, the tree isn't complete
//  - the waiting ones, iterated (usually none): no table
byte save_journal_identifying(ecs* world, entity root) {
    byte waiting = 0;
    iter it = zox_each_id(world, zox_id(SaveIdentify));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count && !waiting; i++) {
            entity e = it.entities[i];
            while (e && e != root && !zox_is_prefab(e)) e = zox_get_parent(world, e);
            waiting = e == root;
        }
    }
    return waiting;
}

// On failure the caller retains the live tree and its pending changes.
//  - a tree with a member waiting for its ID fails (that member would be lost): its caller tries again
byte save_journal_unload(ecs* world, entity root) {
    if (!root || !zox_world_writable(world) || save_tree_owner(world, root) != root ||
        !zox_has(root, SaveJournal) || save_journal_identifying(world, root) ||
        !save_journal_finish_roots(world, root)) return 0;
    zox_delete(root);
    return 1;
}

// Called before world destruction, while all components are still accessible.
byte save_journal_shutdown(ecs* world) {
    return zox_world_writable(world) && save_journal_finish_roots(world, 0);
}
