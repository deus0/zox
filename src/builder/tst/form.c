// tst: shapes taken further, by what's in them, their open edges and their sizes
//  - builder_along: an outline swept straight, tapered to a point, twisted, round a loop and with a corner that goes in; copies along a path
//  - builder_loft: an outline with a size at each point of its path, from a point to a point, into another outline; corners made round; rings, part of one, a spring
//  - builder_shell: a plane and an open box given a thickness, in and out
//  - builder_overlap: faces on each other found where they're seen, not side by side, back to back or inside of something
//  - builder_deform: twisted, tapered, bent and bulged, what's solid of it with it
//  - builder_boolean: two boxes and a ball carved, overlapped and united, their materials, and shapes that only touch
//  - builder_edges: every edge beveled, a box rounded, neither opens it, and an open one isn't beveled
//  - builder_strewn: copies on a face apart from each other, pieces moved and shaded by a seed; faces picked by count, share and way
//  - builder_part: a model of another file as one geometry with its materials, repeated; number nodes, loops, if= and sums' functions in a file
//  - run: bash bsh/tst.sh builder_boolean --module builder
static float3 builder_tst_size(const builder_geometry* g) {
    float3 low, high;
    builder_bounds(g, &low, &high);
    return float3_sub(high, low);
}

static void builder_along_check(ecs* world) {
    (void) world;
    const float2 square[] = { { -0.5f, 0 }, { 0.5f, 0 }, { 0.5f, 1 }, { -0.5f, 1 } }, corner[] = { { 0, 0 }, { 0, 1 }, { 0.2f, 1 }, { 0.2f, 0.2f }, { 1, 0.2f }, { 1, 0 } };
    const float3 north[] = { { 0, 0, 0 }, { 0, 0, 4 } }, round[] = { { 0, 0, 0 }, { 0, 0, 4 }, { 4, 0, 4 }, { 4, 0, 0 } };
    builder_geometry g = { 0 };
    builder_swept swept = { float3_zero, square, north, 4, 2, 1, 1, 0, 1, 0, NULL, NULL };
    zox_tst_check(builder_sweep(&g, &swept), "a square north is refused");
    builder_tst_is(builder_tst_volume(&g), 4, "a square swept 4 metres");
    builder_tst_is(builder_tst_solid(&g), 4, "what's solid of it");
    builder_tst_is(builder_tst_size(&g).y, 1, "its height, up as it's drawn");
    builder_tst_closed(&g, "a square swept");
    builder_geometry_free(&g);
    swept.end = 0;
    builder_sweep(&g, &swept);
    builder_tst_is(builder_tst_volume(&g), 4.0f / 3, "a square to a point, a pyramid");
    builder_tst_closed(&g, "a pyramid");
    builder_geometry_free(&g);
    swept = (builder_swept) { float3_zero, corner, round, 6, 4, 1, 1, 0, 1, 1, NULL, NULL };
    zox_tst_check(builder_sweep(&g, &swept) && !builder_tst_open(&g), "a moulding round a loop has [%i] open edges", builder_tst_open(&g));
    zox_tst_check(builder_tst_volume(&g) > 4 && g.faces_count == 24, "it's [%f] and [%i] faces", builder_tst_volume(&g), g.faces_count);
    builder_geometry_free(&g);
    swept = (builder_swept) { float3_zero, corner, north, 6, 2, 8, 1, 90, 1, 0, NULL, NULL };
    builder_sweep(&g, &swept);
    builder_tst_closed(&g, "an L twisted a quarter round");
    builder_geometry_free(&g);
    const float3 same[] = { { 0, 0, 0 }, { 0, 0, 0 } };
    swept.path = same;
    zox_tst_check(!builder_sweep(&g, &swept) && !g.faces_count, "a path of one point twice isn't refused");
    builder_box(&g, float3_zero, (float3) { 0.1f, 1, 0.1f });
    zox_tst_check(builder_follow(&g, round, 4, 1, 8, 1, 1) && g.solids_count == 8, "8 posts round a loop are [%i]", g.solids_count);
    builder_tst_is(builder_tst_volume(&g), 0.08f, "8 posts");
    builder_tst_is(g.solids[1].box.centre.z, 2, "the second, 2 of 16 metres on");
    builder_geometry_free(&g);
}

