// tst: flesh_smooth, a skin settles only where it's told: a head with a small lump on its front and its back and a skin that settles nowhere keeps both,
//  with a smooth place on its front that lump is lower and the one on its back as it was. One that settles all over but wraps is never under a lump
//  - run: bash bsh/tst.sh flesh_smooth
static entity zox_tst_smooth_models[3];

static byte zox_tst_smooth_ready(ecs* world) {
    static const char* const lumps = "pad on=head at=0.5 push=0.5 wide=0.25 long=0.25 thick=0.35\npad on=head at=0.5 push=-0.5 wide=0.25 long=0.25 thick=0.35\n";
    byte made = 1;
    for (byte i = 0; i < 3; i++) {
        if (!zox_tst_smooth_models[i]) {
            char lines[256];
            snprintf(lines, sizeof(lines), "%s%s", lumps, i == 1 ? "smooth on=head at=0.5 push=0.5 wide=0.4 long=0.4 much=1 firm=1\n" : "");
            zox_tst_smooth_models[i] = zox_tst_head(world, i == 1 ? "smooth_front" : i ? "smooth_wrap" : "smooth_none", lines, i == 2 ? "soft=0.25 face=1 wrap=1" : "soft=0.25 even=0 face=0");
            made = 0;
        } else {
            made &= !zox_has(zox_tst_smooth_models[i], Generating);
        }
    }
    zox_tst_waiting = "all three made";
    return made;
}

static void zox_tst_smooth_check(ecs* world) {
    int front[3], back[3];
    for (byte i = 0; i < 3; i++) {
        front[i] = zox_tst_head_end(world, zox_tst_smooth_models[i], 0.5f, 1);
        back[i] = zox_tst_head_end(world, zox_tst_smooth_models[i], 0.5f, -1);
    }
    zox_log("[tst] fronts [%i %i %i] backs [%i %i %i]", front[0], front[1], front[2], back[0], back[1], back[2]);
    zox_tst_check(front[0] > back[0] && back[0] > 0, "there's no head to look at");
    zox_tst_check(front[1] < front[0], "the lump on its front is as high as with no smooth place");
    zox_tst_check(back[1] == back[0], "its back settled too");
    zox_tst_check(front[2] >= front[0] && back[2] <= back[0], "a skin that wraps went under a lump");
}
