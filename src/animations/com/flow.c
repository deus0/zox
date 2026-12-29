// What something does over and over, as frames (idle, walk): a flow is an entity, its frames its children, in a group of flows
//  - a frame is what shows it, a texture now, a model as well could be. Nothing here knows which
//  - its player links the group, many can share one, and has its own place in the flow it plays (sys/flow.c)
//  - VoxAnimation (models) is a group of frames with no flows, played by the block it's in: it's to be this later
zox_tag(Flow);              // its Rate its turns a second, 0 for one that goes by how fast its player does
zoxc_float(FlowStride);     // how far its player goes in a turn of it
                            // its frames in order are its AnimationLinks (links to many keep no order)
zox_tag(FlowOnce);          // it stops on its last frame, its FlowTurn 1 (a landing): its player's too while it plays it
zox_tag(FlowGroupLink);     // a player to its group
zox_tag(FlowLink);          // the flow it plays, whose Rate, FlowStride and AnimationLinks it has too (play_flow)
zox_tag(FlowFrameLink);     // the frame it shows
zoxc_float(FlowTurn);       // how far through the flow, 0 to 1
zoxc_float(FlowSpeed);      // how fast it goes, in what its strides are

static void zox_components_flows(ecs* world) {
    zoxd_tag(Flow);
    zoxd_float(FlowStride);
    zoxd_tag(FlowOnce);
    zoxd_nf_link(FlowGroupLink);
    zoxd_nf_link(FlowLink);
    zoxd_nf_link(FlowFrameLink);
    zoxd_float(FlowTurn);
    zoxd_float(FlowSpeed);
}
