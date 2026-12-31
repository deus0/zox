// how clean a body's form is, whatever its shape: measured on ours and on the other alike, so a good sculpt says what clean is
//  - calm: how far each place of its surface turns away from the middle of those on both sides of it. A ball or a round limb is 0, a lump, a ridge or a crease isn't
//  - flow: how often its outline changes the way it bends, and by how much in all. Few and long curves read as one line
//  - from its feet to its chin, arms left out: a face and a pose don't count. The two needn't be alike
//  - a row of four: ours and the other as clay, then each by its lumps: white calm, red the more. A bend of its outline is a dot
#define picture_quality_fine 0.8f           // the way a place faces is over so much to each side, hundredths of its height
#define picture_quality_wide 1.5f           // and those it's held against are so far to each side
#define picture_quality_facing 0.45f        // a place turned further from the eye is seen from another side
#define picture_quality_lump 4.0f           // degrees turned away that are a lump
#define picture_quality_full 12.0f          // and the whole colour
#define picture_quality_bend 5.0f           // an outline turning back by fewer degrees goes on as it was
#define picture_quality_line 1.2f           // which way it goes is over so much up and down
#define picture_quality_leap 2.0f           // an edge so far from the one before is another form's
#define picture_quality_feet 0.05f          // of its height, toes aren't measured

typedef struct {
    double turned;                          // degrees, all its places together
    int places, lumps, bends;
    float bent;                             // degrees
} PictureQuality;

// how far a place turns away from the middle of the two so many pixels to each side of it, up and across, degrees; one way will do near an edge, under 0 with neither.
//  Across a ball or a round limb the part of a way that's in the picture's plane changes evenly, so those are 0
static float picture_quality_lump_at(const float3* ways, int2 size, int x, int y, int round) {
    if (x < round || y < round || x >= size.x - round || y >= size.y - round) {
        return -1;
    }
    const float3* at = &ways[(size_t) y * size.x + x];
    float sum = 0;
    byte ends = 0;
    for (byte way = 0; way < 2; way++) {
        const ptrdiff_t step = (ptrdiff_t) round * (way ? size.x : 1);
        const float3 a = at[-step], b = at[step];
        if (at->z < picture_quality_facing || a.z < picture_quality_facing || b.z < picture_quality_facing) {
            continue;
        }
        const float dx = at->x - (a.x + b.x) * 0.5f, dy = at->y - (a.y + b.y) * 0.5f;
        sum += dx * dx + dy * dy;
        ends++;
    }
    return ends ? sqrtf(sum / ends) * radians_to_degrees : -1;
}

// one edge of an outline up its height, -1 where there's none: each place it begins to bend the other way is marked
static void picture_quality_edge(const float* edge, int from, int to, float each, PictureQuality* q, byte* bends) {
    const int round = int_max(1, picture_quality_line / each);
    float most = 0, least = 0;
    int most_at = 0, least_at = 0;
    sbyte way = 0;
    byte begun = 0;
    for (int y = from + round * 2; y < to - round * 2; y++) {
        // the mean of it over and under, so a voxel's step is no bend
        float over = 0, under = 0;
        byte whole = 1;
        for (int i = 0; i < round * 2 && whole; i++) {
            whole = edge[y - i] >= 0 && edge[y + i] >= 0 && fabsf(edge[y - i] - edge[y - i - 1]) * each < picture_quality_leap && fabsf(edge[y + i] - edge[y + i + 1]) * each < picture_quality_leap;
            over += edge[y - i];
            under += edge[y + i];
        }
        if (!whole) {
            begun = 0;
            continue;
        }
        const float at = atanf((under - over) / (4 * round * round)) * radians_to_degrees;
        if (!begun) {
            begun = 1;
            way = 0;
            most = least = at;
            most_at = least_at = y;
        }
        if (at > most) {
            most = at;
            most_at = y;
        }
        if (at < least) {
            least = at;
            least_at = y;
        }
        // it has turned back far enough: where it was the furthest is a bend
        const byte falls = way >= 0 && most - at > picture_quality_bend, rises = way <= 0 && at - least > picture_quality_bend;
        if (falls || rises) {
            if (way) {
                q->bends++;
                bends[falls ? most_at : least_at] = 1;
            }
            q->bent += picture_quality_bend;
            way = falls ? -1 : 1;
            most = least = at;
            most_at = least_at = y;
        } else if ((way > 0 && most_at == y) || (way < 0 && least_at == y)) {
            // on the way it's going
            q->bent += way > 0 ? at - least : most - at;
            most = least = at;
            least_at = most_at = y;
        }
    }
}

