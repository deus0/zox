// tst: body_drops, a dying character drops its things, a part of its body rarely, two more rarely, never all of it
//  (character_item_drop_system, sys/drops.c)
//  - bare characters that drop all they carry (a player's do), each with 10 body parts and one thing in its bag, dead
//  - each drops what's in its bag; most no body part, some one, fewer two, none more
//  - run: bash bsh/tst.sh body_drops
#define zox_tst_bd_count 400
#define zox_tst_bd_parts 10
static entity zox_tst_bd_realms[zox_tst_bd_count];     // each its own: what it dropped is its realm's

static entity zox_tst_bd_item(ecs* world) {
    const entity e = zox_new();
    zox_make_prefab(e);
    zox_add(e, Item);
    return e;
}

static byte zox_tst_body_drops_ready(ecs* world) {
    if (zox_tst_bd_realms[0]) {
        zox_srand(666);
        zox_run(world, zox_id(character_item_drop_system));
        return 1;
    }
    zox_tst_waiting = "the shader a dropped thing's cube is drawn with";
    if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
        return 0;
    }
    const entity part = zox_tst_bd_item(world), thing = zox_tst_bd_item(world);
    zox_add(part, BodyPart);
    for (int i = 0; i < zox_tst_bd_count; i++) {
        const entity realm = zox_tst_bd_realms[i] = zox_new();
        const entity e = zox_new();
        zox_add(e, Character);
        zox_add(e, PlayerCharacter);
        zox_setv(e, Position3D, float3_zero);
        zox_link(world, e, RealmLink, realm);
        for (byte k = 0; k <= zox_tst_bd_parts; k++) {
            zox_set_parent(world, zox_ins(world, k ? part : thing), e);
        }
        zox_add(e, DeathDirty);
    }
    return 0;
}

static void zox_tst_body_drops_check(ecs* world) {
    int things = 0, rolled[4] = { 0 };
    for (int i = 0; i < zox_tst_bd_count; i++) {
        int parts = 0;
        zox_each_child(world, zox_tst_bd_realms[i], zox_id(Pickup), pickup) {
            const byte part = zox_has(zox_get_link(world, pickup, ItemLink), BodyPart);
            parts += part;
            things += !part;
        }
        rolled[int_min(parts, 3)]++;
    }
    zox_log("[tst] body_drops of [%i] deaths: no part [%i] one [%i] two [%i] more [%i], things [%i]", zox_tst_bd_count,
        rolled[0], rolled[1], rolled[2], rolled[3], things);
    zox_tst_check(things == zox_tst_bd_count, "[%i] of [%i] dropped what was in its bag", things, zox_tst_bd_count);
    zox_tst_check(!rolled[3], "[%i] dropped more than 2 parts of its body", rolled[3]);
    zox_tst_check(rolled[0] > zox_tst_bd_count / 2, "only [%i] dropped no part of its body", rolled[0]);
    zox_tst_check(rolled[2] && rolled[2] < rolled[1], "one part dropped [%i] times, two [%i]", rolled[1], rolled[2]);
}

void zox_tsts_body_drops(ecs* world) {
    (void) world;
    zox_tst_add("body_drops", zox_tst_body_drops_ready, zox_tst_body_drops_check, 10);
    zox_tst_set_setup("body_drops", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("body_drops");      // what drops is drawn, a cube each
}
