// a model with another laid over it, both see through: ours blue, the other orange, grey where both are, and how wide and deep each is by height
//  - the other's a file of plain voxels (bsh/tools/obj_voxels.c). It's made as high as ours, its feet on the floor, in the middle by its trunk and ankles
//  - then their heads alone, as high as each other, chin on chin

typedef struct {
    int left, right, back, front;       // of its trunk or legs, arms left out; right under left there's nothing
} PictureRow;

typedef struct {
    PictureRow* rows;                   // one each voxel up
    int low, high;                      // its feet and over its crown
    float x, z;                         // where its middle is
    int chin;
    float head_z;
} PictureShape;

// a grid of a byte a voxel, x, y, z, and after it the colours they are, if it has any
static PictureVoxels read_picture_voxels(const char* path, ColorRGBs* colors) {
    PictureVoxels v = { 0 };
    FILE* file = fopen(path, "rb");
    if (!file || fscanf(file, "voxels %i", &v.side) != 1 || fgetc(file) != '\n' || v.side < 1 || v.side > 1024) {
        zox_loge("[picture] no voxels in [%s]", path);
        v.side = 0;
    } else {
        const size_t cells = (size_t) v.side * v.side * v.side;
        v.grid = malloc(cells);
        if (fread(v.grid, 1, cells, file) != cells) {
            zox_loge("[picture] [%s] ends early", path);
            v.side = 0;
        }
        color_rgb c;
        while (colors && fread(&c, sizeof(c), 1, file) == 1) {
            add_to_ColorRGBs(colors, c);
        }
    }
    if (file) {
        fclose(file);
    }
    return v;
}

// a model as such a file, in the middle of its cube and on its floor
byte write_picture_voxels(const char* path, const VoxelNode* voxels, const ColorRGBs* colors, byte depth) {
    PictureVoxels v = create_picture_voxels(voxels, depth);
    picture_voxels_middle(&v);
    const size_t cells = (size_t) v.side * v.side * v.side;
    FILE* file = fopen(path, "wb");
    const byte written = v.count && file && fprintf(file, "voxels %i\n", v.side) > 0 && fwrite(v.grid, 1, cells, file) == cells &&
        fwrite(colors->value, sizeof(color_rgb), colors->length, file) == (size_t) colors->length;
    if (file) {
        fclose(file);
    }
    dispose_picture_voxels(&v);
    return written;
}

// of a row its trunk is what's in the middle, its legs the nearest to the middle on both sides
static PictureRow picture_row(const PictureVoxels* v, int y, int middle) {
    byte any[1024];
    for (int x = 0; x < v->side; x++) {
        any[x] = memchr(&v->grid[((size_t) x * v->side + y) * v->side], 0, v->side) == NULL;
        for (int z = 0; z < v->side && !any[x]; z++) {
            any[x] = picture_voxel(v, x, y, z) != 0;
        }
    }
    PictureRow row = { middle, middle, v->side, -1 };
    const byte trunk = any[middle];
    while (!trunk && row.left > 0 && !any[row.left]) {
        row.left--;
    }
    while (!trunk && row.right < v->side - 1 && !any[row.right]) {
        row.right++;
    }
    while (row.left > 0 && any[row.left - 1]) {
        row.left--;
    }
    while (row.right < v->side - 1 && any[row.right + 1]) {
        row.right++;
    }
    for (int x = row.left; x <= row.right; x++) for (int z = 0; z < v->side; z++) {
        if (picture_voxel(v, x, y, z)) {
            row.back = int_min(row.back, z);
            row.front = int_max(row.front, z);
        }
    }
    return row;
}

static float picture_rows_z(const PictureShape* s, float from, float to) {
    const int high = s->high - s->low;
    float sum = 0;
    int count = 0;
    for (int y = s->low + from * high; y < s->low + to * high; y++, count++) {
        sum += (s->rows[y].back + s->rows[y].front + 1) * 0.5f;
    }
    return sum / int_max(1, count);
}

