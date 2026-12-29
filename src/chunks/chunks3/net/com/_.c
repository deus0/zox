zox_tag(EditsAsked);                    // a client's connection to its host: it was asked for the edits. A host's to a peer: that asked
zoxc_arrayd(EditsToTell, entity);       // on a peer that was told there are some: the places it's still to be told of, the next one last

void zox_components_chunks3net(ecs* world) {
    zoxd_tag(EditsAsked);
    zoxd_arrayd(EditsToTell);
}
