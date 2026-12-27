// Frame times for the perf tests (perf_idle, perf_stream): every frame's time kept, then a summary anyone can read
//  - frames and seconds, fps (average, and the 1% low: the slowest 1% of frames' average as fps), frame times
//    (fastest, median, average, 99th percentile, slowest), frames missing 120 fps (the target), 90 and 72 (vr), 60, 30
//  - the test's own time (zox_tst_frames_exclude: a settle check walking every chunk) is left out, it isn't the game's
//  - its threads: each one's ms a frame in systems, the slowest thread's (the frame can't be shorter) against the average
//    one's (what it'd be shared evenly), as perf numbers too
//  - its modules: the main thread's time in each one's systems (it's the slowest, so what the frame waits for), and
//      every thread's
//  - the label says what was measured: backend, far distance, cpu or gpu meshing
#define zox_tst_frames_max 100000

typedef struct {
    double* times;
    int count;
    double last;
    double excluded;    // the test's own time this frame (zox_tst_frames_exclude), not the game's
    // its threads (zox_thread_spans), over its frames
    int threads;
    double busy[zox_threads_max];       // ms in systems
    double split[zox_threads_max];      // of it, in multi threaded ones
    int slowest[zox_threads_max];       // frames it was the slowest
    double slowest_busy;                // the slowest thread's ms, every frame's
    ulong systems[zox_max_systems][2];  // each system's own time (zox_system_span) as they began
} zox_tst_frames;

static inline void zox_tst_frames_begin(ecs* world, zox_tst_frames* frames) {
    double busy[zox_threads_max], split[zox_threads_max];
    frames->threads = zox_thread_spans_take(world, busy, split);
    memset(frames->busy, 0, sizeof(frames->busy));
    memset(frames->split, 0, sizeof(frames->split));
    memset(frames->slowest, 0, sizeof(frames->slowest));
    frames->slowest_busy = 0;
    for (int i = 0; i < zox_systems_count; i++) {
        frames->systems[i][0] = zox_system_spans[i].own[0];
        frames->systems[i][1] = zox_system_spans[i].own[1];
    }
    if (!frames->times) {
        frames->times = malloc(sizeof(double) * zox_tst_frames_max);
    }
    frames->count = 0;
    frames->last = get_time_ms();
    frames->excluded = 0;
}

// time the test spent this frame (i.e. walking every chunk to see if streaming settled, ~13ms a frame at far 32): left
//  out of the frame's time, it isn't the game's
static inline void zox_tst_frames_exclude(zox_tst_frames* frames, double ms) {
    frames->excluded += ms;
    zox_tst_profile_exclude(ms);
}

// a frame ended now
static inline void zox_tst_frames_tick(ecs* world, zox_tst_frames* frames) {
    const double now = get_time_ms();
    double busy[zox_threads_max], split[zox_threads_max];
    zox_thread_spans_take(world, busy, split);
    if (frames->times && frames->count < zox_tst_frames_max) {
        int slowest = 0;
        for (int i = 0; i < frames->threads; i++) {
            frames->busy[i] += busy[i];
            frames->split[i] += split[i];
            slowest = busy[i] > busy[slowest] ? i : slowest;
        }
        frames->slowest[slowest]++;
        frames->slowest_busy += busy[slowest];
        const double ms = now - frames->last - frames->excluded;
        frames->times[frames->count++] = ms > 0 ? ms : 0;
    }
    frames->last = now;
    frames->excluded = 0;
}

static int zox_tst_frames_compare(const void* a, const void* b) {
    const double x = *(const double*) a, y = *(const double*) b;
    return x < y ? -1 : x > y;
}

// what's being measured, i.e. "[vulkan] far [32] vertical [3] meshing [gpu] build [release]"
static inline void zox_tst_frames_label(char* label, int size) {
#ifdef zox_debug
    const char* build = "debug";
#else
    const char* build = "release";
#endif
    snprintf(label, size, "[%s] far [%i] vertical [%i] meshing [%s] build [%s]",
        render_backend == zox_render_backend_vulkan ? "vulkan" : "opengl", terrain_lod_far, world_height_default,
        zox_chunks3_gpu_meshing ? "gpu" : "cpu", build);
}