static void builder_loft_check(ecs* world) {
    (void) world;
    const float2 square[] = { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { 0.5f, 0.5f }, { -0.5f, 0.5f } }, wide[] = { { -1, -0.5f }, { 1, -0.5f }, { 1, 0.5f }, { -1, 0.5f } };
    const float3 path[] = { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 0, 3 } };
    const float2 sizes[] = { { 1, 1 }, { 2, 2 }, { 2, 2 } }, points[] = { { 0, 0 }, { 1, 1 }, { 0, 0 } };
    builder_geometry g = { 0 };
    builder_swept swept = { float3_zero, square, path, 4, 3, 1, 1, 0, 1, 0, sizes, NULL };
    builder_sweep(&g, &swept);
    builder_tst_is(builder_tst_volume(&g), (1 + 2 + 4) / 3.0f + 8, "from 1 to 2 metres wide in one, then 2 on");
    builder_tst_closed(&g, "a loft");
    builder_geometry_free(&g);
    swept.sizes = points;
    builder_sweep(&g, &swept);
    builder_tst_is(builder_tst_volume(&g), 1, "from a point to a point 3 metres on");
    builder_tst_closed(&g, "a loft from a point to a point");
    zox_tst_check(g.faces_count == 8, "it has [%i] faces, not 8", g.faces_count);
    builder_geometry_free(&g);
    swept.sizes = NULL;
    swept.to = wide;
    builder_sweep(&g, &swept);
    builder_tst_is(builder_tst_volume(&g), 4.5f, "a square into one twice as wide");
    builder_tst_closed(&g, "one outline into another");
    builder_geometry_free(&g);
    // corners
    float2 plan[builder_sides_most] = { { 0, 0 }, { 2, 0 }, { 2, 2 }, { 0, 2 } };
    const int count = builder_outline_rounded(plan, 4, 0.5f);
    zox_tst_check(count == 20, "a square's corners in 4 bends are [%i] points, not 20", count);
    builder_polygon(&g, float3_zero, plan, count);
    zox_tst_check(fabsf(g.points[g.points_count / 2].x) <= 2 && builder_tst_size(&g).x > 1.999f, "it isn't as wide as it was");
    builder_geometry_free(&g);
    // rings
    const float2 bar[] = { { 1, 0 }, { 2, 0 }, { 2, 0.5f }, { 1, 0.5f } };
    zox_tst_check(builder_round_ring(&g, float3_zero, bar, 4, 32, 0, 360) && g.solids_count == 32, "a ring has [%i] solids", g.solids_count);
    const float whole = builder_tst_volume(&g);
    zox_tst_check(fabsf(whole - (float) M_PI * 1.5f) < 0.05f, "a ring is [%f]", whole);
    builder_tst_closed(&g, "a ring");
    builder_geometry_free(&g);
    builder_round_ring(&g, float3_zero, bar, 4, 8, 0, 90);
    zox_tst_check(fabsf(builder_tst_volume(&g) * 4 - whole) < 0.05f && g.points[g.points_count - 1].z > 0.9f, "a quarter of it is [%f], north to [%f]", builder_tst_volume(&g),
        g.points[g.points_count - 1].z);
    builder_tst_closed(&g, "a quarter of a ring");
    builder_geometry_free(&g);
    zox_tst_check(!builder_round_ring(&g, float3_zero, square, 4, 8, 0, 360), "a ring over its own middle isn't refused");
    zox_tst_check(builder_coil(&g, float3_zero, (float3) { 1, 2, 1 }, 3, 0.1f, 6) && g.solids_count == 1, "a spring has [%i] solids", g.solids_count);
    const float3 size = builder_tst_size(&g);
    zox_tst_check(fabsf(size.y - 2) < 0.03f && size.x < 1.01f && size.x > 0.97f, "a spring is [%f %f %f]", size.x, size.y, size.z);
    builder_tst_closed(&g, "a spring");
    builder_geometry_free(&g);
}

