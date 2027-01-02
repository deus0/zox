// --model-picture <request>: models drawn straight from their voxels at any depth, nothing on the gpu, then quits (bsh/tools/view_model.sh)
//  - a silhouette: flat black from each angle in a row, at one scale, a line at the floor and one each head's height, another's outline over it
//  - or lit: a key light, a fill and the sky, a shadow on the floor of a backdrop of two colours, a picture each angle or a turn's frames
//  - the request's a file, a line a setting ("depth 7"), and "figure <graph file>" for each
#define model_picture_angles 16
#define model_picture_figures 32
#define model_picture_spots 32
#define model_picture_fov 20.0f

enum { model_picture_silhouette, model_picture_plain, model_picture_grey, model_picture_groups, model_picture_over, model_picture_looks };
// lit by: all of the studio's light, or as the game does (one brightness, its corners darker), then that with a part of the studio's each more
enum { model_light_studio, model_light_game, model_light_slopes, model_light_sky, model_lights };

typedef struct {
    char name[32];
    float at, tall, angle;          // the height it looks at and how high its view is, of the model's height, and from where, degrees
} PictureSpot;

typedef struct {
    char out[512];
    char frames[512];               // lit frames go here one after the other, raw (a pipe): else a png each
    char figures[model_picture_figures][512];
    byte count, over;               // over: the first figure is only an outline, on the others
    byte depth, look;
    int seed;
    color color;                    // a block's, where its graph names none
    int2 size;                      // of a view
    float angles[model_picture_angles];
    byte angles_count;
    int first, last, turn;          // a turn's frames, of how many
    float3 top, bottom;             // the backdrop's colours, 0 to 1
    float3 look_at;                 // lit: the height it looks at, how high a view is, both of the cube, and how far down it looks, degrees; no height is all of it
    byte colored;                   // a colour was asked for: a mesh is that one, else grey
    byte shapes;                    // over: silhouettes on each other
    byte quality;                   // over: how clean each one's form is
    byte smooth;                    // lit: its surface goes through its voxels as marching cubes would, not round each
    byte light;                     // lit: model_light_studio..
    byte2 part;                     // of a body: this part of it alone (ModelPart), 0 all of it
    PictureSpot spots[model_picture_spots];     // over: measured there, not all of it
    byte spots_count;
    float lines;                    // lit: a thin line behind it each so much of its cube up from the floor, 0 none
    // how far it is
    byte index, stage;
    int waited;
    double began;
    entity graph, model;
    byte* outline;                  // the over figure's views, one after the other
} ModelPicture;
zoxc_custom(ModelPicture);

typedef struct {
    int side;
    byte* grid;                     // x, y, z
    int3* places;                   // its voxels seen
    int count;
} PictureVoxels;

static inline byte picture_voxel(const PictureVoxels* v, int x, int y, int z) {
    return x < 0 || y < 0 || z < 0 || x >= v->side || y >= v->side || z >= v->side ? 0 : v->grid[((size_t) x * v->side + y) * v->side + z];
}

// its voxels with a side open, a slice of it (an x) at a time; room: how many places there's memory for
static void picture_voxels_seen_slice(PictureVoxels* v, int x, int* room) {
    for (int y = 0; y < v->side; y++) for (int z = 0; z < v->side; z++) {
        if (!picture_voxel(v, x, y, z) || (picture_voxel(v, x - 1, y, z) && picture_voxel(v, x + 1, y, z) && picture_voxel(v, x, y - 1, z) &&
            picture_voxel(v, x, y + 1, z) && picture_voxel(v, x, y, z - 1) && picture_voxel(v, x, y, z + 1)))
        {
            continue;
        }
        if (v->count == *room) {
            *room = int_max(4096, *room * 2);
            v->places = realloc(v->places, *room * sizeof(int3));
        }
        v->places[v->count++] = (int3) { x, y, z };
    }
}

static void picture_voxels_seen(PictureVoxels* v) {
    int room = 0;
    for (int x = 0; x < v->side; x++) {
        picture_voxels_seen_slice(v, x, &room);
    }
}

static PictureVoxels create_picture_voxels(const VoxelNode* voxels, byte depth) {
    PictureVoxels v = { .side = octree_size(depth) };
    v.grid = malloc((size_t) v.side * v.side * v.side);
    octree_fill_grid(*voxels, 0, depth, int3_zero, int3_zero, v.grid, v.side, 0);
    picture_voxels_seen(&v);
    return v;
}

static void dispose_picture_voxels(PictureVoxels* v) {
    free(v->grid);
    free(v->places);
}

