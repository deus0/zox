enum {
    chunk_edit_waits = 1,       // its chunk's own file hasn't got it: it came while that wasn't there
    chunk_edit_unsaved = 2,     // the edits' file hasn't got it
    chunk_edit_came = 4,        // from another machine: it's still to be put in its chunk
    chunk_edit_unheard = 8      // made here, and the room's host hasn't said it: the next host is told (chunks3/net)
};

// what a block was made: its kind by its entity, as the numbers of a realm's blocks move when there are more
typedef struct {
    entity block;       // 0 air
    byte3 position;     // in its chunk
    byte data;          // its first byte of block data: which way it's turned
    byte placer;        // who placed it (BlockPlacer), a player's number on this machine
    byte active;        // switched on
    byte state;         // chunk_edit_*
} ChunkEdit;

typedef struct {
    int3 place;         // its chunk's
    ChunkEdit edit;
    byte rule;          // it followed from another: every machine did it for itself
} NewEdit;

typedef struct {
    byte3 position;
    byte on;
    byte waits;         // frames
} HeardSwitch;

zoxc_arrayd(ChunkEdits, ChunkEdit);         // a place's, one a block
zoxc_int3(EditsPlace);
zoxc_int(EditsWritten);                     // how many its file has, older ones of a block with them
zox_tag(EditsUnsaved);
zoxc_hashmap(EditsLinks, int3)              // on a terrain: a place's edits
zoxc_arrayd(EditsNew, NewEdit);             // and this frame's, in the order they were made
zox_tag(EditsUnread);                       // its folder's files are still to be read
zoxc_arrayd(BlockSwitches, byte3);          // on a chunk: what was switched in it, for its terrain
zoxc_arrayd(HeardSwitches, HeardSwitch);    // and what's to be, by another machine's word (vodes/activations)
zox_tag(SwitchesHeard);                     // there are some

void zox_components_chunks3edits(ecs* world) {
    zoxd_arrayd(ChunkEdits);
    zoxd_int3(EditsPlace);
    zoxd_int(EditsWritten);
    zoxd_tag(EditsUnsaved);
    zoxd_hashmap(EditsLinks);
    zoxd_arrayd(EditsNew);
    zoxd_tag(EditsUnread);
    zoxd_arrayd(BlockSwitches);
    zoxd_arrayd(HeardSwitches);
    zoxd_tag(SwitchesHeard);
}
