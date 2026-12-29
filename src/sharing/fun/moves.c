// What moves goes in small packets that are never sent again, as only the newest counts (SharedOften)
//  - a copy goes on by itself from what it was last told. Its owner works out where that has it by now, and says more only as it's off by more
//    than a band: one that walks straight is said once in share_again_seconds, in case one was lost
//  - as it comes to rest that goes by the journal, exactly: so the last always arrives
//  - a packet: [its sequence 2][where its places are from 6], then of each thing [its number][what's said of it][its place][its velocity 2][facing 1]
//  - who's told is who has the thing: near was decided as it came to them (fun/near.c)
enum {
    share_has_height = 1,           // else the ground there has it: its land is the same
    share_has_velocity = 2,
    share_has_facing = 4,
    share_has_far = 8,              // its place in full: it's too far from where the packet's are from
    share_in_air = 16               // it isn't on the ground, or its ground isn't below it
};
#define share_moves_rate 10                 // the most a second
#define share_band 0.25f                    // metres a copy may be off
#define share_band_floor 1.0f               // of height, on the ground: another floor than the copy would find
#define share_band_rest 0.01f               // and at rest: it settled, by less than the others
#define share_band_turn (20 * degreesToRadians)
#define share_again_seconds 2.0
#define share_guess_seconds 5.0             // a copy goes on by itself: one said again may be lost and the next is still in time
#define share_still_least 0.005f            // metres a tick: less is no move
#define share_still_ticks 3
#define share_moves_max 1100                // a packet's bytes, a last thing's 20 still fit in one
#define share_places_from 64                // metres: what a packet's places are from is a whole number of these
#define share_place_steps 64.0f             // a metre: 1.6 cm each, 512 metres either way
#define share_speed_most 64.0f              // metres a second

float share_angle(float turn) {
    return atan2f(sinf(turn), cosf(turn));
}

float3 share_way(float facing) {
    return (float3) { sinf(facing), 0, cosf(facing) };
}

float share_facing_of(float4 rotation) {
    const float3 front = float4_rotate_float3(rotation, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 });
    return atan2f(front.x, front.z);
}

static float4 share_rotation(ecs* world, entity e) {
    return zox_has(e, Rotation3D) ? zox_getv(e, Rotation3D) : float4_identity;
}

static byte share_turn_to_byte(float turn) {
    return (byte) (int) lroundf(share_angle(turn) * 128 / (float) M_PI);
}

static float share_turn_from_byte(byte turn) {
    return share_angle(turn * (float) M_PI / 128);
}

// slow ones finer: 0.8 metres a second to 3 cm, 60 to 25
static byte share_speed_to_byte(float speed) {
    return (byte) lroundf(255 * sqrtf(clampf(speed, 0, share_speed_most) / share_speed_most));
}

static float share_speed_from_byte(byte speed) {
    return share_speed_most * (speed / 255.0f) * (speed / 255.0f);
}

// as it's read on the other side
static share_move share_move_told(share_move move) {
    const float speed = sqrtf(move.velocity.x * move.velocity.x + move.velocity.z * move.velocity.z);
    const byte steps = share_speed_to_byte(speed);
    const float way = share_turn_from_byte(share_turn_to_byte(atan2f(move.velocity.x, move.velocity.z)));
    move.velocity = steps ? float3_scale(share_way(way), share_speed_from_byte(steps)) : float3_zero;
    move.has = (move.has & ~share_has_velocity) | (steps ? share_has_velocity : 0);
    move.facing = move.has & share_has_facing || !steps ? share_turn_from_byte(share_turn_to_byte(move.facing)) : way;
    return move;
}

static byte share_put_short(trees_buffer* to, float value) {
    const ushort bits = (ushort) (short) lroundf(value);
    return trees_put_byte(to, bits & 0xff) && trees_put_byte(to, bits >> 8);
}

static byte share_take_short(trees_cursor* from, float* value) {
    const byte* bits = trees_take(from, 2);
    *value = bits ? (short) (ushort) (bits[0] | (bits[1] << 8)) : 0;
    return bits != NULL;
}

static byte share_near_enough(float off) {
    return off * share_place_steps < 32767 && off * share_place_steps > -32767;
}

