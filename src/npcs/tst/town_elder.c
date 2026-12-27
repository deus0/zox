// tst: town_elder, a town has one elder, who takes in the quest to find it (sys/elder.c)
//  - the town of town_villagers: its four chunks have one between them, standing on its middle, with its own kind of quest
//      (FindQuest) to talk about; no other villager has one
//  - gone (deleted, as the dead are), the town has another: the same person, by its seed
//  - run: bash bsh/tst.sh town_elder
static entity zox_tst_elder_first;
static uint zox_tst_elder_seed;
static int zox_tst_elder_step;

static int zox_tst_elders(ecs* world, entity* elder) {
    int count = 0;
    for (int i = 0; i < zox_tst_tv_chunks; i++) {
        zox_each_link(world, zox_tst_tv_chunk[i], ChunkCharacters, npc) {
            if (zox_valid(npc) && zox_has(npc, Elder)) {
                *elder = npc;
                count++;
            }
        }
    }
    return count;
}

static byte zox_tst_town_elder_ready(ecs* world) {
    entity elder = 0;
    if (zox_tst_elder_step == 0) {
        if (!zox_tst_town_villagers_ready(world)) {
            return 0;
        }
        const int count = zox_tst_elders(world, &elder);
        zox_tst_check(count == 1, "the town has [%i] elders", count);
        if (!elder) {
            return 1;
        }
        zox_tst_elder_first = elder;
        zox_tst_elder_step = 1;
        return 0;
    }
    if (zox_tst_elder_step == 1) {
        zox_tst_waiting = "the elder's dialogue";
        const entity tree = zox_get_link(world, zox_tst_elder_first, Dialogue);
        if (!tree) {
            return 0;
        }
        const entity quest = zox_get_link(world, tree, QuestLink);
        zox_tst_check(zox_has(zox_tst_elder_first, QuestGiver) && zox_valid(quest) && zox_has(quest, FindQuest),
            "the elder doesn't take in the find quest");
        const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
        const int3 block = real_position_to_block_position(zox_getv(zox_tst_elder_first, HomePosition), scale);
        const int middle = zox_tst_tv_length * zox_tst_tv_side / 2;
        zox_tst_check(block.x == middle && block.z == middle && block.y == 4, "its place is [%ix%ix%i], not on the middle",
            block.x, block.y, block.z);
        zox_tst_elder_seed = zox_getv(zox_tst_elder_first, Seed);
        zox_delete(zox_tst_elder_first);
        zox_tst_elder_step = 2;
        return 0;
    }
    zox_tst_waiting = "another elder";
    return zox_tst_elders(world, &elder) && elder != zox_tst_elder_first;
}

static void zox_tst_town_elder_check(ecs* world) {
    entity elder = 0;
    const int count = zox_tst_elders(world, &elder);
    zox_tst_check(count == 1, "the town has [%i] elders after its first went", count);
    zox_tst_check(elder && zox_getv(elder, Seed) == zox_tst_elder_seed, "the next elder is someone else");
    int others = 0;
    for (int i = 0; i < zox_tst_tv_chunks; i++) {
        zox_each_link(world, zox_tst_tv_chunk[i], ChunkCharacters, npc) {
            const entity tree = zox_valid(npc) && !zox_has(npc, Elder) ? zox_get_link(world, npc, Dialogue) : 0;
            const entity quest = tree ? zox_get_link(world, tree, QuestLink) : 0;
            others += zox_valid(quest) && zox_has(quest, FindQuest);
        }
    }
    zox_tst_check(!others, "[%i] villagers take in the find quest too", others);
}

void zox_tsts_town_elder(ecs* world) {
    zox_tst_add("town_elder", zox_tst_town_elder_ready, zox_tst_town_elder_check, 120);
    zox_tst_set_setup("town_elder", NULL, 1);
}
