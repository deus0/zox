// tst: flesh_crease, a skin sinks where two groups of muscle meet: a chest with a muscle on each side is lower in its middle with a crease than
//  without, by as much as it says, and on top of a muscle as it was. The same muscles of no group have none
//  - run: bash bsh/tst.sh flesh_crease
#define zox_tst_crease_deep 0.2f        // of a head
#define zox_tst_crease_up 36            // voxels, on its chest
#define zox_tst_crease_aside 5          // on top of the muscle
static entity zox_tst_crease_models[3];

static byte zox_tst_crease_ready(ecs* world) {
    byte made = 1;
    for (byte i = 0; i < 3; i++) {
        if (!zox_tst_crease_models[i]) {
            char lines[256], skin[64], name[32];
            snprintf(lines, sizeof(lines), "strand on=chest at=-0.2,1.2 aside=0.35 push=0.2 width=0.45 blend=0%s\n", i == 2 ? "" : " group=chest");
            snprintf(skin, sizeof(skin), "crease=%f crease_wide=0.15", i ? zox_tst_crease_deep : 0);
            snprintf(name, sizeof(name), "crease_%i", i);
            zox_tst_crease_models[i] = zox_tst_head(world, name, lines, skin);
            made = 0;
        } else {
            made &= !zox_has(zox_tst_crease_models[i], Generating);
        }
    }
    zox_tst_waiting = "all three made";
    return made;
}

static void zox_tst_crease_check(ecs* world) {
    int middle[3], top[3];
    for (byte i = 0; i < 3; i++) {
        middle[i] = zox_tst_body_end(world, zox_tst_crease_models[i], 0, zox_tst_crease_up, 1);
        top[i] = zox_tst_body_end(world, zox_tst_crease_models[i], zox_tst_crease_aside, zox_tst_crease_up, 1);
    }
    const float deep = zox_tst_crease_deep * zox_tst_head_voxels;
    zox_log("[tst] middles [%i %i %i] tops [%i %i %i]", middle[0], middle[1], middle[2], top[0], top[1], top[2]);
    zox_tst_check(middle[0] > 0 && top[0] > 0, "there's no chest to look at");
    zox_tst_check(fabsf(middle[0] - middle[1] - deep) <= 1, "its middle sank by [%i] voxels, not [%f]", middle[0] - middle[1], deep);
    zox_tst_check(top[1] == top[0], "the top of its muscle sank too");
    zox_tst_check(middle[2] == middle[0] && top[2] == top[0], "a crease with no groups");
}
