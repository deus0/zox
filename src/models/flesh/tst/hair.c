// tst: flesh_hair, a row of locks from the crown over a brow thicker than its flesh: hair lies in front of it all the way down, with no holes between two locks nor in one. Past a neck it's the head's
//  - run: bash bsh/tst.sh flesh_hair --module models
#define zox_tst_hair_aside 3            // voxels to each side of its middle
#define zox_tst_hair_low 0.5f           // of its head's height, a lock ends under it
#define zox_tst_hair_high 0.8f
static entity zox_tst_hair_models[2];   // bare, with hair

static byte zox_tst_hair_ready(ecs* world) {
    static const char* const brow = "pad on=head at=0.55 push=0.85 wide=1 long=0.6 thick=0.25\n";
    static const char* const skins[2] = { "soft=0", "soft=0\nswatch hair color=226,184,96\n"
        "hair color=hair light=hair shade=hair over=1 locks=9 fan=120 high=0.95 length=1.6 width=0.35 radius=0.1 curl=0 part=0 vary=0 seed=1" };
    static const char* const names[2] = { "hair_none", "hair_fringe" };
    byte made = 1;
    for (byte i = 0; i < 2; i++) {
        if (!zox_tst_hair_models[i]) {
            zox_tst_hair_models[i] = zox_tst_head(world, names[i], brow, skins[i]);
            made = 0;
        } else {
            made &= !zox_has(zox_tst_hair_models[i], Generating);
        }
    }
    zox_tst_waiting = "both made";
    return made;
}

static void zox_tst_hair_check(ecs* world) {
    int places = 0, bare = 0;
    for (int y = zox_tst_head_voxels * (3 + zox_tst_hair_low); y <= zox_tst_head_voxels * (3 + zox_tst_hair_high); y++) for (int x = -zox_tst_hair_aside; x <= zox_tst_hair_aside; x++) {
        places++;
        bare += zox_tst_body_end(world, zox_tst_hair_models[1], x, y, 1) <= zox_tst_body_end(world, zox_tst_hair_models[0], x, y, 1);
    }
    zox_log("[tst] of [%i] places of a brow [%i] have no hair", places, bare);
    zox_tst_check(places > 20 && !bare, "[%i] of [%i] places of a brow show under its hair", bare, places);
    // hair past a neck is its head's, flesh there its chest's
    ModelLimb grown[] = { { .part = body_chest, .parent = -1, .to = { 0, 4, 0 } }, { .part = body_neck, .parent = 0, .from = { 0, 4, 0 }, .to = { 0, 5, 0 } },
        { .part = body_hair, .parent = 1, .from = { 0, 5, 0 } } };
    const ModelLimbs limbs = { .value = grown, .length = 3 };
    BodyParts parts = create_body_parts(&limbs);
    const int hair = body_part_at(&parts, 2, float3_zero), flesh = body_part_at(&parts, 1, float3_zero);
    dispose_body_parts(&parts);
    zox_tst_check(hair == 1 && flesh == 0, "under a neck hair is part [%i]'s and flesh [%i]'s, not the head's 1 and the chest's 0", hair, flesh);
}
