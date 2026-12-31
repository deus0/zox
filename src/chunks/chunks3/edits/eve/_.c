#include "made.c"
#include "folder.c"

void zox_events_chunks3edits(ecs* world) {
    zox_observer(chunk_edits_made_event, EcsOnRemove, [none] chunks3.Chunk3, [none] core.Generating);
    zox_on_add(chunk_edits_folder_begun_event, [none] realms.Realm, [none] saves.FolderBegun);
}
