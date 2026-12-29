// tst: sharing_moves, a copy follows what moves by few small packets, some lost and some late, and ends just where it ends
//  - in one world: how a thing goes is said to a peer frame by frame and kept, the thing deleted, then said by another peer, each as late as
//    the test has it or never
//  - it stands, walks a straight 6 seconds, turns and walks 2 more, stops for a second, walks back 2 and stops
//  - the copy has a body: only pushes move it. It's never far from where the thing was
//  - sharing_moves_lost: its turn's packet never comes. Then all of them come after what the journal says, or before the thing itself
//  - sharing_moves_bare: things without bodies are moved there
//  - sharing_moves_owner: what's its owner's alone isn't on a copy, nor on its part, and one marked Shared too is told to nobody
//  - sharing_moves_nowhere: a thing whose place isn't one (not a number, or past the world's end) has nothing said of it, and what's
//    said of another beside it is read: one such ended the peer, which lost every copy it had (2026-12-30)
//  - no frames: its clock is the test's own, and what the frames would run is run here
//  - run: bash bsh/tst.sh sharing_moves
enum {
    zox_tst_shared_moves_frames = 60 * 15,
    zox_tst_shared_moves_never = 1 << 20
};

typedef struct {
    trees_buffer said;      // one entry of the journal, or one packet
    uint place;             // where the journal was after
    int frame;
    byte packet;
} zox_tst_shared_moves_word;

typedef struct {
    zox_tst_shared_moves_word words[256];
    int count;
    int packets;
    size_t bytes;
    float3 places[zox_tst_shared_moves_frames];
    float4 rotation;        // its last
} zox_tst_shared_moves;

static double zox_tst_shared_moves_time, zox_tst_shared_moves_delta;
static byte zox_tst_shared_moves_were;     // npcs mark them too

static void zox_tst_shared_moves_begin(ecs* world) {
    zox_tst_shared_moves_time = zox_current_time;
    zox_tst_shared_moves_delta = zox_delta_time;
    zox_current_time = 1000;
    zox_delta_time = 1.0 / 60;
    zox_tst_shared_moves_were = zox_has(zox_id(Position3D), Shared);
    const entity often[] = { zox_id(Position3D), zox_id(Rotation3D) };
    for (byte i = 0; i < 2; i++) {
        zox_add_id(often[i], zox_id(Shared));
        zox_add_id(often[i], zox_id(SharedOften));
    }
}

static void zox_tst_shared_moves_end(ecs* world) {
    zox_current_time = zox_tst_shared_moves_time;
    zox_delta_time = zox_tst_shared_moves_delta;
    const entity often[] = { zox_id(Position3D), zox_id(Rotation3D) };
    for (byte i = 0; i < 2 && !zox_tst_shared_moves_were; i++) {
        zox_remove_id(often[i], zox_id(Shared));
        zox_remove_id(often[i], zox_id(SharedOften));
        zox_remove_id(often[i], zox_id(SharedWatched));
    }
}

static entity zox_tst_shared_moves_kind(ecs* world, byte body) {
    const entity kind = zox_tst_sharing_kind(world);
    zox_setv(kind, Position3D, float3_zero);
    zox_setv(kind, Rotation3D, float4_identity);
    zox_setv(kind, Velocity3D, float3_zero);
    if (body) {
        zox_setv(kind, Acceleration3D, float3_zero);
        zox_setv(kind, Omega3D, float3_zero);
        zox_setv(kind, Alpha3D, float3_zero);
    }
    return kind;
}

// how it goes at a frame
static float3 zox_tst_shared_moves_velocity(int frame) {
    const float seconds = frame / 60.0f;
    return seconds < 1 ? float3_zero : seconds < 7 ? (float3) { 2, 0, 0 } : seconds < 9 ? (float3) { 0, 0, 2 } :
        seconds < 10 ? float3_zero : seconds < 12 ? (float3) { -2, 0, 0 } : float3_zero;
}

static void zox_tst_shared_moves_keep(zox_tst_shared_moves* moves, trees_buffer* from, int frame, uint* place, byte packet) {
    byte kind;
    trees_cursor entry;
    for (size_t at = 0; share_next_entry(from, &at, &kind, &entry) && moves->count < 256; ) {
        zox_tst_shared_moves_word* word = &moves->words[moves->count++];
        *word = (zox_tst_shared_moves_word) { .frame = frame, .packet = packet };
        *place += packet ? 0 : (uint) entry.remaining + 1;
        word->place = *place;
        share_put_at(&word->said, *place, kind, entry.next, entry.remaining);
        moves->packets += packet;
        moves->bytes += packet ? entry.remaining : 0;
    }
    from->length = 0;
}

