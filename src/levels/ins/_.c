// a level by its graph's name (res/graphs/<name>.graph), built under parent as soon as it's read (sys/build.c), LevelBuilt then
//  - alone: what's only for one on their own is in it too (a crate's alone=yes)
entity spawn_level(ecs* world, entity parent, const char* name, byte alone) {
    const entity e = zox_new();
    set_ZoxName(world, e, name);
    zox_add(e, Level);
    if (alone) {
        zox_add(e, LevelAlone);
    }
    if (parent) {
        zox_set_parent(world, e, parent);
    }
    return e;
}
