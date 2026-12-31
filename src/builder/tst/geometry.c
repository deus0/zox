// tst: what's built of faces, by its volume, its area and its edges: closed, every one has another face's on it
//  - builder_shapes: a box, a plane in cells, a column, a cone, stairs, a roof, a ramp, an arch, a pipe, an L of a room, each looking out
//  - builder_round: outlines turned round, a ball, soft edges, tubes, a ring of eight and none
//  - builder_extrude: out by a normal, along a way, in, several faces as one; what's solid goes with them
//  - builder_edit: inset, subdivide, transform, mirror, flip, delete, roughen, combine and join
//  - builder_cut: a doorway, a window, a corner, through two shapes, turned; and a slice for a band
//  - run: bash bsh/tst.sh builder_shapes --module builder
static void builder_shapes_check(ecs* world) {
    (void) world;
    const float3 at = { 3, 1, -2 };
    builder_geometry g = { 0 };
    builder_box(&g, at, (float3) { 2, 3, 4 });
    builder_tst_is(builder_tst_volume(&g), 24, "a box's volume");
    builder_tst_is(builder_tst_solid(&g), 24, "what's solid of it");
    builder_tst_closed(&g, "a box");
    zox_tst_check(g.points_count == 8 && g.faces_count == 6, "a box has [%i] points and [%i] faces", g.points_count, g.faces_count);
    builder_geometry_free(&g);
    builder_plane(&g, at, (float2) { 4, 2 }, (int2) { 4, 3 });
    const builder_pick top = { .faces = builder_faces_top, .above = -FLT_MAX, .below = FLT_MAX };
    zox_tst_check(g.faces_count == 12 && g.points_count == 20, "a plane of 4 by 3 has [%i] faces, [%i] points", g.faces_count, g.points_count);
    builder_tst_is(builder_tst_area(&g, &top), 8, "what of a plane looks up");
    builder_geometry_free(&g);
    builder_cylinder(&g, at, (float3) { 2, 3, 2 }, 24, 1);
    builder_tst_is(builder_tst_volume(&g), 24 * 0.5f * sinf((float) M_PI / 12) * 3, "a column's volume");
    builder_tst_closed(&g, "a column");
    builder_geometry_free(&g);
    builder_cylinder(&g, at, (float3) { 2, 3, 2 }, 8, 0);
    builder_tst_is(builder_tst_volume(&g), 8 * 0.5f * sinf((float) M_PI / 4), "a cone's volume");
    builder_tst_closed(&g, "a cone");
    builder_geometry_free(&g);
    builder_stairs(&g, at, (float3) { 2, 1, 4 }, 4);
    builder_tst_is(builder_tst_volume(&g), 2 * (0.25f + 0.5f + 0.75f + 1), "the stairs' volume");
    builder_tst_is(builder_tst_solid(&g), 5, "what's solid of them");
    builder_geometry_free(&g);
    builder_prism(&g, at, (float3) { 4, 2, 6 });
    builder_tst_is(builder_tst_volume(&g), 24, "a roof's volume");
    builder_tst_closed(&g, "a roof");
    builder_geometry_free(&g);
    builder_ramp(&g, at, (float3) { 2, 1, 3 });
    builder_tst_is(builder_tst_volume(&g), 3, "a ramp's volume");
    builder_tst_closed(&g, "a ramp");
    builder_geometry_free(&g);
    const float half_ring = 16 * 0.5f * sinf((float) M_PI / 16) * (4 - 2.25f);
    builder_ring(&g, at, (float3) { 4, 2, 1 }, 0.5f, 16, 1);
    builder_tst_is(builder_tst_volume(&g), half_ring, "an arch's volume");
    builder_tst_closed(&g, "an arch");
    builder_geometry_free(&g);
    builder_ring(&g, at, (float3) { 4, 1, 4 }, 0.5f, 32, 0);
    builder_tst_is(builder_tst_volume(&g), half_ring * 2, "a pipe's volume");
    builder_tst_closed(&g, "a pipe");
    builder_geometry_free(&g);
    const float2 room[] = { { 0, 0 }, { 0, 4 }, { 2, 4 }, { 2, 2 }, { 4, 2 }, { 4, 0 } };     // clockwise: turned round
    zox_tst_check(builder_polygon(&g, at, room, 6), "an L isn't a room");
    builder_tst_is(builder_tst_area(&g, &top), 12, "an L's floor");
    builder_geometry_free(&g);
    const float2 crossed[] = { { 0, 0 }, { 2, 2 }, { 2, 0 }, { 0, 2 } };
    zox_tst_check(!builder_polygon(&g, at, crossed, 4), "an outline over itself is a room");
    builder_geometry_free(&g);
}