static PictureShape create_picture_shape(const PictureVoxels* v) {
    PictureShape s = { .rows = malloc(v->side * sizeof(PictureRow)), .low = v->side };
    double sum = 0;
    size_t count = 0;
    for (int x = 0; x < v->side; x++) for (int y = 0; y < v->side; y++) for (int z = 0; z < v->side; z++) {
        if (picture_voxel(v, x, y, z)) {
            s.low = int_min(s.low, y);
            s.high = int_max(s.high, y + 1);
            sum += x + 0.5;
            count++;
        }
    }
    s.x = count ? sum / count : v->side * 0.5f;
    for (int y = 0; y < v->side; y++) {
        s.rows[y] = picture_row(v, y, int_min(v->side - 1, (int) s.x));
    }
    s.z = 0.5f * picture_rows_z(&s, 0.05f, 0.09f) + 0.5f * picture_rows_z(&s, 0.55f, 0.7f);
    // its chin's the lowest that's well out in front of its neck
    const int high = s.high - s.low, top = s.low + high * 0.9f;
    int out = 0, neck = v->side;
    for (int y = s.low + high * 0.78f; y < s.high; y++) {
        out = int_max(out, y >= top ? s.rows[y].front : 0);
        neck = y < top ? int_min(neck, s.rows[y].front) : neck;
    }
    s.chin = top;
    while (s.chin > s.low + high * 0.78f && s.rows[s.chin - 1].front > neck + (out - neck) * 0.55f) {
        s.chin--;
    }
    int back = v->side;
    for (int y = s.chin; y < s.high; y++) {
        back = int_min(back, s.rows[y].back);
    }
    s.head_z = (back + out + 1) * 0.5f;
    return s;
}

// another's voxels as they'd be in ours' cube: at of it goes to to of ours
static PictureVoxels picture_voxels_as(const PictureVoxels* from, int side, float size, float3 at, float3 to) {
    PictureVoxels v = { .side = side, .grid = calloc((size_t) side * side * side, 1) };
    for (int x = 0; x < side; x++) for (int y = 0; y < side; y++) for (int z = 0; z < side; z++) {
        const float3 p = float3_add(float3_scale(float3_sub((float3) { x + 0.5f, y + 0.5f, z + 0.5f }, to), 1 / size), at);
        v.grid[((size_t) x * side + y) * side + z] = picture_voxel(from, floorf(p.x), floorf(p.y), floorf(p.z));
    }
    picture_voxels_seen(&v);
    return v;
}

static void picture_over_draw(const ModelPicture* p, const PictureVoxels* ours, const PictureVoxels* other, const ColorRGBs* colors, const char* name) {
    PictureLight lights[2] = { create_picture_light(ours, p->smooth), create_picture_light(other, p->smooth) };
    const size_t pixels = (size_t) p->size.x * p->size.y;
    byte* rgb[2] = { malloc(pixels * 3), malloc(pixels * 3) };
    float* there[2] = { malloc(pixels * sizeof(float)), malloc(pixels * sizeof(float)) };
    char path[1200];
    for (byte i = 0; i < p->angles_count; i++) {
        for (byte j = 0; j < 2; j++) {
            picture_lit_draw(p, &lights[j], colors, p->angles[i], rgb[j], there[j]);
        }
        for (size_t k = 0; k < pixels; k++) {
            const float a = there[0][k] ? rgb[0][k * 3 + 1] / 255.0f : 0, b = there[1][k] ? rgb[1][k * 3 + 1] / 255.0f : 0;
            const float3 c = there[0][k] && there[1][k] ? float3_single((a + b) * 0.5f) : there[0][k] ? (float3) { 0.1f * a, 0.45f * a, 0.3f + a } :
                there[1][k] ? (float3) { 0.3f + a + b, 0.75f * b, 0.05f } : float3_single(0.04f);
            rgb[0][k * 3] = clampf(c.x, 0, 1) * 255;
            rgb[0][k * 3 + 1] = clampf(c.y, 0, 1) * 255;
            rgb[0][k * 3 + 2] = clampf(c.z, 0, 1) * 255;
        }
        snprintf(path, sizeof(path), "%s/%02i_%s_%03i.png", p->out, p->index, name, (int) p->angles[i]);
        zox_save_png(path, rgb[0], p->size.x, p->size.y);
    }
    for (byte j = 0; j < 2; j++) {
        dispose_picture_light(&lights[j]);
        free(rgb[j]);
        free(there[j]);
    }
}

