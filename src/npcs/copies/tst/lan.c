// tst: network_lan_npcs, a room's npcs are its host's: they're round every player, and everyone has the same ones
//  - each machine has the same bare land, streamed round its own player. Client 1 and 2 are 12 chunks from the host
//  - none lives on a client's land by itself. The host has some round the clients, where only its peers' land is
//  - the host stops them all: each client has every one that's near it, of its kind and seed, where it stands to the centimetre a rest is said to (share_band_rest):
//    one is said to rest as it rolls out its last few millimetres
//  - what a machine has it writes down where the others can read it (machines.c zox_tst_meet's folder), not by the network that's tested
//  - run: bash bsh/tst.sh network_lan_npcs
#define zox_tst_lan_npcs_column 12
#define zox_tst_lan_npcs_near 2     // columns from the clients that are compared: past it one may just have come or gone
static entity zox_tst_lan_npcs_player = 0;
static entity zox_tst_lan_npcs_character = 0;
static entity zox_tst_lan_npcs_link = 0;
static byte zox_tst_lan_npcs_stage = 0;

typedef struct {
    uint seed, monster;
    float x, y, z;
} zox_tst_lan_npc;

static float3 zox_tst_lan_npcs_at(ecs* world, int column) {
    const float chunk = octree_size(zox_getv(zox_tst_world_terrain, NodeDepth)) * zox_getv(zox_tst_world_terrain, BlockScale);
    return (float3) { (column + 0.5f) * chunk, chunk * 0.5f, chunk * 0.5f };
}

// those near the clients, copies or not
static int zox_tst_lan_npcs_here(ecs* world, zox_tst_lan_npc* npcs, int most, int* brains) {
    int count = 0;
    *brains = 0;
    zox_each_begin(NpcMade);
        const entity chunk = zox_get_link(world, e, ChunkLink);
        *brains += zox_has(e, Npc);
        if (!zox_valid(chunk) || zox_has(e, MeshFadeOut) || count == most) {
            continue;
        }
        const int3 at = zox_getv(chunk, ChunkPosition);
        if (int2_distance((int2) { at.x, at.z }, (int2) { zox_tst_lan_npcs_column, 0 }) <= zox_tst_lan_npcs_near) {
            const float3 place = zox_getv(e, Position3D);
            npcs[count++] = (zox_tst_lan_npc) { zox_getv(e, NpcMade).x, zox_has(e, Monster), place.x, place.y, place.z };
        }
    zox_each_end();
    return count;
}

static FILE* zox_tst_lan_npcs_file(const char* mode) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/npcs", getenv("zox_tst_meet") ? getenv("zox_tst_meet") : "");
    return fopen(path, mode);
}

// how many of the host's aren't here as they are there
static int zox_tst_lan_npcs_missing(ecs* world) {
    zox_tst_lan_npc npcs[256], other;
    int brains, count = zox_tst_lan_npcs_here(world, npcs, 256, &brains), missing = 0, theirs = 0;
    FILE* file = zox_tst_lan_npcs_file("rb");
    while (file && fread(&other, sizeof(other), 1, file) == 1) {
        byte found = 0;
        for (int i = 0; i < count && !found; i++) {
            const float3 off = { npcs[i].x - other.x, npcs[i].y - other.y, npcs[i].z - other.z };
            found = npcs[i].seed == other.seed && npcs[i].monster == other.monster && float3_length(off) <= share_band_rest;
        }
        missing += !found;
        theirs++;
    }
    if (file) {
        fclose(file);
    }
    return missing + (count > theirs ? count - theirs : 0);
}