// moved so what's in it stands in the middle of the cube: a file's is from a corner
static void picture_voxels_middle(PictureVoxels* v) {
    int3 low = int3_single(v->side), high = int3_zero;
    for (int i = 0; i < v->count; i++) {
        low = (int3) { int_min(low.x, v->places[i].x), int_min(low.y, v->places[i].y), int_min(low.z, v->places[i].z) };
        high = (int3) { int_max(high.x, v->places[i].x), int_max(high.y, v->places[i].y), int_max(high.z, v->places[i].z) };
    }
    const int3 by = { (v->side - 1 - low.x - high.x) / 2, -low.y, (v->side - 1 - low.z - high.z) / 2 };
    byte* grid = calloc((size_t) v->side * v->side * v->side, 1);
    for (int x = low.x; x <= high.x; x++) for (int y = low.y; y <= high.y; y++) for (int z = low.z; z <= high.z; z++) {
        grid[((size_t) (x + by.x) * v->side + y + by.y) * v->side + z + by.z] = picture_voxel(v, x, y, z);
    }
    for (int i = 0; i < v->count; i++) {
        v->places[i] = int3_add(v->places[i], by);
    }
    free(v->grid);
    v->grid = grid;
}

// where to look from to see all of it, any way it's turned
static float3 picture_whole(const PictureVoxels* v, int2 size, float down) {
    float low = v->side, high = 0, wide = 0;
    for (int i = 0; i < v->count; i++) {
        const float x = v->places[i].x + 0.5f - v->side * 0.5f, z = v->places[i].z + 0.5f - v->side * 0.5f;
        low = fminf(low, v->places[i].y);
        high = fmaxf(high, v->places[i].y + 1);
        wide = fmaxf(wide, x * x + z * z);
    }
    return (float3) { (low + high) * 0.5f / v->side, fmaxf(high - low, 2 * sqrtf(wide) * size.y / size.x) * 1.3f / v->side, down };
}

// a view's pixels black, 1 each
static void picture_mask(const PictureVoxels* v, float angle, int2 size, byte* mask) {
    const float a = angle * degreesToRadians, unit = (float) size.y / v->side, half = unit * 0.71f, middle = v->side * 0.5f;
    memset(mask, 0, (size_t) size.x * size.y);
    for (int i = 0; i < v->count; i++) {
        const float x = v->places[i].x + 0.5f - middle, z = v->places[i].z + 0.5f - middle;
        const float across = size.x * 0.5f + (x * cosf(a) + z * sinf(a)) * unit, up = size.y - (v->places[i].y + 1) * unit;
        for (int py = int_max(0, floorf(up)); py < int_min(size.y, ceilf(up + unit)); py++) {
            for (int px = int_max(0, roundf(across - half)); px < int_min(size.x, roundf(across + half)); px++) {
                mask[py * size.x + px] = 1;
            }
        }
    }
}

static void picture_silhouette(ecs* world, ModelPicture* p, const PictureVoxels* v, const char* path) {
    const int2 size = p->size;
    const int width = size.x * p->angles_count, floor_height = size.y / 40;
    const size_t pixels = (size_t) size.x * size.y;
    byte* mask = malloc(pixels);
    const byte is_over = p->over && !p->index;
    if (is_over) {
        p->outline = malloc(pixels * p->angles_count);
    }
    byte* rgb = malloc((size_t) width * (size.y + floor_height) * 3);
    memset(rgb, 236, (size_t) width * (size.y + floor_height) * 3);
    for (float up = p->lines * size.y; p->lines > 0 && up < size.y; up += p->lines * size.y) {
        memset(&rgb[(size_t) (size.y - (int) up) * width * 3], 208, width * 3);
    }
    memset(&rgb[(size_t) size.y * width * 3], 120, width * 3 * 2);
    for (byte i = 0; i < p->angles_count; i++) {
        picture_mask(v, p->angles[i], size, mask);
        if (is_over) {
            memcpy(p->outline + pixels * i, mask, pixels);
            continue;
        }
        const byte* over = p->outline ? p->outline + pixels * i : NULL;
        for (int y = 0; y < size.y; y++) for (int x = 0; x < size.x; x++) {
            byte* to = &rgb[((size_t) y * width + i * size.x + x) * 3];
            const int at = y * size.x + x;
            if (mask[at]) {
                memset(to, 18, 3);
            }
            if (over && over[at] && x > 1 && y > 1 && x < size.x - 2 && y < size.y - 2 && !(over[at - 2] && over[at + 2] && over[at - size.x * 2] && over[at + size.x * 2])) {
                memcpy(to, (byte[]) { 255, 96, 40 }, 3);
            }
        }
    }
    if (!is_over && !zox_save_png(path, rgb, width, size.y + floor_height)) {
        zox_loge("[picture] couldn't write [%s]", path);
    }
    free(rgb);
    free(mask);
}

