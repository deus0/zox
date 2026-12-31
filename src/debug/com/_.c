#define realm_blocks_row 7      // blocks a picture

// what --blocks draws and how far it is (dbg/realm_blocks.c)
typedef struct {
    char names[256];    // --blocks: names, all or items
    char out[256];      // --blocks-out: where its pictures go
    int realms;         // --blocks-realms: seeds 1 to this
    byte stage;
    int seed;
    int page;
    int frames;         // in its stage
    entity realm;
    entity cameras[realm_blocks_row];
    entity models[realm_blocks_row];
    entity clones[realm_blocks_row];
    entity labels[realm_blocks_row];
    entity grids[realm_blocks_row];     // with --grid
    float blocks[realm_blocks_row];     // of a model's cube, a side
    char texts[realm_blocks_row][24];
} realm_blocks_view;

#include "model_sheet.c"
zox_tag(ViewGrid);              // on the debug module: its picture tools draw a grid round what they picture (--grid)
zox_tag(ControlPad);             // the second player's scripted gamepad (ins/control_pad.c)
zox_tag(ViewRealmBlocks);       // drawing its pictures (--blocks), until the last
zoxc(RealmBlocksView, realm_blocks_view);
zox_tag(SettingNpcGizmos);      // what npcs' ai is up to, drawn in the world (ai/dbg)

void zox_components_debug(ecs* world) {
    zoxd_tag(ViewGrid);
    zoxd_tag(ControlPad);
    zoxd_tag(ViewRealmBlocks);
    zoxd(RealmBlocksView);
    zoxd_nf_tag(SettingNpcGizmos);
    zoxd_tag(DrawModelSheet);
    zoxd(ModelSheet);
}