// a frame of what tells: how things go, then what's noted
static void zox_tst_shared_moves_tell(ecs* world) {
    zox_run(world, zox_id(share_moved_tell_system));
    zox_run(world, zox_id(share_moved_system));
    zox_run(world, zox_id(share_often_system));
    zox_tst_sharing_frame(world);
}

// all it does, and what's said of it. Gone after
static void zox_tst_shared_moves_go(ecs* world, zox_tst_shared_moves* moves, entity kind, ulong* id) {
    const entity thing = zox_ins(world, kind), to = zox_tst_sharing_peer(world), untold = zox_tst_sharing_peer(world);
    zox_getv(untold, SharePeer)->asked = 0;
    share_peer* peer = zox_getv(to, SharePeer);
    float3 place = { 100, 0, 5 };
    uint heard = 0;
    zox_setv(thing, Position3D, place);
    share(world, thing);
    for (int i = 0; i < zox_tst_shared_moves_frames; i++) {
        zox_current_time += 1.0 / 60;
        const float3 velocity = zox_tst_shared_moves_velocity(i);
        place = float3_add(place, float3_scale(velocity, 1.0f / 60));
        zox_setm(thing, Position3D, place);
        zox_setm(thing, Velocity3D, velocity);
        if (float3_length(velocity)) {
            zox_setm(thing, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(velocity.x, velocity.z)));
        }
        moves->places[i] = place;
        zox_tst_shared_moves_tell(world);
        zox_tst_shared_moves_keep(moves, &peer->out, i, &heard, 0);
        zox_tst_shared_moves_keep(moves, &peer->moves, i, &heard, 1);
    }
    moves->rotation = zox_getv(thing, Rotation3D);
    zox_tst_check(!zox_getv(untold, SharePeer)->moves.length, "a peer that hasn't the thing was told how it goes");
    *id = zox_getv(thing, ID);
    zox_delete(thing);
    zox_delete(to);
    zox_delete(untold);
}

typedef struct {
    float worst;            // metres from where the thing was
    float ended;
    int set;                // frames it was moved, not pushed
    int jumped;             // of them, further than it may be put as it stops
    byte broken;
    byte there;             // the last frame has it, and just as it was
} zox_tst_shared_moves_came;

// it's said to a peer, each word as many frames late as late has it
static zox_tst_shared_moves_came zox_tst_shared_moves_come(ecs* world, const zox_tst_shared_moves* moves, ulong id, const int* late) {
    zox_tst_shared_moves_came came = { 0 };
    const entity from = zox_tst_sharing_peer(world);
    share_peer* peer = zox_getv(from, SharePeer);
    for (int i = 0; i < zox_tst_shared_moves_frames; i++) {
        zox_current_time += 1.0 / 60;
        for (int j = 0; j < moves->count; j++) {
            const zox_tst_shared_moves_word* word = &moves->words[j];
            if (word->frame + late[j] == i) {
                trees_put(word->packet ? &peer->moved : &peer->in, word->said.data, word->said.length);
            }
        }
        const entity copy = resolve_entity_id(world, id);
        const float3 before = copy ? zox_getv(copy, Position3D) : float3_zero, velocity = copy ? zox_getv(copy, Velocity3D) : float3_zero;
        zox_run(world, zox_id(share_moved_hear_system));
        share_hear(world, from);
        if (!copy) {
            continue;
        }
        zox_run(world, zox_id(share_steer_system));
        zox_run(world, zox_id(share_steer_bare_system));
        came.set += !float3_equals(before, zox_getv(copy, Position3D)) || !float3_equals(velocity, zox_getv(copy, Velocity3D));
        came.jumped += float3_distance(before, zox_getv(copy, Position3D)) > share_steer_there * 1.01f;
        zox_run(world, zox_id(acceleration3_system));
        zox_run(world, zox_id(spin3_system));
        came.ended = float3_distance(zox_getv(copy, Position3D), moves->places[i]);
        came.worst = fmaxf(came.worst, came.ended);
        came.there = came.ended < 0.0001f && fabsf(share_angle(share_facing_of(zox_getv(copy, Rotation3D)) - share_facing_of(moves->rotation))) < 0.0001f;
    }
    came.broken = zox_has(from, ShareBroken);
    zox_delete(from);       // with its copy
    zox_tst_check(!resolve_entity_id(world, id), "a peer left and its copy is still here");
    return came;
}

static void zox_tst_shared_moves_free(zox_tst_shared_moves* moves) {
    for (int i = 0; i < moves->count; i++) {
        free(moves->words[i].said.data);
    }
    free(moves);
}