// each has the land, and is in the room with land round its player: 1 once they are
static byte zox_tst_lan_npcs_begun(ecs* world) {
    const byte me = zox_tst_machine();
    byte* stage = &zox_tst_lan_npcs_stage;
    entity realm, terrain;
    if (!zox_tst_npcs_ready(world, &realm, &terrain)) {
        return 0;
    }
    if (*stage == 0) {
        zox_set_persistent_name(world, realm, "lan_npcs");
        zox_set_link(world, realm, TerrainLink, terrain);
        npc_kinds_share(world);
        max_npcs = 1;       // as many as a chunk takes
        const float3 at = zox_tst_lan_npcs_at(world, me ? zox_tst_lan_npcs_column : 0);
        zox_tst_lan_npcs_player = zox_new();
        zox_tst_lan_npcs_character = zox_new();
        zox_setv(zox_tst_lan_npcs_character, Position3D, at);
        zox_setv(zox_tst_lan_npcs_character, Rotation3D, float4_identity);
        *stage = 1;
        return 0;
    }
    if (*stage == 1) {
        zox_tst_lan_npcs_link = zox_tst_room_ready(world, zox_tst_lan_npcs_player, zox_tst_lan_npcs_character);
        if (!zox_tst_lan_npcs_link) {
            return 0;
        }
        zox_set_parent(world, zox_tst_lan_npcs_link, realm);    // as a game's is
        const entity streamer = spawn_streamer(world, prefab_streamer, terrain, zox_getv(zox_tst_lan_npcs_character, Position3D));
        zox_setv(streamer, StreamerLevel, stream_level_tunk);
        zox_setv(streamer, StreamerFar, 5);
        *stage = 2;
        return 0;
    }
    return 1;
}

static void zox_tst_lan_npcs_stop(ecs* world) {
    entity_array_d* npcs = zox_each_collect(world, zox_id(NpcMade));     // to change them after: it takes effect at once here
    for (size_t i = 0; i < npcs->size; i++) {
        const entity e = npcs->data[i];
        zox_remove(e, Npc);
        zox_remove(e, Jumper);
        zox_setm(e, MoveDirection, float3_zero);
        zox_setm(e, FaceDirection, float3_zero);
    }
    dispose_entity_array_d(npcs);
}

// once those the host stopped stand it says where they do: 1 once the others have them there
//  - first: from which program on they're compared
static byte zox_tst_lan_npcs_same(ecs* world, byte hosts, uint first) {
    if (zox_tst_lan_npcs_stage == 3) {
        zox_tst_waiting = "all of them to stand";
        byte stands = 1;
        zox_each_begin(ShareOften);
            stands &= !zox_getv(e, ShareOften).moving && zox_getv(e, ShareOften).still;
        zox_each_end();
        if (hosts && !stands) {
            return 0;
        }
        zox_tst_lan_npc npcs[256];
        int brains;
        const int count = zox_tst_lan_npcs_here(world, npcs, 256, &brains);
        FILE* file = hosts ? zox_tst_lan_npcs_file("wb") : NULL;
        if (file) {
            fwrite(npcs, sizeof(*npcs), count, file);
            fclose(file);
        }
        if (!zox_tst_meet_from("stood", first)) {
            return 0;
        }
        zox_tst_lan_npcs_stage = 4;
        return 0;
    }
    zox_tst_waiting = "the host's npcs where they stand";
    return !zox_tst_lan_npcs_missing(world) && zox_tst_meet_from("same", first);
}

static byte zox_tst_network_lan_npcs_ready(ecs* world) {
    const byte me = zox_tst_machine();
    if (!zox_tst_lan_npcs_begun(world)) {
        return 0;
    }
    zox_tst_lan_npc npcs[256];
    int brains;
    const int count = zox_tst_lan_npcs_here(world, npcs, 256, &brains);
    zox_tst_check(!me || !brains, "[%i] npcs live on a client's own", brains);
    if (zox_tst_lan_npcs_stage == 2) {
        zox_tst_waiting = "npcs round the clients, on every machine";
        if (count < 8 || !zox_tst_meet("there")) {
            return 0;
        }
        if (!me) {
            zox_tst_lan_npcs_stop(world);
        }
        zox_tst_lan_npcs_stage = 3;
        return 0;
    }
    return zox_tst_lan_npcs_same(world, !me, 0);
}

static void zox_tst_network_lan_npcs_check(ecs* world) {
    zox_tst_lan_npc npcs[256];
    int brains;
    const int count = zox_tst_lan_npcs_here(world, npcs, 256, &brains), missing = zox_tst_lan_npcs_missing(world);
    zox_log("[tst] [%i] npcs near the clients, [%i] not as the host's are", count, missing);
    zox_tst_check(!missing, "[%i] of [%i] npcs aren't the host's or stand elsewhere", missing, count);
}
