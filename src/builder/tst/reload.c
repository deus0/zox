#include <utime.h>
// tst: builder_reload, a build's file saved while the build's there
//  - it's made again as the file is now; so is one with values of its own, and one that has the file in it
//  - a wrong file is said, and what was there stays; right again, it's made again
//  - run: bash bsh/tst.sh builder_reload --module builder
static entity builder_reload_builds[3];
static int builder_reload_stage, builder_reload_waits;

static byte builder_reload_write(const char* text) {
    const char* path = zox_tst_path("reload_part.graph");
    FILE* file = fopen(path, "w");
    if (!file) {
        return 0;
    }
    fputs(text, file);
    fclose(file);
    // a file's time is in seconds: each of these a later one
    const time_t later = time(NULL) + 10 * (builder_reload_stage + 1);
    const struct utimbuf times = { later, later };
    return !utime(path, &times);
}

// how wide each is, 0 while it isn't there
static float builder_reload_wide(ecs* world, entity build) {
    entity pieces[4], sections[4];
    float wide = 0;
    const int count = zox_has(build, BuilderDone) ? zox_get_children_by_id(world, build, pieces, 4, zox_id(BuilderPiece)) : 0;
    for (int i = 0; i < count; i++) {
        const int drawn = zox_get_children_by_id(world, pieces[i], sections, 4, zox_id(BuilderSection));
        for (int j = 0; j < drawn; j++) {
            const MeshVertices* vertices = zox_get(sections[j], MeshVertices);
            for (int k = 0; k < vertices->length; k++) {
                wide = float_max(wide, vertices->value[k].x * 2);
            }
        }
    }
    return wide;
}

static byte builder_reload_are(ecs* world, float a, float b, float c) {
    return fabsf(builder_reload_wide(world, builder_reload_builds[0]) - a) < 0.001f && fabsf(builder_reload_wide(world, builder_reload_builds[1]) - b) < 0.001f &&
        fabsf(builder_reload_wide(world, builder_reload_builds[2]) - c) < 0.001f;
}

static byte builder_reload_ready(ecs* world) {
    static const char part[] = "build reload_part\nvalue wide=%i\nbox b size=$wide%s,1,1\ngenerate mesh m of=b\nspawn mesh of=m\n";
    char text[256];
    switch (builder_reload_stage) {
        case 0:
            snprintf(text, sizeof(text), part, 1, "");
            zox_tst_check(builder_reload_write(text) && load_nodegraph(world, 0, zox_tst_path("reload_part.graph")), "the part isn't read");
            zox_tst_check(builder_tst_file(world, "reload_whole.graph", "build reload_whole\ngraph file=reload_part wide=5\n"), "the whole isn't read");
            const char* names[] = { "reload_part", "reload_part wide=3", "reload_whole" };
            for (int i = 0; i < 3; i++) {
                builder_reload_builds[i] = spawn_build(world, 0, names[i], float3_zero, quaternion_identity);
            }
            break;
        case 1:
            zox_tst_waiting = "builds of a file";
            if (!builder_reload_are(world, 1, 3, 5)) {
                return 0;
            }
            snprintf(text, sizeof(text), part, 2, "*2");
            builder_reload_write(text);
            break;
        case 2:
            zox_tst_waiting = "them made again";
            if (!builder_reload_are(world, 4, 6, 10)) {
                return 0;
            }
            builder_reload_write("build reload_part\nbox b size=1,1,1\nspawn mesh of=nothing\n");
            break;
        case 3:
            zox_tst_check(builder_reload_are(world, 4, 6, 10), "a wrong file changed what was there");
            if (builder_reload_waits++ < 40) {
                return 0;
            }
            snprintf(text, sizeof(text), part, 7, "");
            builder_reload_write(text);
            break;
        default:
            zox_tst_waiting = "them made of the file put right";
            return builder_reload_are(world, 7, 3, 5);
    }
    builder_reload_stage++;
    return 0;
}

static void builder_reload_check(ecs* world) {
    for (int i = 0; i < 3; i++) {
        zox_delete(builder_reload_builds[i]);
    }
}
