// tst: sharing_near, a peer is told of what's near it, and that it's gone once it's far
//  - a bare land of 12 chunks in a row, a thing in each, one more that's for all in the last, a peer at one end walking to the other and back
//  - it has what's 3 columns away at most. Told already, 4: walking to and fro over an edge tells it nothing
//  - a thing that walks to it and off again does the same, and one in no chunk is near nobody
//  - one asking late, where the first is, has just what the first has
//  - sharing_near_first: 500 things a column. No more than 8 kB of new ones goes at once, all of a column before the next's
//  - no systems: what they'd call is called here
//  - run: bash bsh/tst.sh sharing_near
enum { zox_tst_sharing_columns = 12 };

// it's there, and has looked all round
static void zox_tst_sharing_walk(ecs* world, entity e, entity terrain, int column) {
    share_watch(world);
    zox_setv(e, Position3D, zox_tst_sharing_column(column));
    zox_set_link(world, e, TerrainLink, terrain);
    for (int i = 0; i <= share_near_distance; i++) {
        zox_tst_sharing_frame(world);
    }
}

// what it was told since the last time: how many came and how many went
static int2 zox_tst_sharing_said(ecs* world, entity e) {
    trees_buffer said = zox_tst_sharing_told(world, e);
    int2 counts = { 0, 0 };
    size_t at = 0;
    byte kind;
    trees_cursor entry;
    while (share_next_entry(&said, &at, &kind, &entry)) {
        counts.x += kind == share_entry_tree;
        counts.y += kind == share_entry_gone;
    }
    free(said.data);
    return counts;
}

// the columns whose thing a peer has, a bit each
static uint zox_tst_sharing_has(ecs* world, entity e, const entity* things) {
    uint has = 0;
    for (int i = 0; i < zox_tst_sharing_columns; i++) {
        const ID* id = zox_get(things[i], ID);
        has |= (id && trees_thing_number(&zox_getv(e, SharePeer)->told, id->value) ? 1u : 0) << i;
    }
    return has;
}

static void zox_tst_sharing_near_check(ecs* world) {
    const entity kind = zox_tst_sharing_kind(world);
    entity chunks[zox_tst_sharing_columns], things[zox_tst_sharing_columns];
    const entity terrain = zox_tst_sharing_land(world, chunks, zox_tst_sharing_columns);
    for (int i = 0; i < zox_tst_sharing_columns; i++) {
        things[i] = zox_ins(world, kind);
        zox_setv(things[i], ShareTestInt, i);
        zox_tst_sharing_put(world, things[i], chunks[i]);
        share(world, things[i]);
    }
    zox_add(zox_id(ShareTestAll), Shared);
    zox_add(zox_id(ShareTestAll), SharedAll);
    const entity all = zox_ins(world, kind), nowhere = zox_ins(world, kind);
    zox_add(all, ShareTestAll);
    share(world, all);
    share(world, nowhere);
    const entity to = zox_tst_sharing_peer(world), late = zox_tst_sharing_peer(world);
    zox_getv(late, SharePeer)->asked = 0;

    // in no land yet: only what's for all
    zox_setv(to, Position3D, float3_zero);
    int2 said = zox_tst_sharing_said(world, to);
    zox_tst_check(said.x == 1 && trees_thing_number(&zox_getv(to, SharePeer)->told, zox_getv(all, ID)),
        "nowhere yet, it was told of [%i], not of what's for all alone", said.x);
    zox_tst_sharing_walk(world, to, terrain, 0);
    uint has = zox_tst_sharing_has(world, to, things);
    zox_tst_check(has == 0xf, "at column 0 it has [%x], not what's 3 away", has);
    said = zox_tst_sharing_said(world, to);
    zox_tst_check(said.x == 4 && !said.y, "[%i] came and [%i] went as it got there", said.x, said.y);
    // over an edge and back, some times
    zox_tst_sharing_walk(world, to, terrain, 1);
    said = zox_tst_sharing_said(world, to);
    zox_tst_check(said.x == 1 && !said.y, "a column on [%i] came and [%i] went, not one and none", said.x, said.y);
    for (byte i = 0; i < 6; i++) {
        zox_tst_sharing_walk(world, to, terrain, i & 1);
    }
    zox_tst_sharing_walk(world, to, terrain, 0);
    said = zox_tst_sharing_said(world, to);
    zox_tst_check(!said.x && !said.y, "to and fro over an edge [%i] came and [%i] went", said.x, said.y);
    // to the other end
    for (int i = 1; i < zox_tst_sharing_columns; i++) {
        zox_tst_sharing_walk(world, to, terrain, i);
        has = zox_tst_sharing_has(world, to, things);
        const uint near = (0x7fu << i) >> 3 & 0xfff, kept = near | (i >= 4 ? 1u << (i - 4) : 0);
        zox_tst_check(has == kept, "at column [%i] it has [%x], expected [%x]", i, has, kept);
    }
    zox_tst_check(trees_thing_number(&zox_getv(to, SharePeer)->told, zox_getv(all, ID)), "what's for all went");
    zox_tst_check(!zox_has(nowhere, ID), "one in no chunk was told");
    // one asking late there
    zox_setv(late, Position3D, zox_tst_sharing_column(11));
    zox_getv(late, SharePeer)->asked = zox_getv(late, SharePeer)->whole = 1;
    zox_tst_sharing_walk(world, late, terrain, 11);
    has = zox_tst_sharing_has(world, late, things);
    zox_tst_check(has == 0xf00, "one that came late has [%x], not what's 3 away", has);
    zox_tst_check(trees_thing_number(&zox_getv(late, SharePeer)->told, zox_getv(all, ID)), "one that came late lacks what's for all");
    // far, it jumps back
    zox_tst_sharing_walk(world, to, terrain, 0);
    has = zox_tst_sharing_has(world, to, things);
    zox_tst_check(has == 0xf, "back at column 0 it has [%x]", has);
    // the thing walks: here, to the margin, off
    zox_tst_sharing_said(world, to);
    const int steps[] = { 3, 4, 3, 5, 4, 3 };
    const int2 expected[] = { { 1, 0 }, { 0, 0 }, { 0, 0 }, { 0, 1 }, { 0, 0 }, { 1, 0 } };
    for (byte i = 0; i < 6; i++) {
        zox_tst_sharing_put(world, things[9], chunks[steps[i]]);
        said = zox_tst_sharing_said(world, to);
        zox_tst_check(int2_equals(said, expected[i]), "a thing walked to column [%i]: [%i] came and [%i] went, expected [%i] and [%i]",
            steps[i], said.x, said.y, expected[i].x, expected[i].y);
    }
    zox_set_link(world, things[9], ChunkLink, 0);
    said = zox_tst_sharing_said(world, to);
    zox_tst_check(!said.x && said.y == 1, "one whose chunk went is still there");
    // changed while nobody was near, it comes as it is
    zox_setv(things[9], ShareTestInt, 90);
    zox_add(nowhere, ShareTestAll);         // nobody was ever near that one
    said = zox_tst_sharing_said(world, to);
    zox_tst_check(said.x == 1, "one that's for all from now on wasn't told, though it's far");
    zox_delete(to);
    zox_delete(late);
    zox_delete(all);
    zox_delete(nowhere);
    for (int i = 0; i < zox_tst_sharing_columns; i++) {
        zox_delete(things[i]);
    }
    zox_delete(terrain);
    zox_delete(kind);
}

