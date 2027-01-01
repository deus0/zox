#include "measure.c"
#include "geometry.c"
#include "look.c"
#include "graph.c"
#include "form.c"
#include "seeds.c"
#include "sample.c"
#include "every.c"
#include "reload.c"
#include "preview.c"

static byte builder_tst_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tsts_builder(void) {
    const struct { const char* name; void (*check)(ecs* world); } checks[] = {
        { "builder_shapes", builder_shapes_check }, { "builder_round", builder_round_check }, { "builder_extrude", builder_extrude_check }, { "builder_edit", builder_edit_check },
        { "builder_cut", builder_cut_check }, { "builder_along", builder_along_check }, { "builder_loft", builder_loft_check }, { "builder_shell", builder_shell_check },
        { "builder_overlap", builder_overlap_check }, { "builder_deform", builder_deform_check },
        { "builder_boolean", builder_boolean_check }, { "builder_edges", builder_edges_check }, { "builder_strewn", builder_strewn_check }, { "builder_part", builder_part_check },
        { "builder_look", builder_look_check }, { "builder_baked", builder_baked_check }, { "builder_kinds", builder_kinds_check },
        { "builder_graph", builder_graph_check }, { "builder_code", builder_code_check }, { "builder_files", builder_files_check }, { "builder_seeds", builder_seeds_check },
    };
    for (size_t i = 0; i < sizeof(checks) / sizeof(*checks); i++) {
        zox_tst_add(checks[i].name, builder_tst_ready, checks[i].check, 10);
        zox_tst_set_setup(checks[i].name, NULL, 1);
    }
    zox_tst_add("builder_sample", builder_sample_ready, builder_sample_check, 20);
    zox_tst_set_setup("builder_sample", NULL, 1);
    zox_tst_add("builder_preview", builder_preview_ready, builder_preview_check, 10);
    zox_tst_set_setup("builder_preview", NULL, 1);
    zox_tst_add("builder_every", builder_every_ready, builder_every_check, 20);
    zox_tst_set_setup("builder_every", NULL, 1);
    zox_tst_add("builder_reload", builder_reload_ready, builder_reload_check, 20);
    zox_tst_set_setup("builder_reload", NULL, 1);
}
