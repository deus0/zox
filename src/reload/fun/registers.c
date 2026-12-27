// What a module registers (systems, observers, tests), read by running its import in a copy of the program (fork): there
//  it writes down what it asks for, and all else it does (spawns, settings) ends with the copy
//  - the last build's and the new one's are read, what differs is what the running program changes (eve/registers.c)
#include <sys/resource.h>

enum { library_records_max = 1024, library_reading_seconds = 20 };
enum { library_record_system = 1, library_record_observer, library_record_import };

typedef struct {
    byte type;
    char name[128];
    const char* literal;    // an observer's name, kept by pointer
    entity module;
    const char* expr;
    entity on;              // a system's phase, an observer's event
    uint flags;             // an observer's query, a system's: 1 threaded, 2 immediate
    void (*callback)(iter*);
    void* ctx;
} library_record;

typedef struct {
    byte done;
    void* library;          // the new build: its modules are those run
    int count;
    int tests_count;
    library_record records[library_records_max];
    zox_tst tests[zox_tsts_max];
} library_registers;

static library_registers* library_reading_of(ecs* world) {
    library_registers* registers = NULL;
    zox_each_begin(LibraryReading);
        registers = zox_getv(e, LibraryReading);
    zox_each_end();
    return registers;
}

static library_record* add_library_record(ecs* world, byte type, const char* name) {
    library_registers* registers = library_reading_of(world);
    if (registers->count == library_records_max) {
        _exit(1);
    }
    library_record* record = &registers->records[registers->count++];
    *record = (library_record) { .type = type, .module = ecs_get_scope(world) };
    snprintf(record->name, sizeof(record->name), "%s", name);
    return record;
}

// in the copy these are where flecs' and the wrappers' functions jump to
static entity record_library_system(ecs* world, const ecs_system_desc_t* desc) {
    library_record* record = add_library_record(world, library_record_system, zox_get_name(desc->entity));
    record->expr = desc->query.expr;
    record->on = zox_get_link_internal(world, desc->entity, EcsDependsOn);
    record->flags = desc->multi_threaded | desc->immediate << 1;
    record->callback = desc->callback;
    record->ctx = desc->ctx;
    return desc->entity;
}

static void record_library_observer(ecs* world, const char* name, void (*callback)(iter*), entity event, const char* expr,
    uint flags, const char* file, int line)
{
    (void) file, (void) line;
    library_record* record = add_library_record(world, library_record_observer, name);
    record->literal = name;
    record->expr = expr;
    record->on = event;
    record->flags = flags;
    record->callback = callback;
}

// a module in it: run if it's the new build's too, one of the engine's others is written down only
static entity record_library_import(ecs* world, void (*import)(ecs*), const char* name) {
    char symbol[160];
    snprintf(symbol, sizeof(symbol), "import_%s", name);        // zox_add_module's
    add_library_record(world, library_record_import, name);
    if (dlsym(library_reading_of(world)->library, symbol)) {
        const entity scope = ecs_set_scope(world, 0);
        import(world);
        ecs_set_scope(world, scope);
    }
    return 0;
}

// flecs won't have a prefab's children change once it has instances: a copy thrown away can (NULL: nothing wrong with it)
static char* let_prefab_change(const ecs* world, entity parent, entity owner) {
    (void) world, (void) parent, (void) owner;
    return NULL;
}

// what a copy logs, beside the library: kept if it didn't get to the end
static void library_log_path(ecs* world, entity e, char* path, size_t size) {
    snprintf(path, size, "%s.log", zox_get(e, LibraryPath)->value);
}

static void read_registers_in_copy(ecs* world, entity e, library_registers* registers, void (*import)(ecs*)) {
    const struct rlimit none = { 0, 0 };
    setrlimit(RLIMIT_CORE, &none);
    alarm(library_reading_seconds);
    char path[600];
    library_log_path(world, e, path, sizeof(path));
    const int file = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    dup2(file, STDOUT_FILENO);
    dup2(file, STDERR_FILENO);
    // a phase is added to what a system has, so none have one. A system that ran once and deleted itself is made again by
    //  its old id, so whatever has that now goes
    for (int i = 0; i < zox_systems_count; i++) {
        const entity now = ecs_get_alive(world, (uint) zox_systems[i]);
        if (now == zox_systems[i]) {
            zox_remove_id(now, zox_relationship_pattern(EcsDependsOn));
        } else {
            zox_delete_safe(now);
            ecs_make_alive(world, zox_systems[i]);
        }
    }
    // found from the functions they jump to. Not on the library's: its id may be one that had to go
    const entity reading = zox_new();
    zox_setv(reading, LibraryReading, registers);
    zox_tsts_count = 0;
    library_symbol from[] = {
        { "import", (byte*) ecs_import_c, 0 }, { "observer", (byte*) zox_observer_internal, 0 },
        { "prefab", dlsym(dlopen(NULL, RTLD_NOW), "flecs_validate_children"), 0 }, { "system", (byte*) ecs_system_init, 0 } };
    library_symbol to[] = {
        { "import", (byte*) record_library_import, 0 }, { "observer", (byte*) record_library_observer, 0 },
        { "prefab", (byte*) let_prefab_change, 0 }, { "system", (byte*) record_library_system, 0 } };
    if (jump_functions(&(library_symbols) { .list = from, .count = 4 }, &(library_symbols) { .list = to, .count = 4 }) != 4) {
        _exit(1);
    }
    import(world);
    registers->tests_count = zox_tsts_count;
    memcpy(registers->tests, zox_tsts, sizeof(zox_tst) * (size_t) zox_tsts_count);
    registers->done = 1;
}

static void dispose_library_registers(library_registers* registers) {
    if (registers) {
        munmap(registers, sizeof(*registers));
    }
}

// a build's (the program itself, a library), NULL if its import can't run a second time. e: the new build's entity
static library_registers* read_library_registers(ecs* world, entity e, void* build, void* library, const char* import) {
    void (*run)(ecs*) = (void (*)(ecs*)) dlsym(build, import);
    library_registers* registers = mmap(NULL, sizeof(*registers), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (!run || registers == MAP_FAILED) {
        return NULL;
    }
    registers->library = library;
    fflush(NULL);
    const int process = fork();
    if (!process) {
        read_registers_in_copy(world, e, registers, run);
        _exit(0);
    }
    if (process > 0) {
        waitpid(process, NULL, 0);
    }
    char path[600];
    library_log_path(world, e, path, sizeof(path));
    if (!registers->done) {
        zox_logw("[reload] a second run of [%s] did not end, its log is [%s]", import, path);
        dispose_library_registers(registers);
        return NULL;
    }
    unlink(path);
    return registers;
}
