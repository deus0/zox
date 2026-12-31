// tst: liquid_mesh2, a chunk's liquid as quads (fun/liquid.c)
//  - a pool in a bowl of rock: its water covered once, how deep it is right from its top down, a step in its floor drawn apart
//  - its lips lie in the rock beside and under it, none where it's open or past the world
//  - a chunk under another goes on as deep as it was there
//  - drawn while its animated texture changes
//  - run: bash bsh/tst.sh liquid_mesh2
enum { liquid_tst_rock = 1, liquid_tst_water };

// an animated texture is dirty at each of its frames: a liquid's still drawn then, a tilemap waits (sys/render.c)
static void liquid_tst_texture(ecs* world) {
    const entity texture = zox_new(), material = zox_new();
    zox_setv(texture, TextureGPULink, 5);
    zox_link(world, material, MeshTextureLink, texture);
    zox_tst_check(material2_texture(world, material, 1) == 5 && material2_texture(world, material, 0) == 5, "an uploaded texture isn't drawn");
    zox_add(texture, TextureDirty);
    zox_tst_check(material2_texture(world, material, 1) == 5, "a liquid isn't drawn as its texture changes");
    zox_tst_check(!material2_texture(world, material, 0), "a tilemap is drawn before its pixels are up");
    zox_setv(texture, TextureGPULink, 0);       // never made, nothing to free
    zox_delete(material);
    zox_delete(texture);
}

static void liquid_tst_check(ecs* world) {
    liquid_tst_texture(world);
    byte tiles[chunk2_length * chunk2_length] = { 0 };
    for (int y = 0; y < 12; y++) {
        for (int x = 0; x < chunk2_length; x++) {       // 10 wide, 4 deep, half of it 6
            const byte bowl = x >= 8 && x < 18 && y >= (x < 13 ? 7 : 5);
            tiles[x + y * chunk2_length] = !bowl ? liquid_tst_rock : y < 11 ? liquid_tst_water : 0;
        }
    }
    TileNode root, above;
    create_TileNode(&root);
    create_TileNode(&above);
    from_array_TileNode(&root, chunk2_depth, tiles);
    const TileNode* around[9] = { [4] = &root };
    MeshVertices2D vertices = { 0 };
    MeshUVs uvs = { 0 };
    MeshIndicies indices = { 0 };
    build_liquid_mesh2(around, liquid_tst_water, &vertices, &uvs, &indices);
    int covered[chunk2_length * chunk2_length] = { 0 }, water = 0, lips = 0, wrong = 0, astray = 0;
    for (int i = 0; i < vertices.length; i += 4) {
        const float2 from = vertices.value[i], to = vertices.value[i + 2];
        for (int j = 0; j < 4; j++) {
            wrong += uvs.value[i + j].y != 11 - vertices.value[i + j].y;
        }
        if (uvs.value[i].x) {
            lips++;
            const int2 middle = { (int) floorf((from.x + to.x) / 2), (int) floorf((from.y + to.y) / 2) };
            astray += tiles[middle.x + middle.y * chunk2_length] != liquid_tst_rock;
            continue;
        }
        water++;
        for (int y = from.y; y < to.y; y++) {
            for (int x = from.x; x < to.x; x++) {
                covered[x + y * chunk2_length]++;
            }
        }
    }
    for (int i = 0; i < chunk2_length * chunk2_length; i++) {
        zox_tst_check(covered[i] == (tiles[i] == liquid_tst_water), "tile [%i,%i] is covered [%i] times", i % chunk2_length, i / chunk2_length, covered[i]);
    }
    zox_tst_check(water == 2, "a pool with a step in it is [%i] quads", water);
    zox_tst_check(lips == 13, "it has [%i] lips, not its floor's 10, its sides' and its step's", lips);
    zox_tst_check(!wrong && !astray, "[%i] corners are wrongly deep, [%i] lips aren't in rock", wrong, astray);
    // full, under a chunk with 3 tiles of it over its floor
    memset(tiles, liquid_tst_water, sizeof(tiles));
    from_array_TileNode(&root, chunk2_depth, tiles);
    memset(tiles + 3 * chunk2_length, 0, sizeof(tiles) - 3 * chunk2_length);
    from_array_TileNode(&above, chunk2_depth, tiles);
    around[7] = &above;
    build_liquid_mesh2(around, liquid_tst_water, &vertices, &uvs, &indices);
    zox_tst_check(vertices.length == 4 && uvs.value[2].y == 3 && uvs.value[0].y == 3 + chunk2_length, "under another chunk's it starts [%f] deep",
        uvs.length ? uvs.value[2].y : -1);
    memset(tiles, liquid_tst_rock, sizeof(tiles));
    from_array_TileNode(&root, chunk2_depth, tiles);
    build_liquid_mesh2(around, liquid_tst_water, &vertices, &uvs, &indices);
    zox_tst_check(!vertices.length && !indices.length, "rock has water");
    collapse_TileNode(&root);
    collapse_TileNode(&above);
    dispose_MeshVertices2D(&vertices);
    dispose_MeshUVs(&uvs);
    dispose_MeshIndicies(&indices);
}
