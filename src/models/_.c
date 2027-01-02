/*
 * +------------------------------------------------------------------+
 * | Zox Module: Models                                               |
 * |                                                                  |
 * |  Meshes - Parts - Nodes - Generation                             |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *
 * Nodes for Processing Voxes
 *
 *      - Fill Shape
 *      - Add Shape
 *      - Remove Shape
 *      - Outline
 *      - Add Noise
 *
 *      Used By:
 *          - Terrain, Voxes (Blocks), Characters, Biomes
 *
 *  TODO:
 *
 *      - Refactor old models into nodegraphs
 *      - Link Nodegraphs to realm - have them deleted after
 *      - Add Shape Information to fill
 *      - Create model size, which the octree can just divide higher for
 *      - Add Shape Type, Shape Size, to our Fill Nodes
 *      - Refactor: Load Vox Files into ModelLinks
 *      - Refactor: Vox Generation use Nodes / NodeGraphs
 *      - Can we Refactor ModelLinks from Rendering to here
 *
*/
byte zox_dbg_model_nodes = 0;
byte zox_block_outlines = 2;

#include "dat/_.c"
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "nod/_.c"
#include "io/_.c"
#include "ins/graphs.c"
#include "eve/_.c"
#include "wfc/_.c"
#include "limbs/_.c"
#include "wear/_.c"
#include "flesh/_.c"
#include "poly/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "eve/events.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void dispose_models(ecs *world, void *ctx) {
    dispose_files_voxes(world);
}

void import_models(ecs* world) {
    zox_module(models);
    zox_launch_help("Game",
        "        --nominivoxes       no block voxes (--noblockvoxes)\n"
        "        --block-res <n>     blocks' depth (the Block Res setting)\n");
    zox_module_dispose(dispose_models);
    zox_add_module(poly_models);
    zox_add_module(flesh_models);
    zox_components_models(world);
    zox_nodes_models(world);
    zox_on_add(model_wfc_feature_properties_event, [none] models.ModelWfcNode || models.ModelWfc2Node);
    zoxd_tag(NodegraphTool);
    // off until a tool run is asked for (its launch argument): an immediate system is a merge a frame (tst pipeline_syncs)
    zox_system_immediate(nodegraph_tool_system, zoxp_update,
        [none] models.NodegraphTool
    );
    zox_disable(zox_id(nodegraph_tool_system));
    zox_systems_models(world);
    zox_debug_models(world);
    spawn_prefabs_models(world);
    spawn_block_graphs(world);
    add_graph_node_kind("shape3", zox_id(ModelGraph), spawn_node_model_shape_default);
    add_graph_node_kind("fill", zox_id(ModelGraph), spawn_node_model_fill_default);
    add_graph_node_kind("colors", zox_id(ModelGraph), spawn_node_model_colors_default);
    add_graph_node_kind("scatter", zox_id(ModelGraph), spawn_node_model_scatter_default);
    add_graph_node_kind("bones", zox_id(ModelGraph), spawn_node_model_bones_default);
    add_graph_node_kind("decay", zox_id(ModelGraph), spawn_node_model_decay_default);
    add_graph_node_kind("toss", zox_id(ModelGraph), spawn_node_model_toss_default);
    add_graph_node_kind("stripes", zox_id(ModelGraph), spawn_node_model_stripes_default);
    add_graph_node_kind("limbs", zox_id(ModelGraph), spawn_node_model_limbs_default);
    add_graph_node_kind("clumps", zox_id(ModelGraph), spawn_node_model_clumps_default);
    add_graph_node_kind("bell", zox_id(ModelGraph), spawn_node_model_bell_default);
    add_graph_node_kind("wear", zox_id(ModelGraph), spawn_node_model_wear_default);
    add_graph_node_kind("part", zox_id(ModelGraph), spawn_node_model_part_default);
    add_graph_node_kind("edge", zox_id(ModelGraph), spawn_node_model_edge_default);
    add_graph_node_kind("hang", zox_id(ModelGraph), spawn_node_model_hang_default);
    add_graph_node_kind("output", zox_id(ModelGraph), spawn_node_model_end);
    add_node_preview(spawn_model_preview);                      // and its previews (eve/snapshot.c)
    node_graph_spawn_new = spawn_model_graph_edited;              // and its New > Graph
    spawn_file_type_voxes(world);
    set_model_lines(world);
    spawn_file_type_graphs(world);
    zox_events_models(world);
    static const char* launch_args[] = { "--noblockvoxes", "--nominivoxes", "--nodegraph-tool", "--models-nodegraph-tool", "--block-res",
        "--model-slices", "--model-picture", "--model-variety" };
    spawn_launch_args(world, zox_lookup(world, "models"), launch_args, 8);
#ifdef zox_tests
    zox_tsts_models();
    zox_tsts_models_gpu(world);
#endif
}