// from and to: the rows of its chin and its feet. lumps: how far each place turns away, under 0 where there's none
static PictureQuality picture_quality_measure(const float* off, int2 size, int from, int to, float pixel, float each, float* lumps, byte* dots) {
    PictureQuality q = { 0 };
    const size_t pixels = (size_t) size.x * size.y;
    const int fine = int_max(1, roundf(picture_quality_fine / each)), wide = int_max(1, roundf(picture_quality_wide / each));
    float3* ways = malloc(pixels * sizeof(float3));
    for (int y = 0; y < size.y; y++) for (int x = 0; x < size.x; x++) {
        const size_t i = (size_t) y * size.x + x;
        ways[i] = y >= from && y < to ? picture_spot_way(off, size, x, y, fine, pixel) : float3_zero;
    }
    for (size_t i = 0; i < pixels; i++) {
        lumps[i] = picture_quality_lump_at(ways, size, i % size.x, i / size.x, wide);
        if (lumps[i] >= 0) {
            q.turned += lumps[i];
            q.lumps += lumps[i] > picture_quality_lump;
            q.places++;
        }
    }
    // its outline, and the gap between its legs
    float* edges = malloc(size.y * sizeof(float));
    byte* bends = malloc(size.y);
    memset(dots, 0, pixels);
    for (byte side = 0; side < 4; side++) {
        memset(bends, 0, size.y);
        for (int y = 0; y < size.y; y++) {
            const float* line = &off[(size_t) y * size.x];
            int left = 0, right = size.x - 1;
            while (left < size.x && !line[left]) {
                left++;
            }
            while (right > left && !line[right]) {
                right--;
            }
            int gap[2] = { -1, -1 };
            for (int x = left; x < right && gap[1] < 0; x++) {
                gap[0] = gap[0] < 0 && !line[x] ? x : gap[0];
                gap[1] = gap[0] >= 0 && line[x] ? x : gap[1];
            }
            edges[y] = left >= size.x || y < from || y >= to ? -1 : side == 0 ? left : side == 1 ? right : gap[1] < 0 ? -1 : gap[side - 2];
        }
        picture_quality_edge(edges, from, to, each, &q, bends);
        for (int y = 0; y < size.y; y++) {
            if (bends[y]) {
                dots[(size_t) y * size.x + (int) edges[y]] = 1;
            }
        }
    }
    free(edges);
    free(bends);
    free(ways);
    return q;
}

static void picture_quality_log(const char* name, const char* from, const PictureQuality* q) {
    float calm[2], lumpy[2];
    for (byte j = 0; j < 2; j++) {
        calm[j] = q[j].turned / int_max(1, q[j].places);
        lumpy[j] = 100.0f * q[j].lumps / int_max(1, q[j].places);
    }
    zox_log("[picture] %s: quality %s, turns away %.2f degrees, the other %.2f; lumps %.1f in a hundred, the other %.1f; bends %i, the other %i; bent %.0f degrees, the other %.0f", name, from,
        calm[0], calm[1], lumpy[0], lumpy[1], q[0].bends, q[1].bends, q[0].bent, q[1].bent);
}

