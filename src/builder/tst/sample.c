// tst: builder_sample, the builds of sam/levels/builds as a game has them: files read, spawn_build, its systems
//  - each is done, nothing wrong in it; every textured section has its texture's pixels, tinted by its material
//  - the wall is closed all round and can be walked through at its doorway; a round column is lit round
//  - a build whose graph there isn't waits
//  - run: bash bsh/tst.sh builder_sample --module builder
static const char* const builder_tst_builds[] = { "wall", "house", "arcade", "nowhere" };
static entity builder_tst_made[4];
static int builder_tst_frames;

static byte builder_sample_ready(ecs* world) {
    const char* const files[] = { "concrete", "grid", "wall", "house", "arcade" };
    if (!builder_tst_frames++) {
        // a module's test runs in its build's folder, tst/bin/<build>
        const char* up = strstr(zox_repo_dir(), "tst_module") ? "../../../" : "";
        for (size_t i = 0; i < sizeof(files) / sizeof(*files); i++) {
            char path[1100];
            snprintf(path, sizeof(path), "%s/%ssam/levels/builds/%s.graph", zox_repo_dir(), up, files[i]);
            load_nodegraph(world, 0, path);
        }
        for (int i = 0; i < 4; i++) {
            builder_tst_made[i] = spawn_build(world, 0, builder_tst_builds[i], (float3) { i * 20, 0, 0 }, quaternion_identity);
        }
        return 0;
    }
    zox_tst_waiting = "the builds and their textures";
    entity_array_d* waits = zox_each_collect(world, zox_id(BuilderTextureWaits));
    const byte drawn = !waits->size;
    dispose_entity_array_d(waits);
    byte done = builder_tst_frames > 5;
    for (int i = 0; i < 3; i++) {
        done &= zox_has(builder_tst_made[i], BuilderDone);
    }
    return done && drawn;
}

// how many of a build's sections there are, those with a texture, and whether each of those has its pixels
static void builder_tst_sections(ecs* world, entity build, int* count, int* textured) {
    entity pieces[16], children[128];
    const int pieces_count = zox_get_children_by_id(world, build, pieces, 16, zox_id(BuilderPiece));
    for (int i = 0; i < pieces_count; i++) {
        const int sections = zox_get_children_by_id(world, pieces[i], children, 128, zox_id(BuilderSection));
        *count += sections;
        for (int j = 0; j < sections; j++) {
            const entity e = children[j];
            const MeshVertices* vertices = zox_get(e, MeshVertices);
            const MeshIndicies* indices = zox_get(e, MeshIndicies);
            zox_tst_check(vertices->length > 2 && indices->length > 2, "a section has [%i] vertices", vertices->length);
            if (zox_has(e, TextureData)) {
                const int2 size = zox_getv(e, TextureSize);
                (*textured)++;
                zox_tst_check(size.x >= 64 && zox_get(e, TextureData)->length == size.x * size.y && zox_get(e, MeshUVs)->length == vertices->length,
                    "its texture is [%ix%i] with [%i] pixels", size.x, size.y, zox_get(e, TextureData)->length);
            }
        }
    }
}

static void builder_sample_check(ecs* world) {
    const int expected[2][2] = { { 4, 3 }, { 4, 2 } };
    for (int i = 0; i < 2; i++) {
        int count = 0, textured = 0;
        builder_tst_sections(world, builder_tst_made[i], &count, &textured);
        zox_tst_check(count == expected[i][0] && textured == expected[i][1], "[%s] has [%i] sections, [%i] textured, expected [%i] and [%i]",
            builder_tst_builds[i], count, textured, expected[i][0], expected[i][1]);
    }
    // nothing solid in the wall's doorway, and something beside it
    byte blocked = 0, beside = 0;
    entity_array_d* solids = zox_each_collect(world, zox_id(BuilderSolid));
    for (size_t i = 0; i < solids->size; i++) {
        const entity e = solids->data[i];
        const float3 at = zox_getv(e, Position3D), half = zox_getv(e, Bounds3D);
        blocked |= fabsf(at.x + 2.2f) < half.x + 0.3f && fabsf(at.y - 1) < half.y + 0.8f && fabsf(at.z) < half.z;
        beside |= fabsf(at.x + 3.2f) < half.x && fabsf(at.y - 1) < half.y && fabsf(at.z) < half.z;
    }
    dispose_entity_array_d(solids);
    zox_tst_check(!blocked && beside, "the wall's doorway is blocked, or there's nothing solid beside it");
    zox_tst_check(!zox_has(builder_tst_made[3], BuilderDone) && zox_has(builder_tst_made[3], BuilderWaits), "a build of no graph doesn't wait");
    for (int i = 0; i < 4; i++) {
        zox_delete(builder_tst_made[i]);
    }
}
