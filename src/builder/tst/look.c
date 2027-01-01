// tst: builder_look, how a mesh is lit and a texture lies on it
//  - normals flat, round under an angle, set; uvs a metre a tile whatever a wall's size, made larger, turned and moved; a section a material
//  - what shines: a metal's soft normals in its colours, glass none
//  - run: bash bsh/tst.sh builder_look --module builder
// what shines: its normals are in its colours, opened again as textured3D_lit.vert does
static void builder_look_shines(void) {
    builder_geometry g = { 0 };
    builder_cylinder(&g, float3_zero, (float3) { 2, 1, 2 }, 16, 1);
    builder_normals(&g, &builder_pick_all, 30);
    builder_mesh mesh = builder_mesh_of(&g);
    const builder_section* section = &mesh.sections[0];
    builder_material metal = builder_material_none;
    zox_tst_check(!builder_shines(&metal) && !builder_section_lit(section, &metal), "nothing said, a soft one shines");
    metal.metal = 1;
    zox_tst_check(builder_shines(&metal) && builder_section_lit(section, &metal), "a soft metal isn't lit as it's drawn");
    float worst = 1;
    for (int i = 0; i < section->vertices_count; i++) {
        const color c = builder_shine_color(section, &metal, i);
        const float x = (c.r - 128) / 127.0f, y = (c.g - 128) / 127.0f, z = 1 - fabsf(x) - fabsf(y), under = float_max(-z, 0);
        const float3 normal = float3_normalize((float3) { x + (x >= 0 ? -under : under), y + (y >= 0 ? -under : under), z });
        worst = float_min(worst, float3_dot(normal, section->normals[i]));
    }
    zox_tst_check(worst > 0.999f, "a normal in a colour comes back off by [%f]", worst);
    metal.alpha = 0.5f;
    zox_tst_check(!builder_section_lit(section, &metal), "glass shines");
    builder_mesh_free(&mesh);
    builder_geometry_free(&g);
}

static void builder_look_check(ecs* world) {
    (void) world;
    builder_look_shines();
    const builder_pick top = { .faces = builder_faces_top, .above = -FLT_MAX, .below = FLT_MAX }, south = { .faces = builder_faces_south, .above = -FLT_MAX, .below = FLT_MAX };
    builder_geometry g = { 0 };
    builder_cylinder(&g, float3_zero, (float3) { 2, 1, 2 }, 16, 1);
    builder_normals(&g, &builder_pick_all, 30);
    float worst = 1;
    for (int i = 0; i < g.faces_count; i++) {
        const builder_face* f = &g.faces[i];
        for (int j = 0; j < f->count; j++) {
            const float3 at = builder_corner_at(&g, f, j), normal = g.corners[f->first + j].normal;
            const float3 out = fabsf(builder_face_normal(&g, f).y) > 0.9f ? builder_face_normal(&g, f) : float3_normalize((float3) { at.x, 0, at.z });
            worst = float_min(worst, float3_dot(out, normal));
        }
    }
    zox_tst_check(worst > 0.999f, "a column's normals are off by [%f], round its side, flat on its ends", worst);
    builder_normals_set(&g, &top, (float3) { 1, 0, 0 }, 0);
    builder_faces_material(&g, &top, 3);
    builder_mesh mesh = builder_mesh_of(&g);
    zox_tst_check(mesh.sections_count == 2 && mesh.sections[1].material == 3 && mesh.sections[1].vertices_count == 16 && mesh.sections[1].indices_count == 14 * 3,
        "its top of another material is a section of its own: there are [%i]", mesh.sections_count);
    zox_tst_check(mesh.sections_count == 2 && mesh.sections[1].normals[0].x > 0.99f && mesh.sections[1].smooth, "normals that are set aren't its mesh's");
    builder_mesh_free(&mesh);
    builder_normals(&g, &builder_pick_all, 0);
    mesh = builder_mesh_of(&g);
    zox_tst_check(!mesh.sections[0].smooth, "flat again it still has its own normals");
    builder_mesh_free(&mesh);
    builder_geometry_free(&g);
    // the south of a wall 4 by 3: 4 by 3 tiles, then 2 by 1.5
    for (int turn = 0; turn < 3; turn++) {
        builder_box(&g, float3_zero, (float3) { 4, 3, 1 });
        if (turn) {
            builder_uv_transform(&g, &south, float2_single(2), turn == 2 ? 90 : 0, (float2) { 10, 0 });
        }
        builder_uv_fill(&g);
        float2 low = { FLT_MAX, FLT_MAX }, high = { -FLT_MAX, -FLT_MAX };
        builder_faces_pick(&g, &south);
        for (int i = 0; i < g.faces_count; i++) {
            for (int j = 0; g.faces[i].flags & builder_picked && j < 4; j++) {
                const float2 uv = g.corners[g.faces[i].first + j].uv;
                low = (float2) { float_min(low.x, uv.x), float_min(low.y, uv.y) };
                high = (float2) { float_max(high.x, uv.x), float_max(high.y, uv.y) };
            }
        }
        const float2 expected[] = { { 4, 3 }, { 2, 1.5f }, { 1.5f, 2 } };
        builder_tst_is(high.x - low.x, expected[turn].x, "tiles across a wall");
        builder_tst_is(high.y - low.y, expected[turn].y, "tiles up a wall");
        zox_tst_check(!turn || low.x > 7, "its texture isn't moved 10 along: from [%f]", low.x);
        builder_geometry_free(&g);
    }
    // a face once over, and a list of its own
    builder_box(&g, float3_zero, (float3) { 4, 3, 1 });
    builder_uv_map(&g, &south, builder_map_face, 1);
    const float2 uvs[] = { { 0, 0 }, { 5, 0 }, { 5, 5 }, { 0, 5 } };
    builder_uv_set(&g, &top, uvs, 4);
    float most_south = 0, most_top = 0;
    for (int i = 0; i < g.faces_count; i++) {
        for (int j = 0; j < 4; j++) {
            const float2 uv = g.corners[g.faces[i].first + j].uv;
            most_south = builder_is_picked(&g, &g.faces[i], &south) ? float_max(most_south, float_max(uv.x, uv.y)) : most_south;
            most_top = builder_is_picked(&g, &g.faces[i], &top) ? float_max(most_top, uv.x) : most_top;
        }
    }
    builder_tst_is(most_south, 1, "a face once over");
    builder_tst_is(most_top, 5, "a face's own uvs");
    builder_geometry_free(&g);
    // round a column, the seam's face too: no face goes more than its part of the way round
    builder_cylinder(&g, float3_zero, (float3) { 2, 1, 2 }, 12, 1);
    const builder_pick sides = { .faces = builder_faces_sides, .above = -FLT_MAX, .below = FLT_MAX };
    builder_uv_map(&g, &sides, builder_map_round, 1);
    float widest = 0;
    for (int i = 0; i < g.faces_count; i++) {
        for (int j = 0; builder_is_picked(&g, &g.faces[i], &sides) && j < g.faces[i].count; j++) {
            widest = float_max(widest, fabsf(g.corners[g.faces[i].first + j].uv.x - g.corners[g.faces[i].first].uv.x));
        }
    }
    zox_tst_check(widest > 0.4f && widest < 0.6f, "a side of 12 round a column has [%f] tiles, not half", widest);
    builder_geometry_free(&g);
}

