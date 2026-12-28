// shared by the flecs_*_ways perf tests: what each way of doing a thing costs, in a small world of its own
//  - a world with a particle's shape: 4 data components (position, velocity, life, colour), 2 tags, a prefab with the
//      shared ones, and a child's prefab; ecs_init, single threaded, no game
//  - [zox_tst_ways_rounds] rounds after a warm up, the ways interleaved (A B C, A B C), the median reported
//  - every way's work is checked (entities made, values, parents) so the compiler keeps it and the ways agree
#define zox_tst_ways_rounds 3
#define zox_tst_ways_max 50000      // entities a batch can hold (the stress twins' biggest n)
// the counts a perf test goes through (a run makes about [total] entities), and its stress twin's bigger ones
static const int zox_tst_ways_perf_sizes[] = { 1, 10, 100, 1000 };
static const int zox_tst_ways_stress_sizes[] = { 10000, 50000 };
#define zox_tst_ways_perf_total 1000
#define zox_tst_ways_stress_total 50000
int zox_tst_ways_total = zox_tst_ways_perf_total;
typedef struct { float x, y, z; } ZoxTstWaysVec;
typedef struct { float r, g, b, a; } ZoxTstWaysColour;

typedef struct {
    ecs_world_t* w;
    ecs_world_t* s;                         // what commands go to: w, or its stage while deferred
    ecs_entity_t position, velocity, life, colour, tag_a, tag_b;
    ecs_entity_t prefab, prefab_child;      // prefab: velocity, colour and the tags; its child: nothing shared
    ecs_table_t* table_parent;              // for ecs_new_w_table, found by the way that needs them
    ecs_table_t* table_child;
} ZoxTstWays;

static ecs_entity_t zox_tst_ways_component(ecs_world_t* w, int size, int alignment) {
    ecs_component_desc_t desc = { 0 };
    desc.entity = ecs_new(w);
    desc.type.size = size;
    desc.type.alignment = alignment;
    return ecs_component_init(w, &desc);
}

static const ZoxTstWaysVec zox_tst_ways_velocity = { 1, 2, 3 };
static const ZoxTstWaysColour zox_tst_ways_colour = { 0.1f, 0.2f, 0.3f, 1 };
#define zox_tst_ways_life 7.0f

static ZoxTstWays zox_tst_ways_world(void) {
    ZoxTstWays f = { 0 };
    ecs_world_t* w = f.w = f.s = ecs_init();
    f.position = zox_tst_ways_component(w, sizeof(ZoxTstWaysVec), 4);
    f.velocity = zox_tst_ways_component(w, sizeof(ZoxTstWaysVec), 4);
    f.life = zox_tst_ways_component(w, sizeof(float), 4);
    f.colour = zox_tst_ways_component(w, sizeof(ZoxTstWaysColour), 4);
    f.tag_a = ecs_new(w);
    f.tag_b = ecs_new(w);
    f.prefab = ecs_new_w_id(w, EcsPrefab);
    ecs_add_id(w, f.prefab, f.tag_a);
    ecs_add_id(w, f.prefab, f.tag_b);
    ecs_set_id(w, f.prefab, f.velocity, sizeof(ZoxTstWaysVec), &zox_tst_ways_velocity);
    ecs_set_id(w, f.prefab, f.colour, sizeof(ZoxTstWaysColour), &zox_tst_ways_colour);
    f.prefab_child = ecs_new_w_id(w, EcsPrefab);
    ecs_add_id(w, f.prefab_child, f.tag_b);
    return f;
}

// the median of a few runs, which sorts them
static double zox_tst_ways_median(double* values, int count) {
    for (int i = 1; i < count; i++) {
        const double v = values[i];
        int j = i - 1;
        while (j >= 0 && values[j] > v) {
            values[j + 1] = values[j];
            j--;
        }
        values[j + 1] = v;
    }
    return values[count / 2];
}

// batches of n a timed run does, so a run makes about [zox_tst_ways_total] entities whatever n is
static inline int zox_tst_ways_reps(int n) {
    return zox_tst_ways_total / n;
}

// entities with a position and a life: how many, their positions summed, their lives summed
typedef struct { long count; double position_x, life; } ZoxTstWaysSum;

static ZoxTstWaysSum zox_tst_ways_sum(ZoxTstWays* f) {
    ZoxTstWaysSum sum = { 0 };
    ecs_query_desc_t desc = { 0 };
    desc.terms[0].id = f->position;
    desc.terms[1].id = f->life;
    ecs_query_t* query = ecs_query_init(f->w, &desc);
    ecs_iter_t it = ecs_query_iter(f->w, query);
    while (ecs_query_next(&it)) {
        const ZoxTstWaysVec* positions = ecs_field_w_size(&it, sizeof(ZoxTstWaysVec), 0);
        const float* lives = ecs_field_w_size(&it, sizeof(float), 1);
        for (int i = 0; i < it.count; i++) {
            sum.position_x += positions[i].x;
            sum.life += lives[i];
        }
        sum.count += it.count;
    }
    ecs_query_fini(query);
    return sum;
}

// deferred as a system's commands are: the world readonly, commands to its stage, merged at the end (zox_defer_begin)
static inline void zox_tst_ways_defer_begin(ZoxTstWays* f) {
    ecs_readonly_begin(f->w, false);
    f->s = ecs_get_stage(f->w, 0);
}

static inline void zox_tst_ways_defer_end(ZoxTstWays* f) {
    ecs_readonly_end(f->w);
    f->s = f->w;
}

// a name for zox_tst_perf: bsh/tests/perf.sh reads "what value unit" by its spaces
static void zox_tst_ways_perf_name(char* what) {
    for (; *what; what++) {
        if (*what == ' ') {
            *what = '_';
        }
    }
}