// a row, a ring; round shapes near what they'd be with no sides, soft edges, a tube through a corner
static void builder_round_check(ecs* world) {
    (void) world;
    const float3 at = { 3, 1, -2 };
    const float pi = (float) M_PI, sided = 32 * 0.5f * sinf(2 * pi / 32);
    builder_geometry g = { 0 };
    const float2 column[] = { { 0, 0 }, { 1, 0 }, { 1, 3 }, { 0, 3 } }, down[] = { { 0, 3 }, { 1, 3 }, { 1, 0 }, { 0, 0 } }, open[] = { { 1, 0 }, { 1, 3 } };
    const struct { const float2* points; int count; } outlines[] = { { column, 4 }, { down, 4 }, { open, 2 } };
    for (int i = 0; i < 3; i++) {
        zox_tst_check(builder_revolve(&g, at, outlines[i].points, outlines[i].count, 32), "outline [%i] is refused", i);
        builder_tst_is(builder_tst_volume(&g), sided * 3, "an outline turned round");
        builder_tst_closed(&g, "an outline turned round");
        builder_geometry_free(&g);
    }
    const float2 left[] = { { 0, 0 }, { -1, 0 }, { 0, 3 } };
    zox_tst_check(!builder_revolve(&g, at, left, 3, 8), "an outline left of its middle is turned round");
    builder_geometry_free(&g);
    builder_ball(&g, at, (float3) { 2, 4, 2 }, 32);
    const float ball = builder_tst_volume(&g), whole = 4 / 3.0f * pi * 2;
    zox_tst_check(ball < whole && ball > whole * 0.97f, "a ball has [%f] in it, not near [%f]", ball, whole);
    builder_tst_closed(&g, "a ball");
    builder_geometry_free(&g);
    builder_box_bevelled(&g, at, (float3) { 2, 3, 4 }, 0.1f);
    // 12 edges off, their corners counted three times over and put back once
    builder_tst_is(builder_tst_volume(&g), 24 - 0.005f * 4 * (2 + 3 + 4) + 8 * 0.001f / 3, "a box with soft edges");
    builder_tst_closed(&g, "a box with soft edges");
    zox_tst_check(g.faces_count == 26, "it has [%i] faces, not 26", g.faces_count);
    builder_geometry_free(&g);
    const float3 way[] = { { 0, 0, 0 }, { 3, 0, 0 }, { 3, 2, 0 } };
    zox_tst_check(builder_tube(&g, at, way, 3, 0.2f, 32, 1, 1, 0), "a tube is refused");
    builder_tst_is(builder_tst_volume(&g), sided * 0.01f * 5, "a tube with a corner");
    builder_tst_closed(&g, "a tube");
    builder_geometry_free(&g);
    builder_tube(&g, at, way, 3, 0.2f, 12, 8, 1, 0);
    builder_tst_closed(&g, "a tube that bends");
    zox_tst_check(builder_tst_volume(&g) > 0.1f, "a tube that bends has [%f] in it", builder_tst_volume(&g));
    builder_geometry_free(&g);
    builder_box(&g, (float3) { 5, 0, 0 }, float3_one);
    builder_repeat(&g, 8, &(builder_place) { float3_zero, builder_rotation((float3) { 0, 45, 0 }), float3_one });
    builder_tst_is(builder_tst_volume(&g), 8, "a ring of 8");
    builder_tst_is(builder_tst_solid(&g), 8, "what's solid of a ring of 8");
    float3 sum = float3_zero;
    for (int i = 0; i < g.points_count; i++) {
        sum = float3_add(sum, g.points[i]);
    }
    zox_tst_check(fabsf(sum.x) < 0.01f && fabsf(sum.z) < 0.01f, "a ring's middle is [%f %f]", sum.x, sum.z);
    builder_repeat(&g, 0, &builder_place_none);
    zox_tst_check(!g.faces_count && !g.solids_count, "none of it is [%i] faces", g.faces_count);
    builder_geometry_free(&g);
}

