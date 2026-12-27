// tst: character_notice, what a player's journal tells them (CharacterNotice) is a toast on their canvas, each time it's set
//  - run: bash bsh/tst.sh character_notice
static void zox_tst_character_notice_check(ecs* world) {
    const entity canvas = zox_new(), player = zox_new();
    zox_setv(canvas, PixelSize, ((int2) { 640, 360 }));
    zox_set_link(world, player, CanvasLink, canvas);
    zox_setv(player, CharacterNotice, character_notice_not_saved);
    const entity first = zox_get_child_by_id(world, canvas, zox_id(Toast));
    zox_tst_check(zox_valid(first), "not told its character didn't save");
    if (zox_valid(first)) {
        zox_delete(first);
    }
    zox_setv(player, CharacterNotice, character_notice_not_saved);
    zox_tst_check(zox_valid(zox_get_child_by_id(world, canvas, zox_id(Toast))), "not told the second time");
    zox_delete(player);
    zox_delete(canvas);
}
