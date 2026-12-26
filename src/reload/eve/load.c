// New builds taken in between two frames, all that came in one together: they may need each other's changes
typedef struct {
    entity e;
    void* handle;
    const char* module;
    entity old;             // its last build's, 0 if it's the program's own still
    void* was;              // that one, the program
    library_registers* before;
    library_registers* after;
} library_job;

// what a build knows of a module as text (bsh/devops/library.sh), in the program and in its library
static const char* library_text(void* handle, const char* what, const char* module) {
    char name[128];
    snprintf(name, sizeof(name), "zox_library_%s_%s", what, module);
    const char* text = dlsym(handle, name);
    return text ? text : "";
}

// the last build of a module opened, 0 if none was. The ones before it stay open, with no entity
static entity library_newest(ecs* world, const char* module) {
    entity newest = 0;
    zox_each_begin(LibraryHandle);
        if (!strcmp(dlsym(zox_getv(e, LibraryHandle), "zox_library_module"), module)) {
            newest = e;
        }
    zox_each_end();
    return newest;
}

// -1 if they can't be reached
static int library_replace(void* from, const library_symbols* new, const char* unit, const library_symbols* inlines) {
    library_symbols old = read_library_symbols(from, unit, STT_FUNC, inlines);
    const int count = jump_functions(&old, new);
    dispose_library_symbols(&old);
    return count;
}

// opened and like the program's: 0, and a line saying why, if it can't be taken
static byte open_library(ecs* world, library_job* job, void* program) {
    const char* path = zox_get(job->e, LibraryPath)->value;
    // global: what it adds (a new variable) is there for the next build of it. Its own names come first in it
    void* handle = dlopen(path, RTLD_NOW | RTLD_GLOBAL);
    if (!handle) {
        zox_loge("[reload] refused, it does not open (is the program built with --reload?): %s", dlerror());
        return 0;
    }
    job->handle = handle;
    const char* module = dlsym(handle, "zox_library_module");
    if (!module || !library_text(program, "components", module)[0]) {
        zox_loge("[reload] refused [%s], the program has no such module, or wasn't built with --reload", module ? module : path);
        return 0;
    }
    if (strcmp(library_text(program, "components", module), library_text(handle, "components", module))) {
        zox_loge("[reload] [%s] refused, its components changed (a field, one added or gone), that needs a restart", module);
        return 0;
    }
    job->module = module;
    job->old = library_newest(world, module);
    job->was = job->old ? zox_getv(job->old, LibraryHandle) : program;
    return 1;
}

// the program's functions jump to its, and the last build's: what it put somewhere is its own. Those before it jump to
//  it already. The other modules' last builds have copies of its inline functions
static void take_library(ecs* world, library_job* job, void* program, const char* unit) {
    library_symbols new = read_library_symbols(job->handle, unit, STT_FUNC, NULL);
    library_symbols inlines = read_library_inlines(job->handle);
    const int count = library_replace(program, &new, unit, &inlines);
    byte reached = count >= 0;
    zox_each_begin(LibraryHandle);
        reached &= library_replace(zox_getv(e, LibraryHandle), &new, e == job->old ? unit : "", &inlines) >= 0;
    zox_each_end();
    if (reached) {
        zox_log("+ [reload] [%s] loaded, [%i] functions", job->module, count);
    } else {
        zox_loge("[reload] [%s] stale: its functions can't be reached, that needs a restart", job->module);
    }
    dispose_library_symbols(&inlines);
    dispose_library_symbols(&new);
}

static void load_libraries(ecs* world, void* ctx) {
    (void) ctx;
    const double began = get_time_ms();
    void* program = dlopen(NULL, RTLD_NOW);
    library_job* jobs = NULL;
    int count = 0;
    zox_each_begin(LibraryPath);
        if (!zox_has(e, LibraryHandle)) {
            jobs = realloc(jobs, sizeof(library_job) * (size_t) (count + 1));
            jobs[count++] = (library_job) { .e = e };
        }
    zox_each_end();
    char first[512] = "";
    if (count) {
        snprintf(first, sizeof(first), "%s", zox_get(jobs[0].e, LibraryPath)->value);
    }
    byte taken = 1;
    for (int i = 0; i < count; i++) {
        taken &= open_library(world, &jobs[i], program);
    }
    for (int i = 0; i < count && !taken; i++) {
        if (jobs[i].handle) {
            dlclose(jobs[i].handle);
        }
        zox_delete(jobs[i].e);
    }
    char unit[128];
    // both read before any function jumps: the last build's import is still its own
    for (int i = 0; i < count && taken; i++) {
        library_job* job = &jobs[i];
        snprintf(unit, sizeof(unit), "%s.c", job->module);
        copy_statics(job->was, job->handle, unit);
        const char* import = library_text(job->handle, "import", job->module);
        if (import[0]) {
            job->before = read_library_registers(world, job->e, job->was, job->handle, import);
            job->after = read_library_registers(world, job->e, job->handle, job->handle, import);
        }
    }
    for (int i = 0; i < count && taken; i++) {
        snprintf(unit, sizeof(unit), "%s.c", jobs[i].module);
        take_library(world, &jobs[i], program, unit);
    }
    for (int i = 0; i < count && taken; i++) {
        library_job* job = &jobs[i];
        if (library_text(job->handle, "import", job->module)[0]
            && (!job->before || !job->after || !apply_library_registers(world, job->module, job->before, job->after))) {
            zox_logw("[reload] [%s] stale: what it registers (systems, observers, tests) needs a restart", job->module);
        }
        if (strcmp(library_text(job->was, "others", job->module), library_text(job->handle, "others", job->module))) {
            zox_logw("[reload] [%s] stale: what else its _.c files do as it starts (a prefab, a launch argument) needs a restart", job->module);
        }
        dispose_library_registers(job->before);
        dispose_library_registers(job->after);
        if (job->old) {
            zox_delete(job->old);
        }
        zox_setv(job->e, LibraryHandle, job->handle);
    }
    // NOTE: bsh/devops/open_program.sh waits for this line by its first library
    if (count) {
        zox_log("+ [reload] took [%i] of [%i] in [%.1f] ms: %s", taken ? count : 0, count, get_time_ms() - began, first);
    }
    free(jobs);
}

static void library_load_event(iter* it) {
    ecs_run_post_frame(it->world, load_libraries, NULL);
}
