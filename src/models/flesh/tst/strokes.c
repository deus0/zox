// tst: flesh_strokes, a stroke is drawn on a finished skin: a round head is hollowed where a stroke presses its front in and swells where one raises
//  it, by as much as it says, and its back and what's past the stroke's width are as they were
//  - run: bash bsh/tst.sh flesh_strokes
#define zox_tst_strokes_high 0.2f       // of a head
static entity zox_tst_strokes_models[3];

static byte zox_tst_strokes_ready(ecs* world) {
    const float high[3] = { 0, -zox_tst_strokes_high, zox_tst_strokes_high };
    byte made = 1;
    for (byte i = 0; i < 3; i++) {
        if (!zox_tst_strokes_models[i]) {
            char line[128], name[32];
            snprintf(line, sizeof(line), "stroke on=head at=0.5 aside=-0.5,0.5 push=0.4 width=0.3 high=%f\n", high[i]);
            snprintf(name, sizeof(name), "strokes_%i", i);
            zox_tst_strokes_models[i] = zox_tst_head(world, name, line, "soft=0.1");
            made = 0;
        } else {
            made &= !zox_has(zox_tst_strokes_models[i], Generating);
        }
    }
    zox_tst_waiting = "all three made";
    return made;
}

static void zox_tst_strokes_check(ecs* world) {
    int front[3], back[3], low[3];
    for (byte i = 0; i < 3; i++) {
        front[i] = zox_tst_head_end(world, zox_tst_strokes_models[i], 0.5f, 1);
        back[i] = zox_tst_head_end(world, zox_tst_strokes_models[i], 0.5f, -1);
        low[i] = zox_tst_head_end(world, zox_tst_strokes_models[i], 0.12f, 1);
    }
    const float high = zox_tst_strokes_high * zox_tst_head_voxels;
    zox_log("[tst] fronts [%i %i %i] backs [%i %i %i] below [%i %i %i]", front[0], front[1], front[2], back[0], back[1], back[2], low[0], low[1], low[2]);
    zox_tst_check(front[0] > back[0] && back[0] > 0, "there's no head to draw on");
    zox_tst_check(fabsf(front[0] - front[1] - high) <= 1, "pressed in by [%i] voxels, not [%f]", front[0] - front[1], high);
    zox_tst_check(fabsf(front[2] - front[0] - high) <= 1, "raised by [%i] voxels, not [%f]", front[2] - front[0], high);
    zox_tst_check(back[1] == back[0] && back[2] == back[0], "its back moved too");
    zox_tst_check(low[1] == low[0] && low[2] == low[0], "it moved past the stroke's width");
}
