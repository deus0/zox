// the island's forest, by its seed: thick groves with a few trees between them, firs up high, broad and tall ones lower down
//  - none on the sand, in the sea, on steep ground, on the snow, or right by the start
#define zeland_tree_apart 3.0f          // metres: a place is tried each so far
#define zeland_tree_thinnest 14         // percent of the places grown, between the groves and in them
#define zeland_tree_thickest 80
#define zeland_tree_clear 5.0f          // metres round the start

static void zeland_trees_scatter(ecs* world, entity terrain, lint seed, float3 start) {
    collider_heights3 ground;
    if (!poly_ground(world, terrain, &ground)) {
        return;
    }
    const uint forest = (uint) seed_of(seed, "forest", 0);
    uint state = seed_stream(forest, 0);
    int count = 0;
    const float3 origin = zox_getv(terrain, Position3D);
    for (float x = 0; x < ground.size.x; x += zeland_tree_apart) {
        for (float z = 0; z < ground.size.y; z += zeland_tree_apart) {
            const float2 at = { x + zeland_tree_apart * 0.8f * seed_next_range(&state, 0, 101) / 100.0f,
                z + zeland_tree_apart * 0.8f * seed_next_range(&state, 0, 101) / 100.0f };
            const uint shape = seed_next(&state);
            const int chance = seed_next_range(&state, 0, 100), size = seed_next_range(&state, 0, 101), pick = seed_next_range(&state, 0, 100);
            if (at.x >= ground.size.x || at.y >= ground.size.y) {
                continue;
            }
            const float height = collider_height_at(ground.heights, ground.cells, ground.size, at.x, at.y);
            const float3 normal = collider_height_normal(ground.heights, ground.cells, ground.size, at.x, at.y);
            const float thick = clampf(((float) perlin_octaves(at.x, at.y, 0.03f, forest, 2) - 0.38f) / 0.2f, 0, 1);
            const float3 place = { origin.x + at.x, origin.y + height, origin.z + at.y };
            const float2 off = { place.x - start.x, place.z - start.z };
            if (chance >= float_lerp(zeland_tree_thinnest, zeland_tree_thickest, thick) || normal.y < 0.75f || height < poly_terrain_sea + 1 ||
                height > poly_terrain_height * 0.75f || off.x * off.x + off.y * off.y < zeland_tree_clear * zeland_tree_clear) {
                continue;
            }
            // the higher up, the more firs
            const byte kind = pick < 30 + 80 * height / poly_terrain_height ? tree_fir : (pick % 3 ? tree_broad : tree_tall);
            const float tall = (kind == tree_broad ? 2.6f : 3.4f) * (0.7f + 0.8f * size / 100.0f);
            const tree_form form = tree_form_new(kind, tall);
            // its foot down in the slope, so none of it's off the ground
            const float down = form.trunk * sqrtf(1 - normal.y * normal.y) / normal.y + 0.02f;
            const entity e = spawn_tree_mesh(world, terrain, float3_sub(place, (float3) { 0, down, 0 }), shape, form);
            zox_add(e, DisableParentTransform);     // its own place, not its island's
            count++;
        }
    }
    zox_logv("[zeland] [%i] trees", count);
}
