// tst: network_lan_moves, a body that goes on the host goes on both clients, by packets of its own
//  - it goes 3 metres straight on and stops. Each client's copy is seen on its way there by a packet, and ends where the host's is
//  - it's pushed there: its place comes after its speed
//  - run: bash bsh/tst.sh network_lan_moves
static entity zox_tst_lan_moves_thing = 0;
static byte zox_tst_lan_moves_stage = 0;
static byte zox_tst_lan_moves_seen = 0;     // told by a packet, and going

byte zox_tst_network_lan_moves_ready(ecs* world) {
    const byte me = zox_tst_machine();
    byte* stage = &zox_tst_lan_moves_stage;
    if (*stage == 0) {
        zox_tst_lan_sharing_player = zox_new();
        zox_tst_lan_sharing_character = zox_new();
        zox_setv(zox_tst_lan_sharing_character, Position3D, float3_zero);
        zox_setv(zox_tst_lan_sharing_character, Rotation3D, float4_identity);
        zox_add(zox_id(Position3D), Shared);
        zox_add(zox_id(Position3D), SharedOften);
        zox_tst_lan_sharing_kind = zox_tst_shared_moves_kind(world, 1);
        zox_add(zox_id(ShareTestInt), SharedAll);
        *stage = 1;
        return 0;
    }
    if (*stage == 1) {
        zox_tst_lan_sharing_link = zox_tst_room_ready(world, zox_tst_lan_sharing_player, zox_tst_lan_sharing_character);
        if (!zox_tst_lan_sharing_link) {
            return 0;
        }
        if (!me) {
            zox_tst_lan_moves_thing = zox_tst_lan_sharing_make(world, 100);
        }
        zox_tst_lan_sharing_open(world);
        *stage = 2;
        return 0;
    }
    const entity thing = zox_tst_sharing_find(world, 100);
    if (*stage == 2) {
        zox_tst_waiting = "it on every machine";
        if (!thing || !zox_tst_meet("there")) {
            return 0;
        }
        if (!me) {
            zox_setv(zox_tst_lan_moves_thing, Velocity3D, ((float3) { 1.5f, 0, 0 }));
        }
        *stage = 3;
        return 0;
    }
    const float3 place = zox_getv(thing, Position3D);
    if (*stage == 3) {
        if (!me) {
            zox_tst_waiting = "it to have gone 3 metres";
            if (place.x < 3) {
                return 0;
            }
            zox_setv(thing, Velocity3D, float3_zero);
        } else {
            zox_tst_waiting = "it on its way, by a packet";
            const share_steer steer = zox_get(thing, SteerTo)->value;
            zox_tst_lan_moves_seen |= !steer.rest && zox_getv(thing, Velocity3D).x > 1;
            if (!zox_tst_lan_moves_seen) {
                return 0;
            }
        }
        *stage = 4;
        return 0;
    }
    zox_tst_waiting = "it to be where the host's is";
    if (me) {
        const share_steer steer = zox_get(thing, SteerTo)->value;
        if (!steer.rest || steer.told.place.x < 3 || float3_distance(place, steer.told.place) > 0.0001f) {
            return 0;
        }
    }
    return zox_tst_meet("ended");
}

void zox_tst_network_lan_moves_check(ecs* world) {
    const entity thing = zox_tst_sharing_find(world, 100);
    zox_tst_check(thing && zox_getv(thing, Position3D).x >= 3 && zox_getv(thing, Position3D).x < 4, "it isn't where it went");
    zox_tst_check(!zox_tst_machine() || zox_tst_lan_moves_seen, "no packet had it on its way");
}