static void picture_quality_draw(ModelPicture* p, PictureLight* lights, const ColorRGBs* colors, float angle, const PictureShape* shapes, const int* sides, const char* name, PictureQuality* all) {
    const int2 size = p->size;
    const size_t pixels = (size_t) size.x * size.y;
    const float each = 100 * 1.06f / size.y;
    const float3 look_at = p->look_at;
    const byte look = p->look;
    byte* rgb = malloc(pixels * 3), *row = malloc(pixels * 12), *dots = malloc(pixels);
    float* off = malloc(pixels * sizeof(float)), *lumps = malloc(pixels * sizeof(float));
    PictureQuality q[2];
    p->look = model_picture_grey;
    const int dot = int_max(1, 0.5f / each);
    for (byte j = 0; j < 2; j++) {
        // each as high in the picture, by its own voxels: made to fit the other's they'd be rounded anew with each change of it
        const PictureShape* s = &shapes[j];
        const int side = sides[j];
        const float high = (float) (s->high - s->low) / side, tall = high * 1.06f, pixel = tall / size.y, middle = (float) s->low / side + high * 0.5f;
        p->look_at = (float3) { middle, tall, 0 };
        // a row of the picture at a height of its cube
        const int from = size.y * 0.5f - ((float) s->chin / side - middle) / pixel, to = size.y * 0.5f - ((float) s->low / side + high * picture_quality_feet - middle) / pixel;
        picture_lit_draw(p, &lights[j], colors, angle, rgb, off);
        q[j] = picture_quality_measure(off, size, int_max(0, from), int_min(size.y, to), pixel, each, lumps, dots);
        for (int y = 0; y < size.y; y++) for (int x = 0; x < size.x; x++) {
            const size_t i = (size_t) y * size.x + x;
            const float light = 0.35f + 0.65f * rgb[i * 3 + 1] / 255.0f, t = lumps[i] < 0 ? 0 : fminf(1, lumps[i] / picture_quality_full);
            float3 c = off[i] ? float3_scale(lumps[i] < 0 ? float3_single(0.3f) : float3_lerp(float3_single(0.95f), (float3) { 0.9f, 0.05f, 0.1f }, t), light) : float3_single(0.04f);
            for (int dy = -dot; dy <= dot; dy++) for (int dx = -dot; dx <= dot; dx++) {
                const int2 at = { x + dx, y + dy };
                c = at.x >= 0 && at.y >= 0 && at.x < size.x && at.y < size.y && dots[(size_t) at.y * size.x + at.x] ? (float3) { 1, 0.85f, 0.1f } : c;
            }
            byte* place = row + (size_t) y * size.x * 12;
            memcpy(place + (size.x * j + x) * 3, rgb + i * 3, 3);
            place += (size.x * (2 + j) + x) * 3;
            place[0] = c.x * 255;
            place[1] = c.y * 255;
            place[2] = c.z * 255;
        }
        all[j].turned += q[j].turned;
        all[j].places += q[j].places;
        all[j].lumps += q[j].lumps;
        all[j].bends += q[j].bends;
        all[j].bent += q[j].bent;
    }
    p->look = look;
    p->look_at = look_at;
    char text[1200];
    snprintf(text, sizeof(text), "from %i", (int) angle);
    picture_quality_log(name, text, q);
    snprintf(text, sizeof(text), "%s/%02i_%s_quality_%03i.png", p->out, p->index, name, (int) angle);
    zox_save_png(text, row, size.x * 4, size.y);
    free(rgb);
    free(row);
    free(dots);
    free(off);
    free(lumps);
}

// file: the other's as it's read, a and b their shapes
static void picture_quality(ModelPicture* p, const PictureVoxels* ours, const PictureVoxels* file, const PictureShape* a, const PictureShape* b, const ColorRGBs* colors, const char* name) {
    PictureVoxels two[2] = { picture_voxels_copy(ours), picture_voxels_copy(file) };
    const PictureShape shapes[2] = { *a, *b };
    const int sides[2] = { ours->side, file->side };
    picture_arms_log(two, shapes, name);
    PictureLight lights[2];
    PictureQuality all[2] = { { 0 } };
    for (byte j = 0; j < 2; j++) {
        const PictureShape shape = create_picture_shape(&two[j]);
        picture_no_arms(&two[j], &shape, 0, shapes[j].chin);
        free(shape.rows);
        lights[j] = create_picture_light(&two[j], p->smooth);
    }
    for (byte i = 0; i < p->angles_count; i++) {
        picture_quality_draw(p, lights, colors, p->angles[i], shapes, sides, name, all);
    }
    picture_quality_log(name, "of all", all);
    for (byte j = 0; j < 2; j++) {
        dispose_picture_light(&lights[j]);
        dispose_picture_voxels(&two[j]);
    }
}
