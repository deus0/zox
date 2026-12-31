// tst: turret_keeps, a turret's level, xp and who placed it are its block's, in an air chunk (air_chunk.c)
//  - placed by a player's character (a bare one): on its side (AllyLink)
//  - given xp past its next level: up one, harder hitting; what's left over kept
//  - its chunk's file read back and its block put in again with that: as it was, its placer's side a new character's once
//    they have one (a respawn)
//  - run: bash bsh/tst.sh turret_keeps
#define zox_tst_tkeeps_left 2.5f        // xp over its level

static inline byte3 zox_tst_tkeeps_at() {
    return zox_tst_tplace_at(3);        // on top of the middle block
}

// a player without a game, its character the turret's placer
static void zox_tst_tkeeps_player(ecs* world, zox_tst_turret* t) {
    t->player = zox_new();
    zox_add(t->player, Player);
    zox_link(world, t->player, CharacterLink, t->user);
    zox_link(world, t->user, PlayerLink, t->player);
    zox_players[0] = t->player;
    players_playing = 1;
}

// its chunk's file, as chunk3_save_system writes it, read back: its block's data into kept
static byte zox_tst_tkeeps_file(ecs* world, entity chunk, byte* kept) {
    char filename[128];
    get_chunk_filename(filename, zox_getv(chunk, ChunkPosition));
    char* path = join_path(zox_get(zox_tst_world_realm, FolderPath)->value, filename);
    FILE* file = fopen(path, "wb");
    if (file) {
        save_chunk_voxels(world, file, chunk_voxels_of(world, chunk), zox_get(zox_tst_world_realm, BlockLinks));
        save_block_datas(file, zox_get(chunk, BlockDatas));
        fclose(file);
    }
    free(path);
    VoxelNode voxels = octree_leaf_init(0);
    BlockDatas datas = { 0 };
    ActiveOctree actives = octree_leaf_init(0);
    byte length = 0;
    if (load_chunk(world, zox_tst_world_realm, zox_getv(chunk, ChunkPosition), zox_getv(chunk, NodeDepth), (chunk_voxels) { &voxels }, &datas, &actives)) {
        const byte* data = get_block_data_bytes(&datas, zox_tst_tkeeps_at(), &length);
        if (length <= turret_data_length) {
            memcpy(kept, data, length);
        }
    }
    collapse_ActiveOctree(&actives);
    collapse_VoxelNode(&voxels);
    free(datas.value);
    return length;
}

static void zox_tst_tkeeps_check_turret(ecs* world, entity block, entity turret, const char* when) {
    const entity soul = zox_tst_turret_under(world, turret, zox_id(StatSoul)), skill = zox_tst_turret_under(world, turret, zox_id(Skill));
    const float level = zox_getv(soul, StatValue), xp = zox_getv(soul, ExperienceValue), next = zox_getv(soul, ExperienceMax);
    zox_tst_check(level == 2 && fabsf(xp - zox_tst_tkeeps_left) < 0.001f, "%s it's level [%.0f] with [%.2f] xp", when, level, xp);
    zox_tst_check(next == experience_max_next(zox_experience_max_start), "%s its next level is at [%.1f]", when, next);
    const float damage = zox_getv(skill, SkillDamage), more = zox_tst_turret_damage * (1 + turret_level_gain);
    zox_tst_check(fabsf(damage - more) < 0.001f, "%s its damage is [%.2f], not [%.2f]", when, damage, more);
    const float health = zox_getv(turret, StatValue);
    zox_tst_check(fabsf(health - turret_health(world, block, 2)) < 0.001f, "%s its health is [%.2f]", when, health);
}

static byte zox_tst_turret_keeps_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    const entity chunk = zox_tst_air_chunk(world);
    zox_tst_turret* t = chunk ? zox_tst_turret_state(world, zox_tst_world_realm) : NULL;
    if (!t) {
        return 0;
    }
    zox_tst_progress(t->stage);
    const entity turret = zox_tst_turret_vode(world, chunk, zox_tst_tkeeps_at());
    const entity soul = zox_valid(turret) ? zox_tst_turret_under(world, turret, zox_id(StatSoul)) : 0;
    if (t->stage == 0) {
        zox_tst_tplace_build(world, t, chunk);
        t->index = 3;
        zox_tst_tplace_aim(world, t, chunk);
        zox_tst_tkeeps_player(world, t);
        t->stage = 1;
    } else if (t->stage == 1) {
        zox_tst_waiting = "its user's ray on the block";
        if (zox_tst_tplace_aimed(world, t, chunk)) {
            item_place(world, t->item, t->user);
            t->stage = 2;
        }
    } else if (t->stage == 2) {
        zox_tst_waiting = "the turret placed";
        if (zox_valid(soul)) {
            zox_tst_check(zox_get_link(world, turret, AllyLink) == t->user, "it isn't on its placer's side");
            zox_setv(soul, ExperienceValue, zox_getv(soul, ExperienceMax) + zox_tst_tkeeps_left);
            zox_add(soul, DataDirty);
            t->stage = 3;
        }
    } else if (t->stage == 3) {
        zox_tst_waiting = "its next level";
        if (zox_getv(soul, StatValue) < 2 || zox_has(soul, DataDirty)) {
            return 0;
        }
        zox_tst_tkeeps_check_turret(world, t->block, turret, "levelled");
        t->kept = zox_tst_tkeeps_file(world, chunk, t->data);
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = 0, .position = zox_tst_tkeeps_at() });
        t->head = turret;
        t->stage = 4;
    } else if (t->stage == 4) {
        zox_tst_waiting = "the turret gone";
        if (!zox_valid(t->head)) {
            zox_set_link(world, t->player, CharacterLink, 0);
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = zox_getv(t->block, BlockIndex),
                .position = zox_tst_tkeeps_at(), .data = t->data[0] });
            t->stage = 5;
        }
    } else if (t->stage == 5) {
        zox_tst_waiting = "its block in again";
        byte length;
        if (get_block_data_bytes(zox_get(chunk, BlockDatas), zox_tst_tkeeps_at(), &length)) {
            zox_tst_check(!zox_valid(turret), "its block vox was there before its data");
            set_block_data_bytes(zox_getm(chunk, BlockDatas), zox_tst_tkeeps_at(), t->data, t->kept);
            t->stage = 6;
        }
    } else if (t->stage == 6) {
        zox_tst_waiting = "the turret back";
        if (zox_valid(soul)) {
            zox_tst_tkeeps_check_turret(world, t->block, turret, "loaded");
            zox_tst_check(!zox_is_linked_any(world, turret, AllyLink), "it's on a side with its placer away");
            t->user = zox_new();
            zox_link(world, t->player, CharacterLink, t->user);
            t->stage = 7;
        }
    } else {
        zox_tst_waiting = "its placer's new character's side";
        return zox_get_link(world, turret, AllyLink) == t->user;
    }
    return 0;
}

static void zox_tst_turret_keeps_check(ecs* world) {
    const byte stage = zox_get(zox_tst_world_realm, TstTurret)->value.stage;
    zox_tst_check(stage == 7, "stopped at stage [%i]", stage);
    zox_players[0] = 0;
    players_playing = 0;
}
