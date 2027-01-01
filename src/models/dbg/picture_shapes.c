// two silhouettes on each other, from each angle: black where both are, blue only ours, orange only the other, as high as each other, arms left out
//  - how much of them is the same, and how far apart their edges are
//  - where each edge is, up its height, and how far ours sticks out past the other's: a curve that turns too soon is a run of + beside a run of -
//  - and the places a body is known by, as wide as each is from there and how high: what's between two of them is its proportions
#define picture_shape_edge 0.5f                 // so near is right, hundredths of its height
#define picture_shape_step 4                    // its edges are told each so many of those

typedef struct {
    const char* name;
    float low, high;                            // it's somewhere between, of its height
    byte widest;                                // or its narrowest
} PictureMeasure;

static const PictureMeasure picture_measures[] = {
    { "neck", 0.78f, 0.88f, 0 }, { "waist", 0.6f, 0.76f, 0 }, { "hips", 0.46f, 0.6f, 1 }, { "thigh", 0.38f, 0.46f, 1 }, { "knee", 0.27f, 0.38f, 0 },
    { "calf", 0.16f, 0.3f, 1 }, { "ankle", 0.04f, 0.14f, 0 }
};

// what's round the middle of a line, or the nearest to it (one leg): x to before y
static int2 picture_shape_run(const byte* line, int width, int middle) {
    int at = -1;
    for (int i = 0; i < width && at < 0; i++) {
        at = middle + i < width && line[middle + i] ? middle + i : middle - i >= 0 && line[middle - i] ? middle - i : -1;
    }
    if (at < 0) {
        return int2_zero;
    }
    int2 run = { at, at + 1 };
    while (run.x > 0 && line[run.x - 1]) {
        run.x--;
    }
    while (run.y < width && line[run.y]) {
        run.y++;
    }
    return run;
}

// feet and tall: the pixels its feet are at and how many it's high
static int2 picture_shape_measure(const PictureMeasure* m, const byte* mask, int width, int middle, float feet, float tall, int* at) {
    int2 best = int2_zero;
    for (int y = feet - m->high * tall; y < feet - m->low * tall; y++) {
        const int2 run = picture_shape_run(mask + (size_t) y * width, width, middle);
        const int wide = run.y - run.x, most = best.y - best.x;
        if (wide && (!most || (m->widest ? wide > most : wide < most))) {
            best = run;
            *at = y;
        }
    }
    return best;
}

// from the first of a line to its last
static int2 picture_shape_edges(const byte* line, int width) {
    int2 edges = { 0, width };
    while (edges.x < width && !line[edges.x]) {
        edges.x++;
    }
    while (edges.y > edges.x && !line[edges.y - 1]) {
        edges.y--;
    }
    return edges;
}

// how far a line's edges are from its middle, and how wide what's empty at its middle is, half of it
static float3 picture_shape_sides(const byte* line, int width, int middle) {
    const int2 edges = picture_shape_edges(line, width);
    int2 gap = { middle, middle };
    while (gap.x > edges.x && !line[gap.x - 1]) {
        gap.x--;
    }
    while (gap.y < edges.y && !line[gap.y]) {
        gap.y++;
    }
    return edges.y > edges.x ? (float3) { middle - edges.x, edges.y - middle, (gap.y - gap.x) * 0.5f } : float3_zero;
}

// how much of what two masks fill both do: 1 the same, 0 none of it
static float picture_same(const byte* a, const byte* b, size_t pixels) {
    size_t both = 0, any = 0;
    for (size_t i = 0; i < pixels; i++) {
        both += a[i] && b[i];
        any += a[i] || b[i];
    }
    return any ? (float) both / any : 1;
}