#include "picture_smooth.c"
#include "picture_lit.c"
#include "picture_over.c"

static inline byte picture_is_mesh(const char* file) {
    return strlen(file) > 7 && !strcmp(file + strlen(file) - 7, ".voxels");
}

static void model_picture_draw(ecs* world, ModelPicture* p, const char* name) {
    char path[1200];
    const byte mesh = picture_is_mesh(p->figures[p->index]);
    PictureVoxels v = mesh ? read_picture_voxels(p->figures[p->index], p->colored ? NULL : zox_getm(p->model, ColorRGBs)) : create_picture_voxels(zox_get(p->model, VoxelNode), zox_getv(p->model, NodeDepth));
    if (mesh) {
        picture_voxels_seen(&v);
        for (size_t i = 0; p->colored && i < (size_t) v.side * v.side * v.side; i++) {
            v.grid[i] = v.grid[i] != 0;         // the first colour of its model
        }
    }
    if (zox_has(p->graph, VoxFile)) {
        picture_voxels_middle(&v);
    }
    const float3 look_at = p->look_at;
    if (p->look_at.y <= 0) {
        p->look_at = picture_whole(&v, p->size, look_at.z);
    }
    if (!v.count) {
        zox_loge("[picture] [%s] is empty", name);
    } else if (p->look == model_picture_silhouette) {
        snprintf(path, sizeof(path), "%s/%02i_%s.png", p->out, p->index, name);
        picture_silhouette(world, p, &v, path);
    } else if (p->look == model_picture_over) {
        picture_over(world, p, &v, name);
    } else {
        picture_lit(world, p, &v, name);
    }
    p->look_at = look_at;
    dispose_picture_voxels(&v);
}

// a figure: its graph read, its model run, drawn; past the last it quits
static void model_picture_step(ecs* world, ModelPicture* p) {
    if (p->index == p->count) {
        free(p->outline);
        p->outline = NULL;
        zox_log("[picture] done");
        engine_end();
        return;
    }
    if (p->look == model_picture_over && !p->index) {       // that one's no graph
        p->index = 1;
        return;
    }
    const char* file = p->figures[p->index];
    char name[64];
    const char* slash = strrchr(file, '/');
    snprintf(name, sizeof(name), "%s", slash ? slash + 1 : file);
    name[strcspn(name, ".")] = 0;
    if (p->stage == 0 && strlen(file) > 4 && !strcmp(file + strlen(file) - 4, ".vox")) {
        // as the file manager finds one (saves/ins/files.c)
        p->graph = zox_new();
        zox_add(p->graph, VoxFile);
        zox_add(p->graph, Loading);
        set_FolderPath(world, p->graph, file);
        zox_add(p->graph, Initialize);
        p->stage = 1;
        p->waited = 0;
        p->began = get_time_ms();
    } else if (p->stage == 1 && zox_has(p->graph, VoxFile)) {
        p->model = zox_get_link(world, p->graph, AssetLink);
        if (zox_valid(p->model)) {
            p->stage = 2;
            p->waited = 0;
        } else if (++p->waited > 600) {
            zox_loge("[picture] [%s] couldn't be read", file);
            p->stage = 3;
        }
    } else if (p->stage == 0 && picture_is_mesh(file)) {
        // voxels as they are: a mesh's (bsh/tools/obj_voxels.c), the plain colour of what has none, or a body's from the game
        p->graph = zox_new();
        p->model = spawn_vox_unmeshed(world, 0, name, 4);
        if (p->colored) {
            ColorRGBs colors = { 0 };
            add_to_ColorRGBs(&colors, (color_rgb) { p->color.r, p->color.g, p->color.b });
            zox_set_ptr(p->model, ColorRGBs, colors);
        }
        p->began = get_time_ms();
        p->waited = 0;
        p->stage = 2;
    } else if (p->stage == 0) {
        p->graph = load_nodegraph(world, 0, file);
        p->waited = 0;
        p->stage = p->graph ? 1 : 3;
    } else if (p->stage == 1) {
        p->model = spawn_vox_unmeshed(world, 0, name, p->depth);
        zox_setv(p->model, Seed, p->seed);
        zox_setv(p->model, Color, p->color);
        if (p->part.x) {
            zox_setv(p->model, ModelPart, p->part);
        }
        if (p->look == model_picture_groups) {
            zox_add(p->model, ModelGroupLook);
        }
        set_block_vox_graph(world, p->model, p->graph);
        p->began = get_time_ms();
        p->stage = 2;
        p->waited = 0;
    } else if (p->stage == 2) {
        if (++p->waited < 3 || zox_has(p->model, Generating)) {
            return;
        }
        const double made = get_time_ms() - p->began;
        const byte depth = zox_getv(p->model, NodeDepth);
        model_picture_draw(world, p, name);
        zox_log("[picture] %s: depth %i made in %.0f ms and %i frames, drawn in %.0f ms", name, depth, made, p->waited,
            get_time_ms() - p->began - made);
        zox_delete(p->model);
        zox_delete(p->graph);
        p->stage = 3;
    } else {
        p->index++;
        p->stage = 0;
    }
}