static void builder_shell_check(ecs* world) {
    (void) world;
    builder_geometry g = { 0 };
    builder_plane(&g, float3_zero, (float2) { 2, 1 }, (int2) { 4, 2 });
    builder_thicken(&g, 0.1f);
    builder_tst_is(builder_tst_volume(&g), 0.2f, "a sheet 0.1 thick");
    builder_tst_closed(&g, "a sheet with a thickness");
    builder_geometry_free(&g);
    const builder_pick top = { .faces = builder_faces_top, .above = -FLT_MAX, .below = FLT_MAX };
    const float amounts[] = { 0.1f, -0.1f }, volumes[] = { 1 - 0.8f * 0.8f * 0.9f, 1.2f * 1.2f * 1.1f - 1 };
    for (int i = 0; i < 2; i++) {
        builder_box(&g, float3_zero, float3_one);
        builder_delete(&g, &top);
        builder_thicken(&g, amounts[i]);
        builder_tst_is(builder_tst_volume(&g), volumes[i], i ? "a box out of an open one" : "a box in an open one");
        builder_tst_closed(&g, "a shell");
        builder_geometry_free(&g);
    }
}

static void builder_overlap_check(ecs* world) {
    (void) world;
    // beside, on, and out of a box of 1: each way a part of a side in its side's plane, or not
    const struct { float3 at, size; int count; const char* name; } ways[] = {
        { { 1, 0, 0 }, { 1, 1, 1 }, 0, "beside it" }, { { 0, 1, 0 }, { 0.5f, 1, 0.5f }, 0, "on it" }, { { 0, 0.5f, 0 }, { 0.5f, 0.5f, 0.5f }, 1, "up to its top" },
        { { 0.5f, 0, 0 }, { 1, 1, 1 }, 4, "half in it" }, { { 0, 0.25f, 0 }, { 0.5f, 0.5f, 0.5f }, 0, "inside of it" }, { { 0, 0.51f, 0 }, { 0.5f, 0.5f, 0.5f }, 0, "a little out of it" } };
    for (size_t i = 0; i < sizeof(ways) / sizeof(*ways); i++) {
        builder_geometry g = { 0 };
        builder_overlap_at found[8];
        builder_box(&g, float3_zero, float3_one);
        builder_box(&g, ways[i].at, ways[i].size);
        const int count = builder_overlaps(&g, 1, found, 8);
        zox_tst_check(count == ways[i].count, "a box %s has [%i] sides on its, not [%i]", ways[i].name, count, ways[i].count);
        zox_tst_check(count != 1 || (fabsf(found[0].area - 0.25f) < 0.001f && fabsf(found[0].at.y - 1) < 0.001f), "they share [%f] at [%f]", found[0].area, found[0].at.y);
        builder_geometry_free(&g);
    }
}

static void builder_deform_check(ecs* world) {
    (void) world;
    builder_geometry g = { 0 };
    builder_box(&g, float3_zero, (float3) { 1, 4, 1 });
    builder_deform(&g, builder_tapered, 1, 0, 0.5f);
    builder_tst_is(builder_tst_volume(&g), 4 * (1 + 0.5f + 0.25f) / 3, "a post half as wide at its top");
    builder_geometry_free(&g);
    builder_box(&g, float3_zero, (float3) { 1, 4, 1 });
    for (int i = 1; i < 16; i++) {
        builder_slice(&g, &builder_pick_all, (float3) { 0, i * 0.25f, 0 }, float3_up);
    }
    builder_geometry bent = { 0 }, bulged = { 0 };
    builder_geometry_add(&bent, &g);
    builder_geometry_add(&bulged, &g);
    builder_deform(&g, builder_twisted, 1, 0, 90);
    builder_tst_closed(&g, "a post twisted");
    zox_tst_check(fabsf(builder_tst_volume(&g) - 4) < 0.15f, "twisted it's [%f], not 4", builder_tst_volume(&g));
    // a quarter round to the east: its top is as far east as it's up, looking east
    builder_deform(&bent, builder_bent, 1, 0, 90);
    const float3 size = builder_tst_size(&bent);
    zox_tst_check(fabsf(builder_tst_volume(&bent) - 4) < 0.1f && fabsf(size.x - (4 / (float) M_PI * 2 + 0.5f)) < 0.05f, "bent it's [%f], [%f] wide", builder_tst_volume(&bent), size.x);
    builder_tst_closed(&bent, "a post bent");
    builder_deform(&bulged, builder_bulged, 1, 0, 0.5f);
    builder_tst_is(builder_tst_size(&bulged).x, 1.5f, "a barrel's middle");
    builder_geometry_free(&g);
    builder_geometry_free(&bent);
    builder_geometry_free(&bulged);
}