static byte share_put_move(trees_buffer* to, ulong number, share_move move, float3 from) {
    const float3 off = float3_sub(move.place, from);
    const byte high = move.has & share_has_height;
    if (!share_near_enough(off.x) || !share_near_enough(off.z) || (high && !share_near_enough(off.y))) {
        move.has |= share_has_far | share_has_height;
    }
    byte ok = trees_put_number(to, number) && trees_put_byte(to, move.has);
    if (move.has & share_has_far) {
        const float place[3] = { move.place.x, move.place.y, move.place.z };
        uint bits[3];
        memcpy(bits, place, sizeof(bits));
        for (byte i = 0; i < 12; i++) {
            ok = ok && trees_put_byte(to, (byte) (bits[i / 4] >> (8 * (i % 4))));
        }
    } else {
        ok = ok && share_put_short(to, off.x * share_place_steps) && share_put_short(to, off.z * share_place_steps) &&
            (!high || share_put_short(to, off.y * share_place_steps));
    }
    if (move.has & share_has_velocity) {
        ok = ok && trees_put_byte(to, share_turn_to_byte(atan2f(move.velocity.x, move.velocity.z))) &&
            trees_put_byte(to, share_speed_to_byte(float3_length(move.velocity)));
    }
    return ok && (!(move.has & share_has_facing) || trees_put_byte(to, share_turn_to_byte(move.facing)));
}

// 0: it can't be read
static byte share_take_move(trees_cursor* from, ulong* number, share_move* move, float3 base) {
    const byte* has = trees_take_number(from, number) ? trees_take(from, 1) : NULL;
    if (!has || !*number) {
        return 0;
    }
    *move = (share_move) { .has = *has };
    if (*has & share_has_far) {
        const byte* bytes = trees_take(from, 12);
        float place[3];
        for (byte i = 0; bytes && i < 3; i++, bytes += 4) {
            const uint bits = bytes[0] | ((uint) bytes[1] << 8) | ((uint) bytes[2] << 16) | ((uint) bytes[3] << 24);
            memcpy(&place[i], &bits, 4);
            if (!(place[i] > -trees_max_place && place[i] < trees_max_place)) {
                return 0;
            }
        }
        if (!bytes) {
            return 0;
        }
        move->place = (float3) { place[0], place[1], place[2] };
    } else {
        float3 off = float3_zero;
        if (!share_take_short(from, &off.x) || !share_take_short(from, &off.z) || (*has & share_has_height && !share_take_short(from, &off.y))) {
            return 0;
        }
        move->place = float3_add(base, float3_scale(off, 1 / share_place_steps));
    }
    if (*has & share_has_velocity) {
        const byte* velocity = trees_take(from, 2);
        if (!velocity) {
            return 0;
        }
        move->facing = share_turn_from_byte(velocity[0]);
        move->velocity = float3_scale(share_way(move->facing), share_speed_from_byte(velocity[1]));
    }
    if (*has & share_has_facing) {
        const byte* facing = trees_take(from, 1);
        if (!facing) {
            return 0;
        }
        move->facing = share_turn_from_byte(*facing);
    }
    return 1;
}

// a thing with a place of its own that's SharedOften is looked at from now on. 1 if it's one
static byte share_often_begin(ecs* world, entity root) {
    if (!zox_has(root, Position3D) || !share_is_often(world, zox_id(Position3D)) || !zox_has(zox_id(Position3D), Shared)) {
        return 0;
    }
    const float3 place = zox_getv(root, Position3D);
    const float facing = zox_has(root, Rotation3D) ? share_facing_of(zox_getv(root, Rotation3D)) : 0;
    zox_set(root, ShareOften, { { .told = { .place = place, .facing = facing }, .last = place } });
    return 1;
}

// where a copy told of a move is a while after. It stands once it should have heard twice
static float3 share_guess(const share_move* told, double since) {
    return float3_add(told->place, float3_scale(told->velocity, (float) clampf((float) since, 0, share_guess_seconds)));
}

byte share_is_in_air(ecs* world, entity e) {
    if (zox_has(e, HeightItself)) {
        return 0;       // told as one on the ground is: without its height
    }
    const float3 gravity = zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero;
    return !zox_has(e, Grounded) || !zox_getv(e, Grounded) || gravity.y >= 0 || gravity.x || gravity.z;
}

