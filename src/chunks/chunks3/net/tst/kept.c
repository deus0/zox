// tst: network_edits_kept, one who takes a room over has it saved from then on, in a folder of its own for that seed and room
//  - bare: as network_edits, the client's realm has no folder, and there's one on the disk of its seed that's its player's own. The host edits
//    a block and leaves. The client has two chunks, one of them edited
//  - its folder has the info of a realm that was taken over, the edit of before and one made since, and the chunk that was edited. The
//    player's own has what it had
//  - a realm opened from it has both edits
//  - the same room taken over again, by a realm that knows only another edit: the same folder, and all three are there and in the realm
//  - run: bash bsh/tst.sh network_edits_kept
#define zox_tst_nkept_seed 7177
static byte zox_tst_nkept_stage = 0;
static uint zox_tst_nkept_room = 0;
static char zox_tst_nkept_own[max_path_characters], zox_tst_nkept_folder[max_path_characters];
static entity zox_tst_nkept_player = 0;

// a machine's realm as a client's is: with a seed, saved nowhere
static void zox_tst_nkept_realm(ecs* world, byte machine) {
    zox_tst_nedits_machine* m = &zox_tst_nedits[machine];
    set_FolderPath(world, m->realm, "");
    zox_setv(m->realm, Seed, zox_tst_nkept_seed);
    zox_setv(m->realm, WorldHeight, world_height_default);
    zox_add(m->realm, Realm);
    zox_set_parent(world, m->terrain, m->realm);
    zox_link(world, m->terrain, RealmLink, m->realm);
}

static entity zox_tst_nkept_chunk_at(ecs* world, entity terrain, int3 place) {
    const entity e = zox_ins(world, prefab_chunk_textured);
    zox_set_parent(world, e, terrain);
    zox_setv(e, ChunkPosition, place);
    zox_setv(e, NodeDepth, 4);
    zox_add(e, Saver);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, place, e);
    return e;
}

static byte zox_tst_nkept_has_file(const char* folder, const char* name) {
    char path[max_path_characters + 64];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    return file_exists(path);
}

