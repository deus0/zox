// tst: builder_seeds, a thing's own seed (nodes/io/seeds.c) and the colours of its theme
//  - with no seed it's as it was designed; with one, in its range and in its steps, the same each time, and given by who builds it it's that
//  - a roll more changes no other; a file in it has its seed; a seed of a line is another for each
//  - a role's colour is its theme's, another's in another theme and by another seed, and what was designed with no theme; written back, it says so
//  - a texture for a purpose is one of those for it, the same for all of a theme and each had by some theme, and as designed with no theme or for what none is for
//  - run: bash bsh/tst.sh builder_seeds --module builder
#define builder_tst_textured "material look texture=skin\nbox b\napply material of=b material=look\ngenerate mesh m of=b\nspawn mesh of=m\n"
#define builder_tst_rolled "box b size=$wide,$high,$deep\ngenerate mesh m of=b\nspawn mesh of=m\n"

typedef struct {
    float3 size;
    color fill;
} builder_tst_seeded;

static builder_tst_seeded builder_tst_seed(ecs* world, const char* file, const char* words, entity owner) {
    builder_tst_seeded is = { 0 };
    const entity graph = load_nodegraph_given(world, builder_graph_find(world, file), words, "tst_seeded");
    if (!graph) {
        return is;
    }
    const char* missing = "";
    for (int i = 0; i < 3; i++) {
        builder_graph_ready(world, graph, &missing);
    }
    const entity build = zox_new();
    if (owner) {
        zox_set_parent(world, build, owner);
    }
    spawn_builder_graph_pieces(world, build, graph, float3_zero, quaternion_identity, 0, find_color_theme_over(world, build));
    float3 low, high;
    if (builder_drawn_bounds(world, build, &low, &high)) {
        is.size = float3_sub(high, low);
        is.fill = zox_get(zox_get_child_by_id(world, zox_get_child_by_id(world, build, zox_id(BuilderPiece)), zox_id(BuilderSection)), MeshColors)->value[0];
    }
    zox_delete(build);
    zox_delete(graph);
    return is;
}

static byte builder_tst_same(const builder_tst_seeded* a, const builder_tst_seeded* b) {
    return float3_distance(a->size, b->size) < 0.0001f && !memcmp(&a->fill, &b->fill, sizeof(color));
}

