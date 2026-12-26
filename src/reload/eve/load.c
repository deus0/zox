// what a build knows of a module as text (bsh/devops/library.sh), in the program and in its library
static const char* library_text(void* handle, const char* what, const char* module) {
    char name[128];
    snprintf(name, sizeof(name), "zox_library_%s_%s", what, module);
    const char* text = dlsym(handle, name);
    return text ? text : "";
}

// the last build of a module opened, the program itself if none was
static void* library_newest(ecs* world, void* program, const char* module) {
    void* newest = program;
    zox_each_begin(LibraryHandle);
        void* handle = zox_getv(e, LibraryHandle);
        if (!strcmp(dlsym(handle, "zox_library_module"), module)) {
            newest = handle;
        }
    zox_each_end();
    return newest;
}

static int library_replace(void* from, const library_symbols* new, const char* unit) {
    library_symbols old = read_library_symbols(from, unit, STT_FUNC);
    const int count = jump_functions(&old, new);
    dispose_library_symbols(&old);
    return count;
}

// opened, the program's functions jump to its: 0, and a line saying why, if it isn't taken
static void* library_load(ecs* world, const char* path) {
    const double began = get_time_ms();
    void* program = dlopen(NULL, RTLD_NOW);
    // global: what it adds (a new variable) is there for the next build of it. Its own names come first in it
    void* handle = dlopen(path, RTLD_NOW | RTLD_GLOBAL);
    if (!handle) {
        zox_loge("[reload] refused, it does not open (is the program built with --reload?): %s", dlerror());
        return NULL;
    }
    const char* module = dlsym(handle, "zox_library_module");
    if (!module || !library_text(program, "components", module)[0]) {
        zox_loge("[reload] refused [%s], the program has no such module, or wasn't built with --reload", module ? module : path);
        dlclose(handle);
        return NULL;
    }
    if (strcmp(library_text(program, "components", module), library_text(handle, "components", module))) {
        zox_loge("[reload] [%s] refused, its components changed (a field, one added or gone): build and start again", module);
        dlclose(handle);
        return NULL;
    }
    if (strcmp(library_text(program, "registers", module), library_text(handle, "registers", module))) {
        zox_logw("[reload] [%s] its _.c files changed: what they register (systems, observers, tests) is as it was till a restart", module);
    }
    char unit[128];
    snprintf(unit, sizeof(unit), "%s.c", module);
    // the program's functions reach the new ones, and the last build's: what it put somewhere is its own. Those before it
    //  jump to it already
    void* newest = library_newest(world, program, module);
    library_symbols new = read_library_symbols(handle, unit, STT_FUNC);
    int count = library_replace(program, &new, unit);
    if (count > 0 && newest != program && library_replace(newest, &new, unit) < 0) {
        count = -1;
    }
    copy_statics(newest, handle, unit);
    dispose_library_symbols(&new);
    if (count <= 0) {
        zox_loge("[reload] [%s] refused, none of its functions could be reached", module);
        return NULL;
    }
    zox_log("+ [reload] [%s] loaded, [%i] functions in [%.1f] ms", module, count, get_time_ms() - began);
    return handle;
}

static void library_load_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LibraryPath);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LibraryPath, path);
        void* handle = library_load(world, path->value);
        if (handle) {
            zox_setv(e, LibraryHandle, handle);
        } else {
            zox_delete(e);
        }
    }
}