static byte zox_tst_network_edits_kept_ready(ecs* world) {
    byte* stage = &zox_tst_nkept_stage;
    const int3 a = { 1, 0, 0 }, b = { 2, 0, 0 }, c = { 3, 0, 0 };
    zox_tst_nedits_machine* client = &zox_tst_nedits[1];
    if (*stage == 0) {
        char saves[512];
        get_save_directory(game_name, saves, sizeof(saves));
        snprintf(zox_tst_nkept_own, sizeof(zox_tst_nkept_own), "%s/%i", saves, zox_tst_nkept_seed);
        zox_mkdirs(zox_tst_nkept_own);
        save_realm_info(zox_tst_nkept_own, &(RealmInfo) { .seed = zox_tst_nkept_seed, .name = "Own" });
        zox_tst_nedits_begun(world, 3);
        zox_tst_nkept_realm(world, 1);
        *stage = 1;
    } else if (*stage == 1) {
        zox_tst_waiting = "the client in the room";
        if (!zox_tst_nedits_joined(world, 1)) {
            return 0;
        }
        zox_tst_nkept_room = zox_getv(client->link, NetRoomId);
        snprintf(zox_tst_nkept_folder, sizeof(zox_tst_nkept_folder), "%s_%u", zox_tst_nkept_own, zox_tst_nkept_room);
        zox_tst_nkept_chunk_at(world, client->terrain, a);
        zox_link(world, client->link, NetLink, zox_tst_nkept_player = zox_new());
        zox_tst_nedits_make(world, 0, a, 2, 5);
        *stage = 2;
    } else if (*stage == 2) {
        zox_tst_waiting = "the host's edit on both";
        if (!zox_tst_nedits_all_have(world, a, 2, 5)) {
            return 0;
        }
        zox_tst_check(!has_path_directory(zox_tst_nkept_folder), "a client's realm is saved");
        net_leave(world, zox_get_link(world, zox_tst_nedits[0].link, NetLink));
        *stage = 3;
    } else if (*stage == 3) {
        zox_tst_waiting = "the client to host";
        if (!zox_has(client->link, NetRoom)) {
            return 0;
        }
        zox_tst_nedits_make(world, 1, b, 3, 6);
        *stage = 4;
    } else if (*stage == 4) {
        zox_tst_waiting = "its folder, with both edits and the chunk";
        if (!zox_tst_nkept_has_file(zox_tst_nkept_folder, "edits_1_0_0.dat") || !zox_tst_nkept_has_file(zox_tst_nkept_folder, "edits_2_0_0.dat") ||
            !zox_tst_nkept_has_file(zox_tst_nkept_folder, "chunk_1_0_0.dat"))
        {
            return 0;
        }
        RealmInfo info;
        zox_tst_check(load_realm_info(zox_tst_nkept_folder, &info) && info.taken && info.seed == zox_tst_nkept_seed,
            "its info says seed [%u] taken [%i]", info.seed, info.taken);
        zox_tst_check(zox_tst_nkept_has_file(zox_tst_nkept_folder, "blocks.txt"), "its blocks' order isn't saved");
        const byte news = zox_getv(zox_tst_nkept_player, NetNews);
        zox_tst_check(news == net_news_kept, "its player was told [%i], not that it's saved", news);
        // closed, and opened again from its folder
        zox_set_ptr(client->realm, BlockLinks, ((BlockLinks) { 0 }));      // the blocks are the other realms' too, they'd go with it
        zox_delete(client->link);
        zox_delete(client->terrain);
        zox_delete(client->realm);
        *stage = 5;
    } else if (*stage == 5) {
        zox_tst_waiting = "the realm gone";
        if (zox_alive(client->realm) || zox_alive(client->terrain)) {
            return 0;
        }
        zox_tst_nedits_spawn(world, &zox_tst_nedits[1], 3);
        set_FolderPath(world, client->realm, zox_tst_nkept_folder);
        *stage = 6;
    } else if (*stage == 6) {
        zox_tst_waiting = "both edits in the realm opened again";
        if (!zox_tst_nedits_has(world, 1, a, 2, 5) || !zox_tst_nedits_has(world, 1, b, 3, 6)) {
            return 0;
        }
        // the same room again
        zox_tst_nkept_realm(world, 2);
        zox_tst_nedits_make(world, 2, a, 1, 9);
        zox_tst_nedits_make(world, 2, c, 1, 7);
        *stage = 7;
    } else if (*stage == 7) {
        zox_tst_waiting = "the other realm's edits";
        if (!zox_tst_nedits_has(world, 2, a, 1, 9) || !zox_tst_nedits_has(world, 2, c, 1, 7)) {
            return 0;
        }
        const entity room = zox_tst_nedits[2].link = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_set_parent(world, room, zox_tst_nedits[2].realm);
        zox_setv(room, NetRoomId, zox_tst_nkept_room);
        zox_setv(room, NetRoomTurn, net_turn_next(0, 1));
        zox_add(room, NetRoom);
        *stage = 8;
    } else {
        zox_tst_waiting = "the edit from before, in the realm that took it over again";
        return zox_tst_nedits_has(world, 2, b, 3, 6) && zox_tst_nkept_has_file(zox_tst_nkept_folder, "edits_3_0_0.dat");
    }
    return 0;
}

static void zox_tst_network_edits_kept_check(ecs* world) {
    const char* folder = zox_get(zox_tst_nedits[2].realm, FolderPath)->value;
    zox_tst_check(!strcmp(folder, zox_tst_nkept_folder), "taken over again it's in [%s], not [%s]", folder, zox_tst_nkept_folder);
    zox_tst_check(zox_tst_nedits_has(world, 2, (int3) { 1, 0, 0 }, 1, 9), "the edit from before is over the one made since");
    RealmInfo own;
    zox_tst_check(load_realm_info(zox_tst_nkept_own, &own) && !own.taken && !strcmp(own.name, "Own"), "the player's own realm is another");
    FileList files = get_files(zox_tst_nkept_own, 1);
    zox_tst_check(files.count == 1, "the player's own realm has [%i] files, not its one", files.count);
    free_files(&files);
}