static void picture_shape_draw(const ModelPicture* p, const PictureVoxels* two, const PictureShape* s, float angle, const char* name) {
    const int2 size = p->size;
    const size_t pixels = (size_t) size.x * size.y;
    byte* masks[2] = { malloc(pixels), malloc(pixels) }, *rgb = malloc(pixels * 3);
    const int side = two[0].side;
    const float unit = (float) size.y / side, feet = size.y - s->low * unit, tall = (s->high - s->low) * unit, each = 100 / tall, a = angle * degreesToRadians;
    const int middle = size.x * 0.5f + ((s->x - side * 0.5f) * cosf(a) + (s->z - side * 0.5f) * sinf(a)) * unit;
    for (byte j = 0; j < 2; j++) {
        picture_mask(&two[j], angle, size, masks[j]);
    }
    for (size_t i = 0; i < pixels; i++) {
        const byte ours = masks[0][i], other = masks[1][i];
        memcpy(rgb + i * 3, ours && other ? (byte[]) { 18, 18, 18 } : ours ? (byte[]) { 40, 90, 235 } : other ? (byte[]) { 255, 125, 20 } : (byte[]) { 236, 236, 236 }, 3);
    }
    float sum = 0;
    int edges = 0, right = 0;
    for (int y = 0; y < size.y; y++) {
        const int2 ours = picture_shape_edges(masks[0] + (size_t) y * size.x, size.x), other = picture_shape_edges(masks[1] + (size_t) y * size.x, size.x);
        if (ours.y > ours.x && other.y > other.x) {
            const float off[2] = { abs(ours.x - other.x) * each, abs(ours.y - other.y) * each };
            sum += off[0] + off[1];
            right += (off[0] < picture_shape_edge) + (off[1] < picture_shape_edge);
            edges += 2;
        }
    }
    zox_log("[picture] %s: from %i, %.1f in a hundred the same, its edges %.2f apart, %i in a hundred of them within %.1f", name, (int) angle, 100.0 * picture_same(masks[0], masks[1], pixels),
        sum / int_max(1, edges), 100 * right / int_max(1, edges), picture_shape_edge);
    for (int high = picture_shape_step; high < 100; high += picture_shape_step) {
        const size_t line = (size_t) (feet - high / each) * size.x;
        const float3 ours = float3_scale(picture_shape_sides(masks[0] + line, size.x, middle), each), other = float3_scale(picture_shape_sides(masks[1] + line, size.x, middle), each);
        zox_log("[picture] %s: edges from %i at %2i, left %4.1f %+4.1f, right %4.1f %+4.1f, gap %4.1f %+4.1f", name, (int) angle, high, ours.x, ours.x - other.x, ours.y,
            ours.y - other.y, ours.z, ours.z - other.z);
    }
    float hips[2] = { 0 }, waist[2] = { 0 };
    for (size_t i = 0; i < sizeof(picture_measures) / sizeof(*picture_measures); i++) {
        const PictureMeasure* m = &picture_measures[i];
        float wide[2], high[2];
        for (byte j = 0; j < 2; j++) {
            int at = 0;
            const int2 run = picture_shape_measure(m, masks[j], size.x, middle, feet, tall, &at);
            wide[j] = (run.y - run.x) * each;
            high[j] = (feet - at) * each;
            for (int x = run.x; x < run.y; x++) {
                memcpy(rgb + ((size_t) at * size.x + x) * 3, j ? (byte[]) { 255, 190, 120 } : (byte[]) { 255, 255, 255 }, 3);
            }
        }
        memcpy(strcmp(m->name, "hips") ? strcmp(m->name, "waist") ? wide : waist : hips, wide, sizeof(wide));
        zox_log("[picture] %s: from %i, %5s %4.1f wide at %4.1f, the other %4.1f at %4.1f", name, (int) angle, m->name, wide[0], high[0], wide[1], high[1]);
    }
    zox_log("[picture] %s: from %i, waist to hips %.2f, the other %.2f", name, (int) angle, waist[0] / fmaxf(0.1f, hips[0]), waist[1] / fmaxf(0.1f, hips[1]));
    char path[1200];
    snprintf(path, sizeof(path), "%s/%02i_%s_%03i.png", p->out, p->index, name, (int) angle);
    zox_save_png(path, rgb, size.x, size.y);
    free(rgb);
    free(masks[0]);
    free(masks[1]);
}

// file: the other's as it's read, a and b their shapes
static void picture_shapes(const ModelPicture* p, const PictureVoxels* ours, const PictureVoxels* file, const PictureShape* a, const PictureShape* b, const char* name) {
    PictureVoxels two[2] = { picture_voxels_copy(ours),
        picture_voxels_as(file, ours->side, (float) (a->high - a->low) / (b->high - b->low), (float3) { b->x, b->low, b->z }, (float3) { a->x, a->low, a->z }) };
    for (byte j = 0; j < 2; j++) {
        const PictureShape shape = create_picture_shape(&two[j]);
        picture_no_arms(&two[j], &shape, 0, a->chin);
        free(shape.rows);
    }
    for (byte i = 0; i < p->angles_count; i++) {
        picture_shape_draw(p, two, a, p->angles[i], name);
    }
    dispose_picture_voxels(&two[0]);
    dispose_picture_voxels(&two[1]);
}