void model_picture_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ModelPicture);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ModelPicture, picture);
        model_picture_step(world, picture);
    }
    zox_sys_on_end();
} zoxd_system(model_picture_system);

static void model_picture_setting(ModelPicture* p, const char* line) {
    static const char* const looks[] = { "silhouette", "plain", "grey", "groups", "over" };
    char text[512];
    float3 c;
    PictureSpot spot;
    if (sscanf(line, "spot %31s %f %f %f", spot.name, &spot.at, &spot.tall, &spot.angle) == 4 && p->spots_count < model_picture_spots) {
        p->spots[p->spots_count++] = spot;
    } else if (!strncmp(line, "look ", 5) && sscanf(line, "look %511s", text) == 1) {
        for (byte i = 0; i < model_picture_looks; i++) {
            p->look = strcmp(text, looks[i]) ? p->look : i;
        }
    } else if (sscanf(line, "angle %511s", text) == 1 && p->angles_count < model_picture_angles) {
        p->angles[p->angles_count++] = atof(text);
    } else if (sscanf(line, "over %511[^\n]", text) == 1) {
        p->over = 1;
        snprintf(p->figures[0], sizeof(p->figures[0]), "%s", text);
        p->count = 1;
    } else if (sscanf(line, "figure %511[^\n]", text) == 1 && p->count < model_picture_figures) {
        snprintf(p->figures[p->count++], sizeof(p->figures[0]), "%s", text);
    } else if (sscanf(line, "top %f %f %f", &c.x, &c.y, &c.z) == 3) {
        p->top = float3_scale(c, 1 / 255.0f);
    } else if (sscanf(line, "bottom %f %f %f", &c.x, &c.y, &c.z) == 3) {
        p->bottom = float3_scale(c, 1 / 255.0f);
    } else if (sscanf(line, "color %f %f %f", &c.x, &c.y, &c.z) == 3) {
        p->color = (color) { c.x, c.y, c.z, 255 };
        p->colored = 1;
    } else if (sscanf(line, "part %511s %hhu", text, &p->part.y) == 2) {
        while (model_body_words[p->part.x] && strcmp(model_body_words[p->part.x], text)) {
            p->part.x++;
        }
    } else if (sscanf(line, "depth %511s", text) == 1) {
        p->depth = int_max(4, int_min(9, atoi(text)));
    } else if (sscanf(line, "seed %511s", text) == 1) {
        p->seed = atoi(text);
    } else if (sscanf(line, "out %511[^\n]", p->out) != 1 && sscanf(line, "frames %511[^\n]", p->frames) != 1 &&
        sscanf(line, "size %i %i", &p->size.x, &p->size.y) != 2 && sscanf(line, "turn %i %i %i", &p->first, &p->last, &p->turn) != 3 &&
        sscanf(line, "look_at %f %f %f", &p->look_at.x, &p->look_at.y, &p->look_at.z) != 3 && sscanf(line, "lines %f", &p->lines) != 1 &&
        sscanf(line, "smooth %hhu", &p->smooth) != 1 && sscanf(line, "light %hhu", &p->light) != 1 && sscanf(line, "shapes %hhu", &p->shapes) != 1 && sscanf(line, "quality %hhu", &p->quality) != 1)
    {
        zox_loge("[picture] a setting it doesn't know: %s", line);
    }
}

static void model_picture_launch(ecs* world, const char* request) {
    ModelPicture picture = { .depth = 6, .seed = 1, .size = { 400, 640 }, .top = { 0.42f, 0.55f, 0.74f }, .bottom = { 0.93f, 0.86f, 0.82f },
        .color = { 196, 150, 104, 255 }, .look_at = { 0, 0, 8 } };
    FILE* file = fopen(request, "r");
    char line[600];
    while (file && fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0]) {
            model_picture_setting(&picture, line);
        }
    }
    if (!file || picture.count <= picture.over) {
        zox_loge("[picture] no figure in [%s]", request);
        engine_end();
    } else {
        const entity e = zox_new();
        zox_set_ptr(e, ModelPicture, picture);
        zox_enable(zox_id(model_picture_system));
        zox_module_loop_requested = 1;      // a build of this module alone runs on too
    }
    if (file) {
        fclose(file);
    }
}