static void builder_seeds_rolls(ecs* world) {
    const builder_tst_seeded none = builder_tst_seed(world, "tst_roll", "seed=0", 0), given = builder_tst_seed(world, "tst_roll", "seed=4 wide=2.5", 0);
    zox_tst_check(fabsf(none.size.x - 2) < 0.001f && fabsf(none.size.y - 4) < 0.001f && fabsf(none.size.z - 1) < 0.001f, "with no seed it's [%f %f %f]", none.size.x, none.size.y, none.size.z);
    zox_tst_check(fabsf(given.size.x - 2.5f) < 0.001f, "given 2.5 it's [%f] wide", given.size.x);
    float3 sizes[12];
    int others = 0, out = 0, unlike = 0, moved = 0, inner = 0, strewn = 0, steps = 0;
    for (int i = 0; i < 12; i++) {
        char words[32], next[32];
        snprintf(words, sizeof(words), "seed=%i", i + 1);
        snprintf(next, sizeof(next), "seed=%i", i + 2);
        const builder_tst_seeded is = builder_tst_seed(world, "tst_roll", words, 0), again = builder_tst_seed(world, "tst_roll", words, 0), other = builder_tst_seed(world, "tst_roll", next, 0),
            in = builder_tst_seed(world, "tst_roll_in", words, 0), a = builder_tst_seed(world, "tst_strewn", words, 0), b = builder_tst_seed(world, "tst_strewn", next, 0);
        others += !builder_tst_same(&is, &other);
        unlike += !builder_tst_same(&is, &again);
        out += is.size.x < 1 || is.size.x > 3 || is.size.y < 2.999f || is.size.y > 6.001f || fabsf(is.size.y - roundf(is.size.y)) > 0.001f;
        inner += !builder_tst_same(&is, &in);
        strewn += fabsf(a.size.x - b.size.x) > 0.001f;
        steps |= 1 << (int) roundf(is.size.y);
        sizes[i] = is.size;
    }
    builder_tst_rewrite("tst_roll.graph", "build tst_roll\nroll first=1,0,9\nroll wide=2,1,3 high=4,3,6,1 deep=1,0.5,2\n" builder_tst_rolled);
    for (int i = 0; i < 12; i++) {
        char words[32];
        snprintf(words, sizeof(words), "seed=%i", i + 1);
        moved += float3_distance(builder_tst_seed(world, "tst_roll", words, 0).size, sizes[i]) > 0.0001f;
    }
    zox_tst_check(!unlike && others >= 11, "[%i] seeds aren't the same twice, [%i] of 12 are another than the next", unlike, others);
    zox_tst_check(!out && __builtin_popcount(steps) >= 3, "[%i] are out of their range or steps, steps [%x]", out, steps);
    zox_tst_check(!moved && !inner && strewn >= 11, "a roll more moves [%i] others, [%i] files in another aren't of its seed, [%i] of 12 are strewn another way", moved, inner, strewn);
    const char* const wrongs[] = { "build a\nroll b=1,2\nbox c\n", "build a\nroll b=1,3,2\nbox c\n", "build a\nroll b=1,2,3,0\nbox c\n", "build a\nroll b=\nbox c\n" };
    for (size_t i = 0; i < sizeof(wrongs) / sizeof(*wrongs); i++) {
        int wrong = 0;
        const entity graph = builder_tst_load(world, wrongs[i], &wrong);
        zox_tst_check(!graph && wrong == 2, "roll [%i] isn't refused at line 2 but [%i]", (int) i, wrong);
    }
}

static void builder_seeds_colors(ecs* world) {
    const entity owners[2] = { zox_new(), zox_new() };
    spawn_color_theme(world, owners[0], 3);
    spawn_color_theme(world, owners[1], 4);
    const builder_tst_seeded plain = builder_tst_seed(world, "tst_role", "seed=2", 0);
    zox_tst_check(abs(plain.fill.r - 200) < 2 && abs(plain.fill.b - 60) < 2, "with no theme it's [%i %i %i]", plain.fill.r, plain.fill.g, plain.fill.b);
    int apart = 0, seeds = 0;
    for (int seed = 1; seed <= 8; seed++) {
        char words[32];
        snprintf(words, sizeof(words), "seed=%i", seed);
        const color a = builder_tst_seed(world, "tst_role", words, owners[0]).fill, b = builder_tst_seed(world, "tst_role", words, owners[1]).fill;
        snprintf(words, sizeof(words), "seed=%i", seed + 1);
        const color next = builder_tst_seed(world, "tst_role", words, owners[0]).fill;
        apart += memcmp(&a, &b, sizeof(color)) != 0;
        seeds += memcmp(&a, &next, sizeof(color)) != 0;
    }
    zox_tst_check(apart == 8 && seeds == 8, "of 8 seeds [%i] are another in another theme, [%i] another than the next", apart, seeds);
    char written[512] = "";
    const char* path = zox_tst_path("written.graph");
    zox_tst_check(save_nodegraph_lines(world, builder_graph_find(world, "tst_role"), zox_id(BuilderGraph), "tst_role", path), "it isn't written");
    FILE* file = fopen(path, "r");
    if (file) {
        written[fread(written, 1, sizeof(written) - 1, file)] = 0;
        fclose(file);
    }
    zox_tst_check(strstr(written, "material look color=primary:200,120,60\n") != NULL, "it's written as [%s]", written);
    zox_delete(owners[0]);
    zox_delete(owners[1]);
}

