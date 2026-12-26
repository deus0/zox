// library_swap: a module (probe/) loaded again twice as it runs, each build's step one more. The same entity goes on, its
//  system, observer, constructor, a function it holds (the program's, then the second build's), one called from outside
//  the module and a prefab's spawner are the new build's, each once. Its static variable goes on
// library_refused: a build with a component's type changed isn't taken, the old one goes on
//  - each is a changed copy of this module's source, built and loaded as anyone's is (bsh/devops/library.sh)
typedef struct {
    entity probe;
    entity library;
    int step;
    int count;
    int seen;
    int frames;
    int probe_frames;
    uint errors;
} ZoxTstLibrary;
ZoxTstLibrary zox_tst_library;      // not static: this file is loaded again too, a static starts over in each build

// built from a copy of this module with an edit (sed's) to its probe, and loaded; 0 if it didn't build
//  - the repo is above its test folder: tst/, or a shard's in it
static entity zox_tst_library_build(ecs* world, const char* name, const char* edit) {
    char command[2048], path[512] = "";
    snprintf(command, sizeof(command), "from=\"%s/%s\"; program=$PWD; cd \"%s\" && until [ -d src/reload ] || [ \"$PWD\" = / ]; do cd ..; done && mkdir -p \"$from\" && cp -r src/reload \"$from\" && "
        "sed -i '%s' \"$from\"/reload/tst/probe/*.c && zox_module_root=\"$from\" bash bsh/devops/library.sh reload \"$program\"",
        getenv("zox_tst_dir"), name, getenv("zox_tst_dir"), edit);
    FILE* built = popen(command, "r");
    if (built) {
        if (!fgets(path, sizeof(path), built)) {
            path[0] = 0;
        }
        pclose(built);
    }
    path[strcspn(path, "\n")] = 0;
    return path[0] ? spawn_library(world, path) : 0;
}

// the probe spawned, its first build's system and observer seen working
static byte zox_tst_library_begin(ecs* world) {
    if (!zox_tst_library.probe) {
        zox_add_module(reload_probe);
        const entity e = zox_new();
        zox_setv(e, ProbeCount, 0);
        zox_setv(e, ProbeSeen, 0);
        zox_setv(e, ProbeHeld, probe_held);
        zox_add(e, Dirty);
        zox_tst_library.probe = e;
        zox_tst_library.step = 1;
    }
    zox_tst_waiting = "the first build's system";
    return zox_getv(zox_tst_library.probe, ProbeCount) >= 3;
}

// all the probe does is its build's: over a frame, so called twice, 1 the second time
static byte zox_tst_library_steps(ecs* world) {
    const entity e = zox_tst_library.probe;
    const int step = zox_tst_library.step;
    const int count = zox_getv(e, ProbeCount), seen = zox_getv(e, ProbeSeen);
    if (++zox_tst_library.frames == 1) {
        zox_tst_library.count = count;
        zox_tst_library.seen = seen;
        zox_tst_check(probe_frames_so_far() > zox_tst_library.probe_frames, "its static count began again at [%i]", probe_frames_so_far());
        zox_tst_library.probe_frames = probe_frames_so_far();
        zox_add(e, Dirty);
        return 0;
    }
    zox_tst_library.frames = 0;
    zox_tst_check(count == zox_tst_library.count + step, "the system added [%i], not [%i]", count - zox_tst_library.count, step);
    zox_tst_check(seen == zox_tst_library.seen + step, "the observer added [%i], not [%i]", seen - zox_tst_library.seen, step);
    const entity made = zox_new();
    zox_add(made, ProbeHook);
    zox_tst_check(zox_getv(made, ProbeHook) == step, "the constructor set [%i], not [%i]", zox_getv(made, ProbeHook), step);
    zox_delete(made);
    const int held = zox_get(e, ProbeHeld)->value();
    zox_tst_check(held == step * 100, "the function it holds gave [%i], not [%i]", held, step * 100);
    zox_tst_check(probe_held() == step * 100, "called from outside it gave [%i], not [%i]", probe_held(), step * 100);
    const entity prefab = spawn_prefab_probe(world);
    zox_tst_check(zox_getv(prefab, IntValue) == step, "a prefab spawned has [%i], not [%i]", zox_getv(prefab, IntValue), step);
    zox_delete(prefab);
    return 1;
}

static byte zox_tst_library_swap_ready(ecs* world) {
    if (!zox_tst_library_begin(world) || !zox_tst_library_steps(world)) {
        return 0;
    }
    if (zox_tst_library.step == 3 || (zox_tst_library.library && !zox_valid(zox_tst_library.library))) {
        return 1;
    }
    if (zox_tst_library.step == 2) {
        // from the build before, as if it had put it there
        const ProbeHeld held = { dlsym(zox_getv(zox_tst_library.library, LibraryHandle), "probe_held") };
        zox_set_ptr(zox_tst_library.probe, ProbeHeld, held);
    }
    char name[32], edit[128];
    const int step = ++zox_tst_library.step;
    snprintf(name, sizeof(name), "library_swap/%i", step);
    snprintf(edit, sizeof(edit), "s/probe_step 1/probe_step %i/; s/probe_add = 1/probe_add = %i/", step, step);
    zox_tst_library.library = zox_tst_library_build(world, name, edit);
    zox_tst_check(zox_tst_library.library, "build [%i] wasn't made", step);
    return !zox_tst_library.library;
}

static void zox_tst_library_swap_check(ecs* world) {
    zox_tst_check(zox_tst_library.step == 3 && zox_valid(zox_tst_library.probe), "it ended at build [%i]", zox_tst_library.step);
}

static byte zox_tst_library_refused_ready(ecs* world) {
    if (!zox_tst_library_begin(world) || !zox_tst_library_steps(world)) {
        return 0;
    }
    if (zox_tst_library.library) {
        return 1;
    }
    zox_tst_library.errors = zox_log_errors_count;
    zox_tst_library.library = zox_tst_library_build(world, "library_refused",
        "s/probe_step 1/probe_step 2/; s/zoxc_int(ProbeSeen)/zoxc_double(ProbeSeen)/; s/zoxd_int(ProbeSeen)/zoxd_double(ProbeSeen)/");
    zox_tst_check(zox_tst_library.library, "it wasn't built");
    return !zox_tst_library.library;
}

static void zox_tst_library_refused_check(ecs* world) {
    zox_tst_check(!zox_valid(zox_tst_library.library), "a build with another component was taken");
    zox_tst_check(zox_log_errors_count == zox_tst_library.errors + 1, "refused with [%u] lines", zox_log_errors_count - zox_tst_library.errors);
}