// tst: builder_baked, the light worked out as it's built: open ground gets all of it, a corner less, and what's behind a wall no sun
static void builder_baked_check(ecs* world) {
    (void) world;
    builder_geometry g = { 0 };
    builder_plane(&g, float3_zero, (float2) { 12, 12 }, (int2) { 1, 1 });
    builder_box(&g, float3_zero, (float3) { 4, 3, 0.2f });
    const builder_lighting light = { 0.5f, 1.5f, 1, float3_normalize((float3) { 0, 1, -1 }), 0 };     // the sun in the south
    builder_light(&g, &light);
    builder_tst_is(builder_tst_volume(&g), 2.4f, "it's cut, not changed");
    float open = 0, corner = 0, under = 0, behind = 0, before = 0;
    for (int i = 0; i < g.faces_count; i++) {
        const builder_face* f = &g.faces[i];
        for (int j = 0; j < f->count && builder_face_normal(&g, f).y > 0.9f; j++) {
            const float3 at = builder_corner_at(&g, f, j);
            const builder_corner* c = &g.corners[f->first + j];
            const byte by = fabsf(at.x) < 1 && at.y < 0.1f;
            open = fabsf(at.z) > 4 ? float_max(open, c->dark) : open;
            corner = by && fabsf(at.z) > 0.4f && fabsf(at.z) < 0.6f ? float_max(corner, c->dark) : corner;
            under = by && fabsf(at.z) < 0.05f ? float_max(under, c->dark) : under;
            behind = by && at.z > 0.6f && at.z < 2 ? float_max(behind, c->shadow) : behind;
            before = at.z < -0.6f ? float_max(before, c->shadow) : before;
        }
    }
    zox_tst_check(open < 0.01f && corner > 0.1f && corner < 0.6f && under > 0.8f, "open ground is [%f] dark, by a wall [%f], under it [%f]", open, corner, under);
    zox_tst_check(behind == 1 && before == 0, "[%f] of the sun is lost north of a wall, [%f] south of it", behind, before);
    builder_geometry_free(&g);
}