static void builder_boolean_check(ecs* world) {
    (void) world;
    // two of 2 metres that share a corner of 1
    const struct { void (*does)(builder_geometry*, const builder_geometry*); float volume; const char* name; } ways[] = {
        { builder_carve, 7, "carved" }, { builder_overlap, 1, "overlapped" }, { builder_unite, 15, "united" } };
    for (int i = 0; i < 3; i++) {
        builder_geometry g = { 0 }, other = { 0 };
        builder_box(&g, float3_zero, float3_single(2));
        builder_box(&other, (float3) { 1, 1, 1 }, float3_single(2));
        builder_faces_material(&other, &builder_pick_all, 2);
        ways[i].does(&g, &other);
        builder_tst_is(builder_tst_volume(&g), ways[i].volume, ways[i].name);
        int theirs = 0;
        for (int j = 0; j < g.faces_count; j++) {
            theirs += g.faces[j].material == 2 && g.faces[j].flags & builder_last;
        }
        zox_tst_check(theirs >= 3, "%s it has [%i] faces of the other's material", ways[i].name, theirs);
        zox_tst_check(i == 2 || fabsf(builder_tst_solid(&g) - ways[i].volume) < 0.01f, "%s what's solid is [%f]", ways[i].name, builder_tst_solid(&g));
        builder_geometry_free(&g);
        builder_geometry_free(&other);
    }
    // a bowl: a ball out of a box's top
    builder_geometry g = { 0 }, ball = { 0 };
    builder_box(&g, float3_zero, (float3) { 2, 1, 2 });
    builder_ball(&ball, (float3) { 0, 0.25f, 0 }, float3_single(1.5f), 16);
    const float whole = builder_tst_volume(&ball);
    builder_carve(&g, &ball);
    zox_tst_check(fabsf(builder_tst_volume(&g) - (4 - whole * 0.5f)) < 0.01f, "a bowl is [%f], half a ball of [%f] out of 4", builder_tst_volume(&g), whole);
    builder_geometry_free(&g);
    builder_geometry_free(&ball);
    // side by side: carved it's as it was, united the walls between are gone
    builder_geometry a = { 0 }, b = { 0 };
    builder_box(&a, float3_zero, float3_one);
    builder_box(&b, (float3) { 1, 0, 0 }, float3_one);
    builder_carve(&a, &b);
    zox_tst_check(a.faces_count == 6 && fabsf(builder_tst_volume(&a) - 1) < 0.001f, "one carved by what's beside it has [%i] faces", a.faces_count);
    builder_unite(&a, &b);
    builder_tst_is(builder_tst_volume(&a), 2, "two side by side united");
    zox_tst_check(a.faces_count == 10, "they have [%i] faces, not 10", a.faces_count);
    builder_geometry_free(&a);
    builder_geometry_free(&b);
}

