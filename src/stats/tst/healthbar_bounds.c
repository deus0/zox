// tst: healthbar_bounds, health bars of characters in and out of fights: none of their parts is placed or as wide as past its canvas
//  - a bar and its words were at times drawn as wide as can be over a fighting npc
//  - run: bash bsh/tst.sh healthbar_bounds
#define zox_tst_hbb_count 24
#define zox_tst_hbb_rounds 40
static entity zox_tst_hbb[zox_tst_hbb_count];
#define zox_tst_hbb_scale (zox_ui_scale3 * 1.8f)     // healthbar_spawner_system's
static int zox_tst_hbb_frame = 0, zox_tst_hbb_seen = 0, zox_tst_hbb_wide = 0;
static float zox_tst_hbb_most[3];   // the furthest any reached: a bar's front, a letter, another part
static int zox_tst_hbb_out[zox_tst_hbb_count], zox_tst_hbb_longest = 0;     // frames in a row a fighter's bar has a part out

// a part's middle and its mesh's furthest side off its canvas's middle, over half the canvas's width: at most 1
static float zox_tst_hbb_reach(ecs* world, entity canvas, entity e) {
    const int2 size = zox_getv(canvas, LayoutSize);
    const float half = zox_tst_hbb_scale * size.x / size.y * 0.5f;      // not by its Scale1: that wrong is what's looked for too
    const float3 at = float4_rotate_float3(quaternion_inverse(zox_getv(canvas, Rotation3D)),
        float3_sub(zox_getv(e, Position3D), zox_getv(canvas, Position3D)));
    const MeshVertices* mesh = zox_get(e, MeshVertices);
    float reach = fabsf(at.x);
    for (int i = 0; i < mesh->length; i++) {
        reach = float_max(reach, fabsf(at.x + mesh->value[i].x));
    }
    return reach / half;
}

static void zox_tst_hbb_look(ecs* world, entity canvas, entity e) {
    if (zox_has(e, Element3) && zox_has(e, MeshVertices)) {
        const float reach = zox_tst_hbb_reach(world, canvas, e);
        zox_tst_hbb_seen++;
        float* most = &zox_tst_hbb_most[zox_has(e, BarFront) ? 0 : zox_has(e, Glyph) ? 1 : 2];
        const byte is_most = !(reach <= *most);
        *most = is_most ? reach : *most;
        if (!(reach < 1.1f) && (zox_tst_hbb_wide++, is_most)) {
            const float3 local = zox_getv(e, LocalPosition3D);
            zox_log("[tst] frame [%i] [%s] reaches [%f] of its canvas, local [%f %f], canvas scale [%f] size [%ix%i]", zox_tst_hbb_frame,
                zox_getn(e), reach, local.x, local.y, zox_getv(canvas, Scale1), zox_getv(canvas, LayoutSize).x, zox_getv(canvas, LayoutSize).y);
        }
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            zox_tst_hbb_look(world, canvas, it.entities[i]);
        }
    }
}

static byte zox_tst_healthbar_bounds_ready(ecs* world) {
    const int f = zox_tst_hbb_frame++;
    if (!f) {
        for (int i = 0; i < zox_tst_hbb_count; i++) {
            const entity e = zox_tst_hbb[i] = zox_new();
            zox_add(e, Character);
            zox_setv(e, Position3D, ((float3) { i * 2, 0, 3 }));
            zox_setv(e, Rotation3D, quaternion_identity);
            zox_setv(e, Scale1, 1);
            if (i & 1) {
                zox_setv(e, Scale3, float3_one);    // squashed, as one that pounces: no scale for its bar to go by
            }
            zox_setv(e, Bounds3D, float3_single(0.5f));
            zox_set_link(world, e, RealmLink, zox_new());
            const entity health = zox_new();
            zox_add(health, StatHealth);
            zox_add(health, StatState);
            set_ZoxName(world, health, "Health");
            zox_setv(health, StatValue, 10);
            zox_setv(health, StatValueMax, 10);
            zox_set_parent(world, health, e);
            zox_setv(e, CombatState, zox_combat_peace);
        }
        return 0;
    }
    // each in a fight of 8 to 30 frames, begun a frame after another's, its health falling and back
    for (int i = 0; i < zox_tst_hbb_count; i++) {
        const entity e = zox_tst_hbb[i];
        const int most = 20 + i, at = (f + i * 3) % most;
        const entity health = zox_get_child_by_id(world, e, zox_id(StatHealth));
        zox_setv(health, StatValue, 10 - (at / 5 * 7) % 11);
        zox_setv(e, CombatState, at == 1 ? zox_combat_enter_battle : at == most - 1 && f > most ? zox_combat_leaving : zox_combat_battle);
        const entity bar = zox_get_link(world, e, HealthbarLink);
        if (zox_valid(bar)) {
            const int wide = zox_tst_hbb_wide;
            zox_tst_hbb_look(world, bar, bar);
            zox_tst_hbb_out[i] = zox_tst_hbb_wide > wide ? zox_tst_hbb_out[i] + 1 : 0;
            if (zox_tst_hbb_out[i] > zox_tst_hbb_longest) {
                zox_tst_hbb_longest = zox_tst_hbb_out[i];
                zox_log("[tst] frame [%i] fighter [%i] out for [%i] frames, its health [%f]", f, i, zox_tst_hbb_longest, zox_getv(health, StatValue));
            }
        } else {
            zox_tst_hbb_out[i] = 0;
        }
    }
    zox_tst_progress(f);
    return f >= zox_tst_hbb_rounds * 8;
}

static void zox_tst_healthbar_bounds_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_hbb_seen > 1000, "only [%i] parts looked at", zox_tst_hbb_seen);
    zox_log("[tst] furthest: a front [%f], a letter [%f], another [%f], the longest [%i] frames", zox_tst_hbb_most[0], zox_tst_hbb_most[1], zox_tst_hbb_most[2], zox_tst_hbb_longest);
    zox_tst_check(!zox_tst_hbb_wide, "[%i] of [%i] parts reach out of their canvas", zox_tst_hbb_wide, zox_tst_hbb_seen);
}