// how far it is from there. A height of its own is never off
float3 share_off(ecs* world, entity e, float3 place, float3 from) {
    const float3 off = float3_sub(place, from);
    return zox_has(e, HeightItself) ? (float3) { off.x, 0, off.z } : off;
}

enum { share_says_nothing, share_says_move, share_says_rest };

// a place that can be told: a number, in the world. Who's told of another can't read it, and takes nothing more of what it's told
static byte share_is_place(float3 place) {
    return fabsf(place.x) < trees_max_place && fabsf(place.y) < trees_max_place && fabsf(place.z) < trees_max_place;
}

// a tick of one: how it goes now against how a copy would by what was last said
static byte share_often_tick(ecs* world, entity e, share_often* often, float3 place, byte asked, double now) {
    if (!share_is_place(place)) {
        return share_says_nothing;
    }
    const float3 went = share_off(world, e, place, often->last);
    const share_steer* steer = zox_has(e, SteerTo) ? &zox_get(e, SteerTo)->value : NULL;
    const byte arrives = steer && steer->rest && float3_length(share_off(world, e, place, steer->told.place));     // a copy that isn't there yet
    often->last = place;
    often->still = float3_length(went) > share_still_least || arrives ? 0 : byte_min(often->still + 1, share_still_ticks);
    const byte turns = zox_has(e, Rotation3D) && share_is_often(world, zox_id(Rotation3D));
    const float facing = turns ? share_facing_of(zox_getv(e, Rotation3D)) : 0;
    if (often->still == share_still_ticks && (often->moving || float3_length(share_off(world, e, place, often->told.place)) > share_band_rest)) {
        often->told = (share_move) { .place = place, .facing = facing };
        often->moving = 0;
        return share_says_rest;
    }
    const double since = now - often->when;
    const float3 off = share_off(world, e, place, share_guess(&often->told, since));
    const byte air = share_is_in_air(world, e), landed = !air && often->told.has & share_in_air;
    const byte again = often->moving && since >= share_again_seconds;
    const byte high = fabsf(off.y) > (air ? share_band : share_band_floor);
    if (!(asked && often->moving) && !again && !landed && !high && off.x * off.x + off.z * off.z <= share_band * share_band &&
        (!turns || fabsf(share_angle(facing - often->told.facing)) <= share_band_turn)) {
        return share_says_nothing;
    }
    share_move move = { .place = place, .facing = facing };
    if (!often->still && zox_has(e, Velocity3D)) {
        move.velocity = zox_getv(e, Velocity3D);
        move.velocity.y = 0;
    }
    move.has = (air ? share_in_air : 0) | (air || landed || again || high || asked ? share_has_height : 0);
    const share_move way = share_move_told(move);
    if (turns && (!(way.has & share_has_velocity) || fabsf(share_angle(facing - way.facing)) > share_band_turn)) {
        move.has |= share_has_facing;
    }
    often->told = share_move_told(move);
    often->when = now;
    often->moving = 1;
    return share_says_move;
}

// where it came to rest and how it faces go as any change does, by the journal
static void share_note_rest(ecs* world, entity e, trees_notes* notes) {
    trees_note_field(world, notes, e, zox_id(Position3D));
    if (zox_has(e, Rotation3D) && share_is_often(world, zox_id(Rotation3D)) && zox_has(zox_id(Rotation3D), Shared)) {
        trees_note_field(world, notes, e, zox_id(Rotation3D));
    }
}

static byte share_moves_start(share_peer* peer, trees_buffer* packet, const int from[3]) {
    packet->length = 0;
    byte ok = trees_put_byte(packet, peer->sequence & 0xff) && trees_put_byte(packet, peer->sequence >> 8);
    peer->sequence++;
    for (byte i = 0; i < 3; i++) {
        ok = ok && share_put_short(packet, (float) from[i]);
    }
    return ok;
}