static void builder_edges_check(ecs* world) {
    (void) world;
    builder_geometry g = { 0 }, box = { 0 };
    builder_box(&g, float3_zero, float3_single(2));
    builder_box_bevelled(&box, float3_zero, float3_single(2), 0.2f);
    zox_tst_check(builder_bevel(&g, 0.2f) && g.faces_count == 26, "a box beveled has [%i] faces, not 6 sides, 12 edges and 8 corners", g.faces_count);
    builder_tst_is(builder_tst_volume(&g), builder_tst_volume(&box), "it's as a box made so");
    builder_tst_closed(&g, "a box beveled");
    builder_geometry_free(&g);
    builder_geometry_free(&box);
    const float2 plan[] = { { 0, 0 }, { 2, 0 }, { 2, 1 }, { 1, 1 }, { 1, 2 }, { 0, 2 } };
    const float3 up[] = { { 0, 0, 0 }, { 0, 1, 0 } };
    const builder_swept corner = { float3_zero, plan, up, 6, 2, 1, 1, 0, 1, 0, NULL, NULL };
    builder_sweep(&g, &corner);
    zox_tst_check(builder_bevel(&g, 0.1f) && !builder_tst_open(&g) && builder_tst_volume(&g) < 3, "an L beveled is [%f] with [%i] open edges", builder_tst_volume(&g), builder_tst_open(&g));
    builder_geometry_free(&g);
    builder_plane(&g, float3_zero, float2_single(1), int2_single(1));
    zox_tst_check(!builder_bevel(&g, 0.1f) && g.faces_count == 1, "a plane, that's open, is beveled");
    builder_geometry_free(&g);
    // a box rounded: nearly a ball, closed, its normals out of its middle
    builder_box(&g, float3_zero, float3_single(2));
    builder_smooth_off(&g, 3);
    zox_tst_check(g.faces_count == 384 && !builder_tst_open(&g), "rounded it has [%i] faces, [%i] open edges", g.faces_count, builder_tst_open(&g));
    float least = FLT_MAX, most = 0, out = 1;
    for (int i = 0; i < g.points_count; i++) {
        const float reach = float3_distance(g.points[i], (float3) { 0, 1, 0 });
        least = float_min(least, reach);
        most = float_max(most, reach);
    }
    for (int i = 0; i < g.corners_count; i++) {
        out = float_min(out, float3_dot(g.corners[i].normal, float3_normalize(float3_sub(g.points[g.corners[i].point], (float3) { 0, 1, 0 }))));
    }
    zox_tst_check(most < 1 && least > most * 0.85f && out > 0.95f, "it reaches [%f] to [%f] from its middle, its normals [%f] out", least, most, out);
    builder_geometry_free(&g);
}

static void builder_strewn_check(ecs* world) {
    (void) world;
    builder_geometry floor = { 0 }, one = { 0 }, g = { 0 }, again = { 0 };
    const builder_pick top = { .faces = builder_faces_top, .above = -FLT_MAX, .below = FLT_MAX };
    const builder_strewn strewn = { 20, 7, { 0.5f, 1 }, 0.6f, 0 };
    builder_box(&floor, float3_zero, (float3) { 6, 1, 6 });
    builder_box(&one, float3_zero, float3_single(0.2f));
    const int made = builder_scatter(&g, &one, &floor, &top, &strewn);
    builder_scatter(&again, &one, &floor, &top, &strewn);
    zox_tst_check(made == 20 && g.solids_count == 20 && !memcmp(g.points, again.points, g.points_count * sizeof(float3)), "[%i] of 20 strewn, or not where they were", made);
    float apart = FLT_MAX, low = FLT_MAX, widest = 0;
    for (int i = 0; i < made; i++) {
        const float3 at = g.solids[i].box.centre;
        low = float_min(low, at.y - g.solids[i].box.half.y);
        widest = float_max(widest, float_max(fabsf(at.x), fabsf(at.z)));
        for (int j = 0; j < i; j++) {
            apart = float_min(apart, float2_distance((float2) { at.x, at.z }, (float2) { g.solids[j].box.centre.x, g.solids[j].box.centre.z }));
        }
    }
    zox_tst_check(apart > 0.59f && fabsf(low - 1) < 0.001f && widest <= 3, "they're [%f] apart, their bottoms at [%f], [%f] out", apart, low, widest);
    // each piece its own way, whole still
    const float was = builder_tst_volume(&g);
    zox_tst_check(builder_jitter(&g, float3_single(0.1f), (float3) { 0, 45, 0 }, 0, 3) == 20, "20 boxes aren't 20 pieces");
    builder_tst_is(builder_tst_volume(&g), was, "20 boxes moved");
    builder_tst_closed(&g, "20 boxes moved");
    builder_vary(&g, &builder_pick_all, 0.5f, 3, 0);
    float least = 1, most = 0;
    byte even = 1;
    for (int i = 0; i < g.faces_count; i++) {
        const float fade = g.corners[g.faces[i].first].fade.x;
        least = float_min(least, fade);
        most = float_max(most, fade);
        even &= i % 6 == 0 || fade == g.corners[g.faces[i - 1].first].fade.x;
    }
    zox_tst_check(even && least < 0.1f && most > 0.4f && most <= 0.5f, "they're from [%f] to [%f] darker, or not a piece one shade", least, most);
    builder_paint(&floor, &builder_pick_all, float3_one, float3_zero, 1);
    for (int i = 0; i < floor.corners_count; i++) {
        zox_tst_check(fabsf(floor.corners[i].fade.y - floor.points[floor.corners[i].point].y) < 0.001f, "a corner isn't as dark as it's high");
    }
    // of 20 tops: every other, about half, and those that look up
    const builder_pick other = { .faces = builder_faces_top, .above = -FLT_MAX, .below = FLT_MAX, .every = 2 }, half = { .above = -FLT_MAX, .below = FLT_MAX, .chance = 0.5f, .roll = 4 },
        looking = { .above = -FLT_MAX, .below = FLT_MAX, .looking = { 0, 3, 0 } };
    const int others = builder_faces_pick(&g, &other), halves = builder_faces_pick(&g, &half), up = builder_faces_pick(&g, &looking);
    zox_tst_check(others == 10 && halves > 40 && halves < 80 && up == 20, "[%i] every other, [%i] of 120 by half a chance, [%i] up", others, halves, up);
    builder_geometry_free(&floor);
    builder_geometry_free(&one);
    builder_geometry_free(&g);
    builder_geometry_free(&again);
}

