// The running program given what a module's new build registers: only what differs from its last build's, each as its
//  import would have. A changed system is the same entity, so its place in its phase stays; a new one is last in its
typedef struct {
    char text[1024];
    int length;
    int count;
} library_changes;

static void add_library_change(library_changes* changes, char sign, const char* what, const char* name) {
    changes->count++;
    if (changes->length < (int) sizeof(changes->text) - 1) {
        changes->length += snprintf(changes->text + changes->length, sizeof(changes->text) - changes->length, " %c%s [%s]", sign, what, name);
    }
}

static byte is_library_record_alike(const library_record* a, const library_record* b) {
    return a->type == b->type && a->module == b->module && !strcmp(a->name, b->name);
}

static byte is_library_record_same(const library_record* a, const library_record* b) {
    return a->on == b->on && a->flags == b->flags && !strcmp(a->expr ? a->expr : "", b->expr ? b->expr : "");
}

// how many are the same one's, all the same if with is_library_record_same
static int count_library_records(const library_registers* registers, const library_record* like, byte same) {
    int count = 0;
    for (int i = 0; i < registers->count; i++) {
        count += is_library_record_alike(&registers->records[i], like) && (!same || is_library_record_same(&registers->records[i], like));
    }
    return count;
}

static byte is_first_library_record(const library_registers* registers, int index) {
    for (int i = 0; i < index; i++) {
        if (is_library_record_alike(&registers->records[i], &registers->records[index])) {
            return 0;
        }
    }
    return 1;
}

// a system's id as its code has it (zox_id)
static entity* find_library_system_id(const char* name) {
    char symbol[160];
    snprintf(symbol, sizeof(symbol), "FLECS_ID%sID_", name);
    return dlsym(dlopen(NULL, RTLD_NOW), symbol);      // the program's, or the first build's that had it
}

static void remove_library_system(ecs* world, const library_record* record) {
    const entity e = zox_lookup_child(world, record->module, record->name);
    for (int i = 0; i < zox_systems_count; i++) {
        if (zox_systems[i] == e) {
            zox_systems[i] = zox_systems[--zox_systems_count];
        }
    }
    zox_delete_safe(e);
    entity* id = find_library_system_id(record->name);
    if (id) {
        *id = 0;
    }
}

static void set_library_system(ecs* world, const library_record* record) {
    const entity old = zox_lookup_child(world, record->module, record->name);
    const byte disabled = old && zox_has_id(old, EcsDisabled);
    if (old) {
        ecs_clear(world, old);
    }
    const entity e = ecs_system_init(world, &(ecs_system_desc_t) {
        .entity = zox_system_entity(world, old, record->name, record->on),
        .query.expr = record->expr,
        .callback = record->callback,
        .multi_threaded = record->flags & 1,
        .immediate = record->flags >> 1 & 1,
        .ctx = record->ctx
    });
    if (disabled) {
        zox_add_id(e, EcsDisabled);
    }
    if (!old) {
        zox_system_on_new(world, e);
    }
    entity* id = find_library_system_id(record->name);
    if (id) {
        *id = e;
    }
}

// observers of a function share its name: all of its are made again if one differs
static void set_library_observers(ecs* world, const library_record* record, const library_registers* after) {
    entity old[32];
    int count = 0;
    iter it = zox_each_id(world, EcsObserver);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            const char* name = zox_get_name(e);
            if (count < 32 && name && !strcmp(name, record->name) && zox_get_link_internal(world, e, EcsChildOf) == record->module) {
                old[count++] = e;
            }
        }
    }
    for (int i = 0; i < count; i++) {
        zox_delete(old[i]);
    }
    for (int i = 0; i < after->count; i++) {
        const library_record* a = &after->records[i];
        if (is_library_record_alike(a, record)) {
            zox_observer_internal(world, a->literal, a->callback, a->on, a->expr, a->flags, __FILE__, __LINE__);
        }
    }
}

static zox_tst* find_library_test(zox_tst* tests, int count, const char* name) {
    for (int i = 0; i < count; i++) {
        if (!strcmp(tests[i].name, name)) {
            return &tests[i];
        }
    }
    return NULL;
}

