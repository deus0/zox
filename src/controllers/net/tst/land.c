// tst: network_peer_land, a host has land round each peer of its room, which goes with it and leaves the host's own be
//  - a bare realm and terrain, a streamer at its middle for the host's player, a peer whose client was never there: its place is all there is
//  - nothing heard of it yet: no land for it, or it'd be at the middle of the world
//  - 12 chunks off it has land, no further than it has to be. 12 chunks further that's where it is, and what it left goes
//  - run: bash bsh/tst.sh network_peer_land
static entity zox_tst_peer_land_streamer = 0;
static entity zox_tst_peer_land_peer = 0;
static byte zox_tst_peer_land_stage = 0;

static float3 zox_tst_peer_land_at(ecs* world, entity terrain, int column) {
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    return (float3) { (column + 0.5f) * chunk, chunk * 0.5f, chunk * 0.5f };
}

static byte zox_tst_peer_land_column(ecs* world, entity terrain, int column) {
    const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { column, 0 });
    return zox_valid(tunk) && !zox_has(tunk, TunkUnloading);
}

byte zox_tst_network_peer_land_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!zox_valid(terrain)) {
        return 0;
    }
    byte* stage = &zox_tst_peer_land_stage;
    if (*stage == 0) {
        terrain_lod_far = 16;       // the program these run in has 3: less than a peer has
        const entity realm = zox_get_parent(world, terrain), room = zox_ins(world, prefab_net_room);
        zox_set_link(world, realm, TerrainLink, terrain);
        zox_set_parent(world, room, realm);
        const entity e = zox_tst_peer_land_peer = zox_ins(world, prefab_net_peer);
        zox_set_parent(world, e, room);
        zox_setv(e, Position3D, float3_zero);
        zox_link(world, e, NetBodyLink, zox_new());     // it stands for itself, no character is made
        zox_setv(e, NetLastSeen, zox_net_clock());
        zox_tst_peer_land_streamer = spawn_streamer(world, prefab_streamer, terrain, zox_tst_peer_land_at(world, terrain, 0));
        zox_setv(zox_tst_peer_land_streamer, StreamerLevel, stream_level_tunk);
        zox_setv(zox_tst_peer_land_streamer, StreamerFar, 3);
        *stage = 1;
        return 0;
    }
    const entity e = zox_tst_peer_land_peer;
    zox_setv(e, NetLastSeen, zox_net_clock());      // nobody's there to be heard
    const float3 own = zox_tst_peer_land_at(world, terrain, 0);
    if (*stage == 1) {
        zox_tst_waiting = "the host's own land";
        if (zox_has(terrain, Loading) || zox_tst_streamers_loaded(world, terrain, own) < 9) {
            return 0;
        }
        zox_tst_check(!zox_has(e, Streamer), "a peer nothing was heard of has land");
        zox_setv(e, NetPosition, zox_tst_peer_land_at(world, terrain, 12));
        zox_setv(e, NetTick, 1);
        *stage = 2;
        return 0;
    }
    if (*stage == 2) {
        zox_tst_waiting = "land round the peer";
        if (zox_tst_streamers_loaded(world, terrain, zox_tst_peer_land_at(world, terrain, 12)) < 9 ||
            !zox_tst_peer_land_column(world, terrain, 12 + zox_net_land_far))
        {
            return 0;
        }
        zox_tst_check(!zox_tst_peer_land_column(world, terrain, 13 + zox_net_land_far), "it has land further than things are told of");
        zox_setv(e, NetPosition, zox_tst_peer_land_at(world, terrain, 24));
        *stage = 3;
        return 0;
    }
    zox_tst_waiting = "land where the peer went, none where it was";
    return zox_tst_streamers_loaded(world, terrain, zox_tst_peer_land_at(world, terrain, 24)) == 9 &&
        !zox_tst_peer_land_column(world, terrain, 12);
}

void zox_tst_network_peer_land_check(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    const int loaded = zox_tst_streamers_loaded(world, terrain, zox_tst_peer_land_at(world, terrain, 0));
    zox_tst_check(loaded == 9, "the host has [%i] of its own 9 columns", loaded);
    zox_tst_check(zox_get_link(world, zox_tst_peer_land_peer, TerrainLink) == terrain, "the peer is in no land");
}