static void builder_part_check(ecs* world) {
    const byte lamp = builder_tst_file(world, "tst_lamp.graph", "build tst_lamp\nvalue tall=2 lean=0 thin=root(0.04)\nmaterial red color=200,0,0\nmaterial blue color=0,0,200\nbox post size=$thin,$tall,$thin\n"
        "apply material of=post material=red\nbox top at=0,$tall,0 size=1,0.5,1\nvector up x=lean\ntransform of=top at=up\napply material of=top material=blue\ngenerate mesh posts of=post\ngenerate mesh tops of=top\n"
        "spawn mesh of=posts\nspawn mesh of=tops solid=no\n");
    const byte street = builder_tst_file(world, "tst_street.graph", "build tst_street\nvalue lamps=3 wide=2\nadd gap a=1 b=wide\npart lamp file=tst_lamp tall=3 lean=gap\nmultiply twice a=gap b=2\n"
        "vector step x=twice\nrepeat of=lamp count=$lamps at=step\nbox ends size=1,1,1 at=0,0,least($wide,5)*10\neach i=1,3\nbox crate size=1,1,1 at=$i*2,0,20+most($i,2) if=less($i,3)\n"
        "combine ends of=ends,crate if=less($i,3)\nnext\neach j=4,3\nbox never size=1,1,1\nnext\ncombine all of=lamp,ends\ngenerate mesh whole of=all\nspawn mesh of=whole\n");
    zox_tst_check(lamp && street, "a file isn't read");
    const entity graph = builder_graph_find(world, "tst_street");
    int errors = 0;
    const entity build = builder_tst_build(world, graph, float3_zero, &errors);
    entity pieces[2] = { 0 };
    const int count = zox_get_children_by_id(world, build, pieces, 2, zox_id(BuilderPiece));
    zox_tst_check(!errors && count == 1, "[%i] errors, [%i] pieces, not the one the street is", errors, count);
    if (count != 1) {
        return;
    }
    entity sections[8], solids[16];
    const int drawn = zox_get_children_by_id(world, pieces[0], sections, 8, zox_id(BuilderSection)), solid = zox_get_children_by_id(world, pieces[0], solids, 16, zox_id(BuilderSolid));
    // red, blue and none; 3 posts, their tops not, a box and 2 crates
    zox_tst_check(drawn == 3 && solid == 6, "it has [%i] materials and [%i] solid, not 3 and 6", drawn, solid);
    float east = 0, high = 0;
    for (int i = 0; i < drawn; i++) {
        const MeshVertices* vertices = zox_get(sections[i], MeshVertices);
        for (int j = 0; j < vertices->length; j++) {
            east = float_max(east, vertices->value[j].x);
            high = float_max(high, vertices->value[j].y);
        }
    }
    zox_tst_check(fabsf(east - 15.5f) < 0.01f && fabsf(high - 3.5f) < 0.01f, "its last lamp reaches [%f] east and [%f] up, not 6 twice, a half and the 3 it leans, 3 and a half", east, high);
    zox_delete(build);
}
