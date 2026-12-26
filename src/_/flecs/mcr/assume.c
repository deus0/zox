// what a function takes as given of an entity, said at its top: when it isn't so it warns, then leaves
//  - zox_assume(e, Seed); returns, zox_assume_value(e, Seed, 0); returns 0, zox_iter_assume(e, Seed); goes on to the
//      next in a loop. Their _not is for a component it should not have
//  - for data that should be there, zox_getv crashes without it. Data that may not be is a plain zox_has
//  - checked in release too, only its warning isn't there
#define zox_assumed(e, T, has) \
    zox_is_assumed(world, e, zox_id(T), has, #T, __FILE__, __LINE__)

#define zox_assume(e, T) \
    if (!zox_assumed(e, T, 1)) return

#define zox_assume_value(e, T, value) \
    if (!zox_assumed(e, T, 1)) return value

#define zox_iter_assume(e, T) \
    if (!zox_assumed(e, T, 1)) continue

#define zox_assume_not(e, T) \
    if (!zox_assumed(e, T, 0)) return

#define zox_assume_not_value(e, T, value) \
    if (!zox_assumed(e, T, 0)) return value

#define zox_iter_assume_not(e, T) \
    if (!zox_assumed(e, T, 0)) continue

// 1 when e is valid and has the component, or has not with has 0; else warns with where it was assumed
byte zox_is_assumed(ecs* world, entity e, entity component, byte has, const char* name, const char* file, int line) {
    if (!zox_valid(e)) {
        zox_logw("invalid entity [%llu] assumed %s [%s] (%s:%i)", (unsigned long long) e, has ? "with" : "without", name, file, line);
        return 0;
    }
    if (!zox_has_id(e, component) == !has) {
        return 1;
    }
    const char* label = zox_getn(e);
    zox_logw("[%s:%llu] assumed %s [%s] (%s:%i)", label ? label : "", (unsigned long long) e, has ? "with" : "without", name, file, line);
    return 0;
}