static void remove_library_test(zox_tst* test) {
    memmove(test, test + 1, sizeof(zox_tst) * (size_t) (zox_tsts + --zox_tsts_count - test));
    // the one running
    zox_tst_active -= zox_tst_active > test;
    zox_tst_selected -= zox_tst_selected > test;
}

// a test's as the new build has it, but for what another module gave it since (zox_tst_set_setup_default)
static byte set_library_test(zox_tst* test, const zox_tst* before, const zox_tst* after) {
    const zox_tst was = *test;
    ulong *now = (ulong*) test, *old = (ulong*) before, *new = (ulong*) after;
    for (size_t i = 0; i < sizeof(zox_tst) / sizeof(ulong); i++) {
        now[i] = now[i] == old[i] ? new[i] : now[i];
    }
    return was.timeout != test->timeout || !was.setup != !test->setup || !was.fixture != !test->fixture
        || memcmp(&was.menus, &test->menus, (size_t) (&test->vulkan + 1 - &test->menus));
}

static void apply_library_tests(library_registers* before, library_registers* after, library_changes* changes) {
    for (int i = 0; i < before->tests_count; i++) {
        zox_tst* test = find_library_test(zox_tsts, zox_tsts_count, before->tests[i].name);
        zox_tst* next = find_library_test(after->tests, after->tests_count, before->tests[i].name);
        if (test && !next) {
            add_library_change(changes, '-', "test", before->tests[i].name);
            remove_library_test(test);
        } else if (test && set_library_test(test, &before->tests[i], next)) {
            add_library_change(changes, '~', "test", next->name);
        }
    }
    for (int i = 0; i < after->tests_count; i++) {
        if (!find_library_test(before->tests, before->tests_count, after->tests[i].name) && zox_tsts_count < zox_tsts_max) {
            zox_tsts[zox_tsts_count++] = after->tests[i];
            add_library_change(changes, '+', "test", after->tests[i].name);
        }
    }
}

// made in its module, as an import does
static void set_library_record(ecs* world, const library_record* record, const library_registers* after) {
    const entity scope = ecs_set_scope(world, record->module);
    if (record->type == library_record_system) {
        set_library_system(world, record);
    } else {
        set_library_observers(world, record, after);
    }
    ecs_set_scope(world, scope);
}

// 0 if a module in it is new or gone: that's a restart
static byte apply_library_registers(ecs* world, const char* module, library_registers* before, library_registers* after) {
    library_changes changes = { 0 };
    byte whole = 1;
    for (int i = 0; i < before->count; i++) {
        const library_record* record = &before->records[i];
        if (count_library_records(after, record, 0) || !is_first_library_record(before, i)) {
            continue;
        }
        if (record->type == library_record_system) {
            add_library_change(&changes, '-', "system", record->name);
            remove_library_system(world, record);
        } else if (record->type == library_record_observer) {
            add_library_change(&changes, '-', "observer", record->name);
            set_library_record(world, record, after);
        } else {
            whole = 0;
        }
    }
    for (int i = 0; i < after->count; i++) {
        const library_record* record = &after->records[i];
        if (!zox_valid(record->module) && record->type != library_record_import) {
            continue;       // in a new module
        }
        const int old = count_library_records(before, record, 0);
        const char sign = old ? '~' : '+';
        if (record->type == library_record_system) {
            if (!count_library_records(before, record, 1)) {
                add_library_change(&changes, sign, "system", record->name);
                set_library_record(world, record, after);
            }
        } else if (record->type == library_record_import) {
            whole &= old != 0;
        } else if (is_first_library_record(after, i)) {
            byte same = old == count_library_records(after, record, 0);
            for (int j = i; j < after->count && same; j++) {
                const library_record* other = &after->records[j];
                same = !is_library_record_alike(other, record) || count_library_records(before, other, 1) == count_library_records(after, other, 1);
            }
            if (!same) {
                add_library_change(&changes, sign, "observer", record->name);
                set_library_record(world, record, after);
            }
        }
    }
    apply_library_tests(before, after, &changes);
    if (changes.count) {
        zox_log("+ [reload] [%s] registered [%i]:%s", module, changes.count, changes.text);
    }
    return whole;
}