static void builder_extrude_check(ecs* world) {
    (void) world;
    const builder_pick top = { .faces = builder_faces_top, .above = -FLT_MAX, .below = FLT_MAX }, sides = { .faces = builder_faces_sides, .above = -FLT_MAX, .below = FLT_MAX }, last = { .faces = builder_faces_last, .above = -FLT_MAX, .below = FLT_MAX };
    builder_geometry g = { 0 };
    builder_box(&g, float3_zero, (float3) { 2, 1, 2 });
    zox_tst_check(builder_extrude(&g, &top, float3_zero, 2) == 1, "a box has more than one top");
    builder_tst_is(builder_tst_volume(&g), 12, "a box 2 higher");
    builder_tst_is(builder_tst_solid(&g), 12, "what's solid of it");
    builder_tst_closed(&g, "a box 2 higher");
    // its last is the one that was moved: a panel in it
    builder_inset(&g, &last, 0.5f);
    builder_tst_closed(&g, "with a border");
    builder_extrude(&g, &last, float3_zero, -0.5f);
    builder_tst_is(builder_tst_volume(&g), 11.5f, "with a hollow in its top");
    builder_tst_is(builder_tst_solid(&g), 11.5f, "what's solid with it");
    builder_tst_closed(&g, "with a hollow");
    builder_geometry_free(&g);
    // four sides as one: a wider box, its corners filled
    builder_box(&g, float3_zero, (float3) { 2, 1, 2 });
    builder_extrude(&g, &sides, float3_zero, 1);
    builder_tst_is(builder_tst_volume(&g), 16, "a box a metre wider all round");
    builder_tst_closed(&g, "a box wider all round");
    builder_geometry_free(&g);
    // along a way of its own: leaning, as much in it
    builder_box(&g, float3_zero, (float3) { 1, 1, 1 });
    builder_extrude(&g, &top, (float3) { 1, 1, 0 }, 2);
    builder_tst_is(builder_tst_volume(&g), 3, "one leaning");
    builder_tst_closed(&g, "one leaning");
    builder_geometry_free(&g);
    // cells together: no walls between them
    builder_plane(&g, float3_zero, (float2) { 4, 4 }, (int2) { 4, 4 });
    builder_extrude(&g, &top, float3_zero, 1);
    zox_tst_check(g.faces_count == 16 + 16, "16 cells together have [%i] faces, not 16 and 16 round them", g.faces_count);
    builder_geometry_free(&g);
}

