// a module's new build, taken in as soon as this merges (eve/load.c), its log line says how it went
entity spawn_library(ecs* world, const char* path) {
    const entity e = zox_new();
    zox_set_unique_name(e, "library");
    set_LibraryPath(world, e, path);
    zox_add(e, Dirty);
    return e;
}

// those listed in a file, a path a line: modules changed together are taken in together
void spawn_libraries(ecs* world, const char* path) {
    FILE* list = fopen(path, "r");
    if (!list) {
        zox_loge("[reload] refused, no list of libraries at [%s]", path);
        return;
    }
    char line[512];
    while (fgets(line, sizeof(line), list)) {
        line[strcspn(line, "\n")] = 0;
        spawn_library(world, line);
    }
    fclose(list);
}