// the texture graph a build of file is drawn by, of a theme of its own seed, 0 none
static entity builder_tst_skin(ecs* world, const char* file, lint seed) {
    const entity graph = builder_graph_find(world, file), owner = zox_new(), build = zox_new();
    const char* missing = "";
    for (int i = 0; i < 3; i++) {
        builder_graph_ready(world, graph, &missing);
    }
    if (seed) {
        spawn_color_theme(world, owner, seed);
    }
    zox_set_parent(world, build, owner);
    spawn_builder_graph_pieces(world, build, graph, float3_zero, quaternion_identity, 0, find_color_theme_over(world, build));
    const entity section = zox_get_child_by_id(world, zox_get_child_by_id(world, build, zox_id(BuilderPiece)), zox_id(BuilderSection));
    const entity skin = zox_get_parent(world, zox_get_link(world, section, TextureLink));
    zox_delete(owner);
    return skin;
}

static void builder_seeds_textures(ecs* world) {
    const char* const names[] = { "tst_skin_a", "tst_skin_b", "tst_skin_c" };
    int had[3] = { 0 }, out = 0, unlike = 0;
    for (lint seed = 1; seed <= 24; seed++) {
        const entity is = builder_tst_skin(world, "tst_skinned", seed);
        unlike += is != builder_tst_skin(world, "tst_skinned", seed);
        byte found = 0;
        for (int i = 0; i < 3; i++) {
            const byte one = is == find_texture_graph(world, names[i]);
            had[i] += one;
            found |= one;
        }
        out += !found;
    }
    zox_tst_check(!out && !unlike && had[0] && had[1] && !had[2], "of 24 themes [%i] [%i] have each for it, [%i] one that isn't, [%i] another, [%i] not the same twice", had[0], had[1], had[2], out, unlike);
    const entity designed = find_texture_graph(world, "tst_skin_a");
    zox_tst_check(builder_tst_skin(world, "tst_skinned", 0) == designed, "with no theme it isn't as designed");
    zox_tst_check(builder_tst_skin(world, "tst_skinned_none", 3) == designed, "for what no texture is it isn't as designed");
    zox_tst_check(builder_tst_skin(world, "tst_skinned_plain", 3) == designed && builder_tst_skin(world, "tst_skinned_plain", 5) == designed, "with no purpose it isn't as designed");
}

static void builder_seeds_check(ecs* world) {
    const byte read = builder_tst_file(world, "tst_roll.graph", "build tst_roll\nroll wide=2,1,3 high=4,3,6,1 deep=1,0.5,2\n" builder_tst_rolled) &&
        builder_tst_file(world, "tst_roll_in.graph", "build tst_roll_in\ngraph file=tst_roll\n") &&
        builder_tst_file(world, "tst_strewn.graph", "build tst_strewn\nbox b size=1,1,1\nrepeat of=b count=4 at=3,0,0\njitter of=b move=1,0,0\ngenerate mesh m of=b\nspawn mesh of=m\n") &&
        builder_tst_file(world, "tst_role.graph", "build tst_role\nmaterial look color=primary:200,120,60\nbox b\napply material of=b material=look\ngenerate mesh m of=b\nspawn mesh of=m\n") &&
        builder_tst_file(world, "tst_skin_a.graph", "texture tst_skin_a size=16 tile=1 for=tst_shell\nfill color=200,0,0\n") &&
        builder_tst_file(world, "tst_skin_b.graph", "texture tst_skin_b size=16 tile=1 for=tst_shell\nfill color=0,200,0\n") &&
        builder_tst_file(world, "tst_skin_c.graph", "texture tst_skin_c size=16 tile=1 for=tst_other\nfill color=0,0,200\n") &&
        builder_tst_file(world, "tst_skinned.graph", "build tst_skinned\ntexture skin from=tst_shell:tst_skin_a\n" builder_tst_textured) &&
        builder_tst_file(world, "tst_skinned_none.graph", "build tst_skinned_none\ntexture skin from=nothing:tst_skin_a\n" builder_tst_textured) &&
        builder_tst_file(world, "tst_skinned_plain.graph", "build tst_skinned_plain\ntexture skin from=tst_skin_a\n" builder_tst_textured);
    zox_tst_check(read, "a file isn't read");
    builder_seeds_rolls(world);
    builder_seeds_colors(world);
    builder_seeds_textures(world);
}