// all in hundredths of how high they are; back and front from their middle
static void picture_over_log(const PictureShape* ours, const PictureShape* other, const char* name) {
    const PictureShape* shapes[2] = { ours, other };
    zox_log("[picture] %s: ours and the other, in hundredths of their height. chin %.1f %.1f", name, 100.0f * (ours->chin - ours->low) / (ours->high - ours->low),
        100.0f * (other->chin - other->low) / (other->high - other->low));
    for (int at = 95; at > 0; at -= 5) {
        float wide[2], back[2], front[2];
        for (byte i = 0; i < 2; i++) {
            const PictureShape* s = shapes[i];
            const float size = 100.0f / (s->high - s->low);
            const PictureRow row = s->rows[s->low + (s->high - s->low) * at / 100];
            wide[i] = (row.right + 1 - row.left) * size;
            back[i] = (row.back - s->z) * size;
            front[i] = (row.front + 1 - s->z) * size;
        }
        zox_log("[picture] %s: at %2i wide %5.1f %5.1f  deep %5.1f %5.1f  back %5.1f %5.1f  front %5.1f %5.1f", name, at, wide[0], wide[1], front[0] - back[0], front[1] - back[1],
            back[0], back[1], front[0], front[1]);
    }
}

#include "picture_spots.c"
#include "picture_shapes.c"
#include "picture_arms.c"
#include "picture_quality.c"

static void picture_over(ecs* world, ModelPicture* p, const PictureVoxels* ours, const char* name) {
    PictureVoxels file = read_picture_voxels(p->figures[0], NULL);
    if (file.side) {
        const ColorRGBs* colors = zox_get(p->model, ColorRGBs);
        const PictureShape a = create_picture_shape(ours), b = create_picture_shape(&file);
        picture_over_log(&a, &b, name);
        if (p->spots_count || p->shapes || p->quality) {
            if (p->quality) {
                picture_quality(p, ours, &file, &a, &b, colors, name);
            } else if (p->shapes) {
                picture_shapes(p, ours, &file, &a, &b, name);
            } else {
                picture_spots(p, ours, &file, &a, &b, colors, name);
            }
            free(a.rows);
            free(b.rows);
            free(file.grid);
            return;
        }
        PictureVoxels other = picture_voxels_as(&file, ours->side, (float) (a.high - a.low) / (b.high - b.low), (float3) { b.x, b.low, b.z }, (float3) { a.x, a.low, a.z });
        picture_over_draw(p, ours, &other, colors, name);
        dispose_picture_voxels(&other);
        // the heads: what's under a chin stays, the camera's on what's over it
        char head[80];
        snprintf(head, sizeof(head), "%s_head", name);
        const float high = (float) (a.high - a.chin) / ours->side;
        const float3 look_at = p->look_at;
        p->look_at = (float3) { (float) a.chin / ours->side + high * 0.45f, high * 2.1f, 0 };
        other = picture_voxels_as(&file, ours->side, (float) (a.high - a.chin) / (b.high - b.chin), (float3) { b.x, b.chin, b.head_z }, (float3) { a.x, a.chin, a.head_z });
        picture_over_draw(p, ours, &other, colors, head);
        p->look_at = look_at;
        dispose_picture_voxels(&other);
        free(a.rows);
        free(b.rows);
    }
    free(file.grid);
}