// a perf test's scale, its results' first line: a tiny world (tst.sh's default in a full run) is a smoke run, its
//  numbers aren't the game's (its far lods, most of the terrain, are missing); alone a perf test runs at far 8
static inline void zox_tst_perf_scale(const char* name) {
    char label[128];
    zox_tst_frames_label(label, sizeof(label));
    zox_log("[tst] [metric] %s scale %s%s", name, label,
        terrain_lod_far < 8 ? ": small, a smoke run, not the game's scale (run it alone, at far 8)" : "");
}

// its threads: the slowest, the average one, then each one's ms a frame, the main thread first
static inline void zox_tst_frames_log_threads(const zox_tst_frames* frames, const char* name, const char* label) {
    double all = 0, split = 0;
    int slowest = 0, length = 0;
    char each[2048] = "";
    for (int i = 0; i < frames->threads; i++) {
        const double busy = frames->busy[i] / frames->count;
        all += busy;
        split += frames->split[i] / frames->count;
        slowest = frames->slowest[i] > frames->slowest[slowest] ? i : slowest;
        length += snprintf(each + length, sizeof(each) - length, " %.2f", busy);
    }
    const double slowest_busy = frames->slowest_busy / frames->count, main_split = frames->split[0] / frames->count;
    zox_log("[tst] [metric] %s %s: slowest thread [%.2fms] a frame, the average one [%.2fms] of [%i]; mostly thread [%i]%s, in [%i%%] of frames",
        name, label, slowest_busy, all / frames->threads, frames->threads, slowest, slowest ? "" : " (main)",
        frames->slowest[slowest] * 100 / frames->count);
    zox_log("[tst] [metric] %s %s: main thread [%.2fms] its own systems, [%.2fms] multi threaded ones (an even share is [%.2fms])",
        name, label, frames->busy[0] / frames->count - main_split, main_split, split / frames->threads);
    zox_log("[tst] [metric] %s %s: ms a frame by thread, main first:%s", name, label, each);
    // "perf_terrain idle" logs idle_thread_slowest
    const char* part = strchr(name, ' ');
    char what[96];
    snprintf(what, sizeof(what), "%s%sthread_slowest", part ? part + 1 : "", part ? "_" : "");
    zox_tst_perf(what, slowest_busy, "ms");
    snprintf(what, sizeof(what), "%s%sthread_average", part ? part + 1 : "", part ? "_" : "");
    zox_tst_perf(what, all / frames->threads, "ms");
}

#define zox_tst_frames_modules_max 256
#define zox_tst_frames_module_least 0.05    // ms a frame to be listed

typedef struct {
    entity module;
    double ms;          // the main thread's
    double all;         // every thread's
    entity slowest;     // its slowest system on the main thread
    double slowest_ms;
} zox_tst_module_time;

static int zox_tst_module_time_compare(const void* a, const void* b) {
    const double x = ((const zox_tst_module_time*) a)->ms, y = ((const zox_tst_module_time*) b)->ms;
    return x < y ? 1 : x > y ? -1 : 0;
}

