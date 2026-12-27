// tst: realm_save_path, the save folder's fit in its path (huds/ins/realm_new.c): a long one is refused, not cut
//  - 511 letters fit the 512 byte path and copy whole, 512 is refused
//  - run: bash bsh/tst.sh realm_save_path
static byte zox_tst_realm_save_path_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_realm_save_path_check(ecs* world) {
    (void) world;
    char folder[513];
    FolderPath path = { };
    memset(folder, 'a', 511);
    folder[511] = 0;
    zox_tst_check(realm_save_path(&path, folder) == 1, "a 511 character folder is refused, it fits");
    zox_tst_check(!strcmp(path.value, folder), "the 511 character folder isn't copied whole");
    memset(folder, 'a', 512);
    folder[512] = 0;
    zox_tst_check(realm_save_path(&path, folder) == 0, "a 512 character folder is taken, it doesn't fit");
}