static void zox_tst_sharing_moves_check(ecs* world) {
    zox_tst_shared_moves_begin(world);
    const entity kind = zox_tst_shared_moves_kind(world, 1);
    zox_tst_shared_moves* moves = calloc(1, sizeof(zox_tst_shared_moves));
    ulong id;
    zox_tst_shared_moves_go(world, moves, kind, &id);
    int late[256] = { 0 }, straight = 0;
    for (int i = 0; i < moves->count; i++) {
        straight += moves->words[i].packet && moves->words[i].frame < 60 * 7;
    }
    zox_log("[tst] [%i] packets of [%zu] bytes in all, [%i] on the straight", moves->packets, moves->bytes, straight);
    zox_tst_check(straight >= 3 && straight <= 4, "[%i] packets for 6 seconds straight on, not one in 2 seconds", straight);
    zox_tst_check(moves->packets <= 12, "[%i] packets for all of its way", moves->packets);
    zox_tst_check(moves->bytes <= (size_t) moves->packets * 18, "[%zu] bytes for [%i] packets of one thing", moves->bytes, moves->packets);
    const zox_tst_shared_moves_came came = zox_tst_shared_moves_come(world, moves, id, late);
    zox_log("[tst] worst [%.3f], moved in [%i] frames", came.worst, came.set);
    zox_tst_check(came.there && !came.broken, "it ended [%g] metres off, or turned otherwise", came.ended);
    zox_tst_check(came.worst < 0.6f, "it was [%f] metres off on its way", came.worst);
    zox_tst_check(!came.jumped, "[%i] times it jumped", came.jumped);
    zox_tst_check(came.set <= 6, "[%i] frames it was moved, not pushed: only as it stops may it be", came.set);
    zox_tst_shared_moves_free(moves);
    zox_delete(kind);
    zox_tst_shared_moves_end(world);
}

static void zox_tst_sharing_moves_lost_check(ecs* world) {
    zox_tst_shared_moves_begin(world);
    const entity kind = zox_tst_shared_moves_kind(world, 1);
    zox_tst_shared_moves* moves = calloc(1, sizeof(zox_tst_shared_moves));
    ulong id;
    zox_tst_shared_moves_go(world, moves, kind, &id);
    int lost[256] = { 0 }, after[256] = { 0 }, before[256] = { 0 }, stop[256] = { 0 }, overtaken[256] = { 0 }, rests = 0, late = 0;
    for (int i = 0; i < moves->count; i++) {
        const zox_tst_shared_moves_word* word = &moves->words[i];
        const int frame = word->frame;
        lost[i] = word->packet && frame >= 60 * 7 && frame < 60 * 7.5f ? zox_tst_shared_moves_never : 0;
        after[i] = word->packet && frame >= 60 * 8 && frame < 60 * 10 ? 60 : word->packet && frame >= 60 * 11 ? 90 : 0;
        // the thing itself comes 2 seconds late
        before[i] = !word->packet && frame < 60 ? 120 : 0;
        // its first stop once it's on its way back
        const byte rest = !word->packet && frame >= 60 * 9 && frame < 60 * 10;
        rests += rest && word->said.data[share_header_size - 1] == share_entry_changes;
        stop[i] = rest ? 90 : 0;
        // the straight's second packet comes after its third
        overtaken[i] = word->packet && frame >= 60 * 2 && frame < 60 * 4 ? 150 : 0;
        late += overtaken[i] != 0;
    }
    zox_tst_check(rests == 1, "it stopped and the journal said so [%i] times", rests);
    zox_tst_check(late == 1, "[%i] packets come after a newer, not one", late);
    zox_tst_shared_moves_came came = zox_tst_shared_moves_come(world, moves, id, lost);
    zox_tst_check(came.worst > 1, "the turn's packet was lost and it was [%f] off at most", came.worst);
    zox_tst_check(came.there && !came.broken, "after a lost packet it ended [%g] metres off, or turned otherwise", came.ended);
    came = zox_tst_shared_moves_come(world, moves, id, after);
    zox_tst_check(came.there && !came.broken, "packets came after it had stopped: it ended [%g] metres off", came.ended);
    came = zox_tst_shared_moves_come(world, moves, id, overtaken);
    zox_tst_check(came.there && !came.broken && came.worst < 0.6f, "a packet came after a newer: it was [%f] metres off", came.worst);
    came = zox_tst_shared_moves_come(world, moves, id, stop);
    zox_tst_check(came.there && !came.broken && came.worst < 0.6f, "it was said to have stopped once it went again: [%f] metres off", came.worst);
    came = zox_tst_shared_moves_come(world, moves, id, before);
    zox_tst_check(came.there && !came.broken, "packets came before the thing: it ended [%g] metres off", came.ended);
    zox_tst_shared_moves_free(moves);
    zox_delete(kind);
    zox_tst_shared_moves_end(world);
}