// its modules, the main thread's longest first: ms a frame in their systems
static inline void zox_tst_frames_log_modules(ecs* world, const zox_tst_frames* frames, const char* name) {
    zox_tst_module_time times[zox_tst_frames_modules_max];
    int count = 0;
    for (int i = 0; i < zox_systems_count; i++) {
        const double ms = (zox_system_spans[i].own[0] - frames->systems[i][0]) / 1000.0 / frames->count;
        const double others = (zox_system_spans[i].own[1] - frames->systems[i][1]) / 1000.0 / frames->count;
        const entity module = zox_get_parent(world, zox_systems[i]);
        int at = 0;
        while (at < count && times[at].module != module) {
            at++;
        }
        if (at == zox_tst_frames_modules_max) {
            continue;
        }
        if (at == count) {
            times[count++] = (zox_tst_module_time) { .module = module };
        }
        times[at].ms += ms;
        times[at].all += ms + others;
        if (ms > times[at].slowest_ms) {
            times[at].slowest_ms = ms;
            times[at].slowest = zox_systems[i];
        }
    }
    qsort(times, count, sizeof(zox_tst_module_time), zox_tst_module_time_compare);
    const char* part = strchr(name, ' ');
    for (int i = 0; i < count && times[i].ms >= zox_tst_frames_module_least; i++) {
        const char* module = times[i].module ? zox_get_name(times[i].module) : "none";
        zox_log("[tst] [metric] %s module [%s] main thread [%.2fms] a frame, mostly [%s] [%.2fms]; every thread [%.2fms]", name, module,
            times[i].ms, zox_get_name(times[i].slowest), times[i].slowest_ms, times[i].all);
        char what[128];
        snprintf(what, sizeof(what), "%s%smodule_%s", part ? part + 1 : "", part ? "_" : "", module);
        zox_tst_perf(what, times[i].ms, "ms");
    }
}

static inline void zox_tst_frames_log(ecs* world, zox_tst_frames* frames, const char* name) {
    const int count = frames->count;
    char label[128];
    zox_tst_frames_label(label, sizeof(label));
    if (!count) {
        zox_log("[tst] [metric] %s %s: no frames", name, label);
        return;
    }
    double* sorted = malloc(sizeof(double) * count);
    memcpy(sorted, frames->times, sizeof(double) * count);
    qsort(sorted, count, sizeof(double), zox_tst_frames_compare);
    double total = 0;
    int over_120 = 0, over_90 = 0, over_72 = 0, over_60 = 0, over_30 = 0;
    for (int i = 0; i < count; i++) {
        total += sorted[i];
        over_120 += sorted[i] > 1000.0 / 120;
        over_90 += sorted[i] > 1000.0 / 90;
        over_72 += sorted[i] > 1000.0 / 72;
        over_60 += sorted[i] > 1000.0 / 60;
        over_30 += sorted[i] > 1000.0 / 30;
    }
    // the slowest 1% (at least one frame), their average as fps
    const int low_count = count / 100 > 0 ? count / 100 : 1;
    double low_total = 0;
    for (int i = count - low_count; i < count; i++) {
        low_total += sorted[i];
    }
    const double average = total / count;
    zox_log("[tst] [metric] %s %s: frames [%i] in [%.2fs]", name, label, count, total / 1000.0);
    zox_log("[tst] [metric] %s %s: fps average [%.1f] 1%% low [%.1f]", name, label, 1000.0 / average,
        1000.0 / (low_total / low_count));
    zox_log("[tst] [metric] %s %s: frame ms fastest [%.2f] median [%.2f] average [%.2f] 99th [%.2f] slowest [%.2f]",
        name, label, sorted[0], sorted[count / 2], average, sorted[count - 1 - count / 100], sorted[count - 1]);
    zox_log("[tst] [metric] %s %s: frames over 8.3ms (under 120fps, the target) [%i], 11.1ms (under 90fps, vr) [%i], 13.9ms (under 72fps, vr) [%i]",
        name, label, over_120, over_90, over_72);
    zox_log("[tst] [metric] %s %s: frames over 16.7ms (under 60fps) [%i], over 33.3ms (under 30fps) [%i]",
        name, label, over_60, over_30);
    zox_tst_frames_log_threads(frames, name, label);
    zox_tst_frames_log_modules(world, frames, name);
    free(sorted);
}

static inline void zox_tst_frames_dispose(zox_tst_frames* frames) {
    free(frames->times);
    frames->times = NULL;
    frames->count = 0;
}

// a perf number over rounds: <what> its median (zox_tst_median, physics/tst), <what>_spread its slowest - fastest
//  (bsh/tests/perf.sh reads both); sorts the values
static inline void zox_tst_perf_rounds(const char* what, double* values, int count, const char* unit) {
    const double median = zox_tst_median(values, count);
    char name[96];
    snprintf(name, sizeof(name), "%s_spread", what);
    zox_tst_perf(what, median, unit);
    zox_tst_perf(name, count ? values[count - 1] - values[0] : 0, unit);
}
