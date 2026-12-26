// a module's new build, taken in as soon as this merges (eve/load.c), its log line says how it went
entity spawn_library(ecs* world, const char* path) {
    const entity e = zox_new();
    zox_set_unique_name(e, "library");
    set_LibraryPath(world, e, path);
    zox_add(e, Dirty);
    return e;
}