static void zox_tst_sharing_moves_bare_check(ecs* world) {
    zox_tst_shared_moves_begin(world);
    const entity kind = zox_tst_shared_moves_kind(world, 0);
    zox_tst_shared_moves* moves = calloc(1, sizeof(zox_tst_shared_moves));
    const int late[256] = { 0 };
    ulong id;
    zox_tst_shared_moves_go(world, moves, kind, &id);
    const zox_tst_shared_moves_came came = zox_tst_shared_moves_come(world, moves, id, late);
    zox_tst_check(came.there && !came.broken, "it ended [%g] metres off, or turned otherwise", came.ended);
    zox_tst_check(came.worst < 0.6f, "it was [%f] metres off on its way", came.worst);
    zox_tst_shared_moves_free(moves);
    zox_delete(kind);
    zox_tst_shared_moves_end(world);
}

static void zox_tst_sharing_moves_owner_check(ecs* world) {
    const entity kind = zox_tst_sharing_kind(world);
    const entity own[] = { zox_id(ShareTestOwn), zox_id(ShareTestAll) };
    const byte was_shared = zox_has(own[1], Shared);
    entity part = 0;
    zox_each_child(world, kind, zox_id(ShareTestInt), child) {
        part = child;
    }
    zox_setv(kind, ShareTestOwn, 7);
    zox_setv(part, ShareTestOwn, 8);
    zox_add(kind, ShareTestAll);
    zox_add_id(own[0], zox_id(OwnerOnly));
    zox_add_id(own[1], zox_id(OwnerOnly));
    zox_add_id(own[1], zox_id(Shared));         // it can't be both
    zox_remove_id(own[1], zox_id(SharedWatched));
    const entity thing = zox_ins(world, kind), to = zox_tst_sharing_peer(world), from = zox_tst_sharing_peer(world);
    share(world, thing);
    trees_buffer said = zox_tst_sharing_told(world, to);
    zox_tst_check(!zox_has(own[1], Shared), "what's its owner's alone is shared");
    zox_tst_check(zox_has(thing, ShareTestOwn) && zox_has(zox_tst_sharing_part(world, thing), ShareTestOwn) && zox_has(thing, ShareTestAll),
        "its owner lost it");
    const ulong id = zox_getv(thing, ID);
    zox_delete(thing);
    zox_tst_sharing_say(world, from, &said, said.length);
    const entity copy = resolve_entity_id(world, id);
    zox_tst_check(copy && !zox_has(copy, ShareTestOwn) && !zox_has(copy, ShareTestAll), "a copy has what's its owner's alone");
    const entity copied = copy ? zox_tst_sharing_part(world, copy) : 0;
    zox_tst_check(copied && zox_getv(copied, ShareTestInt) == 2 && !zox_has(copied, ShareTestOwn), "a copy's part has what's its owner's alone");
    free(said.data);
    zox_delete(to);
    zox_delete(from);
    for (byte i = 0; i < 2; i++) {
        zox_remove_id(own[i], zox_id(OwnerOnly));
        zox_remove_id(own[i], zox_id(SharedWatched));
    }
    if (was_shared) {
        zox_add_id(own[1], zox_id(Shared));
    }
    zox_delete(kind);
}

static void zox_tst_sharing_moves_nowhere_check(ecs* world) {
    zox_tst_shared_moves_begin(world);
    const entity kind = zox_tst_shared_moves_kind(world, 0), to = zox_tst_sharing_peer(world), from = zox_tst_sharing_peer(world);
    entity things[2];
    for (byte i = 0; i < 2; i++) {
        things[i] = zox_ins(world, kind);
        zox_setv(things[i], Position3D, ((float3) { 10, 0, i }));
        share(world, things[i]);
    }
    share_peer* peer = zox_getv(to, SharePeer);
    int packets = 0, unread = 0;
    for (int i = 0; i < 300; i++) {
        zox_current_time += 1.0 / 60;
        const float nowhere = i < 150 ? NAN : 1e9f;
        zox_setm(things[0], Position3D, i < 30 ? float3_zero : float3_single(nowhere));
        zox_setm(things[1], Position3D, ((float3) { 10 + i / 30.0f, 0, 1 }));
        zox_setm(things[1], Velocity3D, ((float3) { 2, 0, 0 }));
        zox_tst_shared_moves_tell(world);
        byte what;
        trees_cursor packet;
        for (size_t at = 0; share_next_entry(&peer->moves, &at, &what, &packet); packets++) {
            unread += !share_moved_hear_packet(world, from, zox_getv(from, SharePeer), packet, share_entry_place(&packet), zox_current_time);
        }
        peer->moves.length = peer->out.length = 0;
    }
    zox_tst_check(packets > 1, "[%i] packets of the thing that has a place", packets);
    zox_tst_check(!unread, "[%i] of [%i] packets can't be read", unread, packets);
    for (byte i = 0; i < 2; i++) {
        zox_delete(things[i]);
    }
    zox_delete(kind);
    zox_delete(to);
    zox_delete(from);
    zox_tst_shared_moves_end(world);
}