// what said how it goes, for one peer: of those it has, but for its own
static void share_moved_tell(ecs* world, entity e, share_peer* peer) {
    const float3 at = zox_has(e, Position3D) ? zox_getv(e, Position3D) : float3_zero;
    const float places[3] = { at.x, at.y, at.z };
    int from[3];
    for (byte i = 0; i < 3; i++) {
        from[i] = (int) clampf(roundf(places[i] / share_places_from), -32767, 32767);
    }
    const float3 base = { from[0] * share_places_from, from[1] * share_places_from, from[2] * share_places_from };
    trees_buffer packet = { 0 };
    iter things = zox_each(world, ShareMoved);
    while (zox_each_next(things)) {
        for (int i = 0; i < things.count; i++) {
            const entity root = things.entities[i];
            const ulong id = share_id(world, root), number = id ? trees_thing_number(&peer->told, id) : 0;
            if (!number || peer->told.things[number - 1].stale || zox_get_link(world, root, OwnerLink) == e) {
                continue;
            }
            if (packet.length > share_moves_max) {
                share_put(&peer->moves, 0, packet.data, packet.length);
                packet.length = 0;
            }
            if ((packet.length || share_moves_start(peer, &packet, from))) {
                share_put_move(&packet, number, zox_get(root, ShareOften)->value.told, base);
            }
        }
    }
    if (packet.length) {
        share_put(&peer->moves, 0, packet.data, packet.length);
    }
    free(packet.data);
}

// what came last of a thing a peer told of, NULL if there was no memory
static share_order* share_order_of(share_peer* peer, ulong number) {
    if (!number || number > peer->heard.thing_count) {
        return NULL;
    }
    if (number > peer->order_count) {
        const size_t count = peer->heard.thing_capacity;
        share_order* orders = realloc(peer->orders, count * sizeof(*orders));
        if (!orders) {
            return NULL;
        }
        memset(orders + peer->order_count, 0, (count - peer->order_count) * sizeof(*orders));
        peer->orders = orders;
        peer->order_count = count;
    }
    return &peer->orders[number - 1];
}

// one packet of a peer's. 0: it can't be read
//  - taken of a thing only if nothing newer is known of it: not made before what the journal last said of it, nor before another packet
static byte share_moved_hear_packet(ecs* world, entity from, share_peer* peer, trees_cursor cursor, uint place, double now) {
    float base[3];
    const byte* bits = trees_take(&cursor, 2);
    if (!bits || !share_take_short(&cursor, &base[0]) || !share_take_short(&cursor, &base[1]) || !share_take_short(&cursor, &base[2])) {
        return 0;
    }
    const ushort sequence = (ushort) (bits[0] | (bits[1] << 8));
    const float3 origin = { base[0] * share_places_from, base[1] * share_places_from, base[2] * share_places_from };
    while (cursor.remaining) {
        ulong number;
        share_move move;
        if (!share_take_move(&cursor, &number, &move, origin)) {
            return 0;
        }
        share_order* order = share_order_of(peer, number);      // none: what tells of it is on its way still
        const entity root = order ? peer->heard.things[number - 1].e : 0;
        if (!zox_alive(root) || !zox_has(root, SteerTo) || !share_takes(world, from, root, zox_id(Position3D)) ||
            (int) (place - order->told) < 0 || (order->any && (short) (ushort) (sequence - order->sequence) <= 0)) {
            continue;
        }
        *order = (share_order) { .told = order->told, .moved = place, .sequence = sequence, .any = 1 };
        if (!(move.has & share_has_height)) {
            move.place.y = zox_get(root, SteerTo)->value.told.place.y;
        }
        if (!(move.has & (share_has_facing | share_has_velocity))) {
            move.facing = zox_get(root, SteerTo)->value.told.facing;
        }
        zox_set(root, SteerTo, { { .told = move, .when = now } });
    }
    return 1;
}

static void share_moved_hear(ecs* world, entity from, share_peer* peer, double now) {
    byte kind, ok = !zox_has(from, ShareBroken);
    trees_cursor packet;
    for (size_t at = 0; ok && peer->opened && share_next_entry(&peer->moved, &at, &kind, &packet);) {
        ok = share_moved_hear_packet(world, from, peer, packet, share_entry_place(&packet), now);
        if (!ok) {
            zox_logw("[share] a peer said how things go and it can't be read, nothing more is taken from it");
            zox_add(from, ShareBroken);
        }
    }
    peer->moved.length = 0;
}
