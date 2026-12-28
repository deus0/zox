// tst: bodiless_player, a player's character with no body to be made waits only on its chunk to move, one with a body on
//  its bounds too (controllers3/ins/character3_player.c)
//  - run: bash bsh/tst.sh bodiless_player
static entity zox_tst_bodiless[2], zox_tst_bodiless_player, zox_tst_bodiless_camera;
static int zox_tst_bodiless_step;

static byte zox_tst_bodiless_player_ready(ecs* world) {
    if (zox_tst_bodiless_step == 0) {
        zox_tst_bodiless_player = zox_new();
        zox_tst_bodiless_camera = zox_new();
        zox_link(world, zox_tst_bodiless_player, CameraLink, zox_tst_bodiless_camera);
    } else if (zox_tst_bodiless_step <= 2) {
        const byte body = zox_tst_bodiless_step - 1, makes_body = zox_getv(prefab_character3_player, GenerateCharacter);
        zox_setv(prefab_character3_player, GenerateCharacter, body ? zox_dirty_trigger : 0);
        zox_tst_bodiless[body] = spawn_character3_player(world, prefab_character3_player, zox_tst_bodiless_player,
            zox_tst_bodiless_player, 0, 666, float3_zero, quaternion_identity, "bodiless");
        zox_setv(prefab_character3_player, GenerateCharacter, makes_body);
    }
    return ++zox_tst_bodiless_step > 3;
}

static void zox_tst_bodiless_player_check(ecs* world) {
    for (byte body = 0; body < 2; body++) {
        const ushort held = zox_getv(zox_tst_bodiless[body], MovementLocks) & ~movement_lock_chunk;
        zox_tst_check(held == (body ? movement_lock_bounds : 0), "body to make [%i]: on its chunk it's held by [%i]", body, held);
    }
}

static void zox_tsts_bodiless_player(void) {
    zox_tst_add("bodiless_player", zox_tst_bodiless_player_ready, zox_tst_bodiless_player_check, 30);
    zox_tst_set_setup("bodiless_player", NULL, 1);
}