static void builder_edit_check(ecs* world) {
    (void) world;
    builder_geometry g = { 0 }, other = { 0 };
    builder_box(&g, float3_zero, (float3) { 2, 2, 2 });
    builder_subdivide(&g, &builder_pick_all, 2);
    zox_tst_check(g.faces_count == 96, "a box subdivided twice has [%i] faces, not 96", g.faces_count);
    builder_tst_is(builder_tst_volume(&g), 8, "a box subdivided");
    builder_tst_closed(&g, "a box subdivided");
    builder_roughen(&g, &builder_pick_all, 0.05f, 7);
    builder_geometry_add(&other, &g);
    zox_tst_check(fabsf(builder_tst_volume(&g) - 8) > 0.0001f && fabsf(builder_tst_volume(&g) - 8) < 2, "rough it's [%f]", builder_tst_volume(&g));
    builder_tst_closed(&g, "a rough box");
    builder_geometry_free(&other);
    builder_geometry_free(&g);
    builder_box(&g, float3_zero, (float3) { 1, 2, 3 });
    const builder_place place = { { 1, 0, 0 }, builder_rotation((float3) { 0, 90, 0 }), { 2, 1, 1 } };
    builder_transform(&g, &builder_pick_all, &place);
    builder_tst_is(builder_tst_volume(&g), 12, "a box scaled and turned");
    builder_tst_is(builder_tst_solid(&g), 12, "what's solid of it");
    builder_tst_is(g.solids[0].box.centre.x, 1, "where it's moved to");
    const float3 east = float4_rotate_float3(place.rotation, (float3) { 1, 0, 0 });
    zox_tst_check(fabsf(east.x) < 0.01f && fabsf(east.z) > 0.99f, "90 degrees turn east to [%f %f %f]", east.x, east.y, east.z);
    // half of something, whole: from x 0 to 3 now, mirrored at 3
    builder_mirror(&g, 0, 4);
    builder_tst_is(builder_tst_volume(&g), 24, "it and its mirror image");
    builder_tst_is(builder_tst_solid(&g), 24, "what's solid of both");
    builder_flip(&g, &builder_pick_all);
    builder_tst_is(builder_tst_volume(&g), -24, "turned inside out");
    const builder_pick top = { .faces = builder_faces_bottom, .above = -FLT_MAX, .below = FLT_MAX };
    zox_tst_check(builder_delete(&g, &top) == 2 && g.faces_count == 10, "without its 2 ends it has [%i] faces", g.faces_count);
    builder_geometry_free(&g);
    // two boxes side by side: combined they have the walls between them, joined they don't
    builder_box(&g, float3_zero, float3_one);
    builder_box(&other, (float3) { 1, 0, 0 }, float3_one);
    builder_geometry_add(&g, &other);
    zox_tst_check(g.faces_count == 12 && g.points_count == 16, "two combined have [%i] faces", g.faces_count);
    builder_join(&g);
    zox_tst_check(g.faces_count == 10 && g.points_count == 12, "two joined have [%i] faces, [%i] points", g.faces_count, g.points_count);
    builder_tst_is(builder_tst_volume(&g), 2, "two joined");
    builder_tst_closed(&g, "two joined");
    builder_geometry_free(&other);
    builder_geometry_free(&g);
}

// by its middle
static builder_hole builder_tst_hole(float3 at, float3 size, float turn) {
    return builder_hole_of((float3) { at.x, at.y - size.y * 0.5f, at.z }, size, builder_rotation((float3) { 0, turn, 0 }), builder_hole_box);
}

