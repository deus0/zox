#include "measure.c"
#include "geometry.c"
#include "look.c"
#include "graph.c"
#include "sample.c"
#include "every.c"

static byte builder_tst_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tsts_builder(void) {
    const struct { const char* name; void (*check)(ecs* world); } checks[] = {
        { "builder_shapes", builder_shapes_check }, { "builder_extrude", builder_extrude_check }, { "builder_edit", builder_edit_check },
        { "builder_cut", builder_cut_check }, { "builder_look", builder_look_check }, { "builder_baked", builder_baked_check }, { "builder_kinds", builder_kinds_check },
        { "builder_graph", builder_graph_check }, { "builder_code", builder_code_check }, { "builder_files", builder_files_check },
    };
    for (size_t i = 0; i < sizeof(checks) / sizeof(*checks); i++) {
        zox_tst_add(checks[i].name, builder_tst_ready, checks[i].check, 10);
        zox_tst_set_setup(checks[i].name, NULL, 1);
    }
    zox_tst_add("builder_sample", builder_sample_ready, builder_sample_check, 20);
    zox_tst_set_setup("builder_sample", NULL, 1);
    zox_tst_add("builder_every", builder_every_ready, builder_every_check, 20);
    zox_tst_set_setup("builder_every", NULL, 1);
}