static void zox_tst_sharing_near_first_check(ecs* world) {
    enum { each = 500, most = share_coming_max + 1024 };    // what's told is looked at after, so one thing and its names more
    const entity kind = zox_tst_sharing_kind(world);
    entity chunks[4];
    entity* things = malloc(4 * each * sizeof(entity));
    const entity terrain = zox_tst_sharing_land(world, chunks, 4);
    for (int i = 0; i < 4 * each; i++) {    // the furthest are the oldest
        things[i] = zox_ins(world, kind);
        zox_tst_sharing_put(world, things[i], chunks[i / each]);
        share(world, things[i]);
    }
    const entity to = zox_tst_sharing_peer(world);
    share_peer* peer = zox_getv(to, SharePeer);
    share_watch(world);
    zox_setv(to, Position3D, zox_tst_sharing_column(3));     // the last of them
    zox_set_link(world, to, TerrainLink, terrain);
    int told[4] = { 0 }, turns = 0;
    size_t biggest = 0;
    byte order = 1;
    for (; told[0] + told[1] + told[2] + told[3] < 4 * each && turns < 60; turns++) {
        zox_tst_sharing_turn(world);
        zox_tst_sharing_read(world);
        zox_tst_sharing_identify(world);
        biggest = peer->out.length > biggest ? peer->out.length : biggest;
        peer->out.length = 0;       // all of it went
        memset(told, 0, sizeof(told));
        for (int i = 0; i < 4 * each; i++) {
            told[3 - i / each] += trees_thing_number(&peer->told, share_id(world, things[i])) != 0;
        }
        for (byte i = 1; i < 4; i++) {
            order &= !told[i] || told[i - 1] == each;
        }
    }
    zox_tst_check(told[0] + told[1] + told[2] + told[3] == 4 * each, "only [%i %i %i %i] of [%i] each came", told[0], told[1], told[2], told[3], each);
    zox_tst_check(biggest <= most, "[%zu] bytes came at once, [%i] is the most", biggest, most);
    zox_tst_check(order, "a further one came before all the nearer had");
    zox_tst_check(turns > 3, "all of it came in [%i] turns, nothing was spread", turns);
    zox_delete(to);
    for (int i = 0; i < 4 * each; i++) {
        zox_delete(things[i]);
    }
    free(things);
    zox_delete(terrain);
    zox_delete(kind);
}