static void builder_cut_check(ecs* world) {
    (void) world;
    const builder_pick last = { .faces = builder_faces_last, .above = -FLT_MAX, .below = FLT_MAX }, south = { .faces = builder_faces_south, .above = -FLT_MAX, .below = FLT_MAX };
    builder_geometry g = { 0 };
    builder_box(&g, float3_zero, (float3) { 6, 3, 0.2f });
    // a doorway down to the floor: the hole's bottom is with the wall's
    const builder_hole door = builder_tst_hole((float3) { -1.5f, 1, 0 }, (float3) { 1, 2, 1 }, 0);
    zox_tst_check(builder_cut(&g, &door) == 3, "a doorway has other than its 3 sides");
    builder_tst_is(builder_tst_volume(&g), 3.6f - 0.4f, "a wall with a doorway");
    builder_tst_is(builder_tst_solid(&g), 3.2f, "what's solid of it");
    builder_tst_is(builder_tst_area(&g, &last), 0.2f * 5, "the doorway's sides");
    builder_tst_is(builder_tst_area(&g, &south), 18 - 2, "the wall's face round it");
    const builder_hole window = builder_tst_hole((float3) { 1.5f, 1.5f, 0 }, (float3) { 1, 1, 1 }, 0);
    zox_tst_check(builder_cut(&g, &window) == 4, "a window has other than its 4 sides");
    builder_tst_is(builder_tst_volume(&g), 3, "with a window too");
    builder_tst_is(builder_tst_solid(&g), 3, "what's solid of that");
    // one turned, right through; and one that's nowhere
    const builder_hole slit = builder_tst_hole((float3) { 0, 1.5f, 0 }, (float3) { 0.1f, 1, 3 }, 45);
    builder_cut(&g, &slit);
    builder_tst_is(builder_tst_volume(&g), 3 - 0.1f * sqrtf(2) * 0.2f, "with a slit through it at 45 degrees");
    const builder_hole away = builder_tst_hole((float3) { 0, 9, 0 }, float3_one, 0);
    const int faces = g.faces_count;
    zox_tst_check(!builder_cut(&g, &away) && g.faces_count == faces, "a hole in the air cut it");
    builder_geometry_free(&g);
    // half in a side: a niche, not through
    builder_box(&g, float3_zero, (float3) { 2, 2, 2 });
    const builder_hole niche = builder_tst_hole((float3) { 0, 1, -1 }, (float3) { 1, 1, 1 }, 0);
    zox_tst_check(builder_cut(&g, &niche) == 5, "a niche has other than 5 sides");
    builder_tst_is(builder_tst_volume(&g), 7.5f, "a box with a niche");
    builder_geometry_free(&g);
    // an arched doorway and a round window
    builder_box(&g, float3_zero, (float3) { 6, 4, 0.5f });
    const builder_hole arch = builder_hole_of((float3) { -1.5f, 0, 0 }, (float3) { 2, 3, 1 }, quaternion_identity, builder_hole_arch);
    const builder_hole pane = builder_hole_of((float3) { 1.5f, 1, 0 }, (float3) { 2, 2, 1 }, quaternion_identity, builder_hole_round);
    zox_tst_check(builder_cut(&g, &arch) == 14, "an arch has other than its 2 sides and 12 bends");
    const float bow = 12 * 0.5f * sinf((float) M_PI / 12);
    builder_tst_is(builder_tst_volume(&g), 12 - (4 + bow) * 0.5f, "a wall with an arched doorway");
    zox_tst_check(builder_cut(&g, &pane) == 24, "a round window has other than its 24 bends");
    builder_tst_is(builder_tst_volume(&g), 12 - (4 + bow * 3) * 0.5f, "with a round window too");
    zox_tst_check(fabsf(builder_tst_solid(&g) - builder_tst_volume(&g)) < 0.15f, "what's solid of it is [%f] of [%f]", builder_tst_solid(&g), builder_tst_volume(&g));
    builder_geometry_free(&g);
    // a band round a wall: only edges are made
    builder_box(&g, float3_zero, (float3) { 4, 3, 1 });
    const builder_pick sides = { .faces = builder_faces_sides, .above = -FLT_MAX, .below = FLT_MAX };
    zox_tst_check(builder_slice(&g, &sides, (float3) { 0, 1, 0 }, float3_up) == 4, "a slice doesn't go through its 4 sides");
    builder_tst_is(builder_tst_volume(&g), 12, "a wall sliced");
    builder_tst_closed(&g, "a wall sliced");
    const builder_pick band = { .faces = builder_faces_sides, .above = -FLT_MAX, .below = 1 };
    builder_tst_is(builder_tst_area(&g, &band), 10, "the band under it");
    builder_geometry_free(&g);
}
