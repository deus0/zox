// a model measured against another at a spot, from an angle: how far each place of its surface lies in front of the other's or behind it. An outline
//  says nothing of what faces it
//  - and which way it faces against the other: what light shows, so where one form goes into the next. A place can be right and its turn wrong
//  - a row of four: ours and the other as clay in the same light, and ours by how far it's off: blue it's nearer to the eye than the other, orange further, white the same,
//    then by how far it's turned: white the same, red the more
//  - a grid of it logged, in hundredths of their height, and how much of the spot is within half of one
//  - arms are left out, as in the table by height. The two stand on one floor and are as high as each other, so a head too big for its body shows
#define picture_spot_full 2.0f              // hundredths off that are the whole colour
#define picture_spot_near 0.5f              // so near is right
#define picture_spot_grid 9
#define picture_spot_turned 30.0f           // degrees turned that are the whole colour
#define picture_spot_facing 10.0f           // so near is right
#define picture_spot_round 0.6f             // the way a place faces is over so much to each side, hundredths

// off is over 0 where ours is nearer
static float3 picture_spot_color(float off, float light) {
    const float t = clampf(fabsf(off) / picture_spot_full, 0, 1);
    const float3 c = float3_lerp(float3_single(0.95f), off > 0 ? (float3) { 0.05f, 0.3f, 1 } : (float3) { 1, 0.45f, 0 }, t);
    return float3_scale(c, 0.35f + 0.65f * light);
}

// the way a view's surface faces at a pixel, by what's round it so many pixels off; 0 where that's not all there. each: a pixel's size
static float3 picture_spot_way(const float* off, int2 size, int x, int y, int round, float each) {
    if (x < round || y < round || x >= size.x - round || y >= size.y - round) {
        return float3_zero;
    }
    const float* at = &off[(size_t) y * size.x + x];
    const float left = at[-round], right = at[round], over = at[-(ptrdiff_t) round * size.x], under = at[(ptrdiff_t) round * size.x], most = each * round * 8;
    // an edge between two forms isn't a slope
    if (!at[0] || !left || !right || !over || !under || fabsf(left - right) > most || fabsf(over - under) > most) {
        return float3_zero;
    }
    return float3_normalize((float3) { (right - left) / (2 * round * each), (over - under) / (2 * round * each), 1 });
}

// what's past its trunk and legs gone
static void picture_no_arms(PictureVoxels* v, const PictureShape* s, int from, int to) {
    for (int x = 0; x < v->side; x++) for (int y = int_max(0, from); y < int_min(to, v->side); y++) {
        if (x < s->rows[y].left || x > s->rows[y].right) {
            memset(&v->grid[((size_t) x * v->side + y) * v->side], 0, v->side);
        }
    }
    free(v->places);
    v->places = NULL;
    v->count = 0;
    picture_voxels_seen(v);
}

static PictureVoxels picture_voxels_copy(const PictureVoxels* from) {
    const size_t cells = (size_t) from->side * from->side * from->side;
    PictureVoxels v = { .side = from->side, .grid = malloc(cells) };
    memcpy(v.grid, from->grid, cells);
    return v;
}

// high: how high they are, of their cube
static void picture_spot_draw(ModelPicture* p, const PictureSpot* spot, PictureLight* lights, const ColorRGBs* colors, float low, float high, const char* name) {
    const int2 size = p->size;
    const size_t pixels = (size_t) size.x * size.y;
    byte* rgb[2] = { malloc(pixels * 3), malloc(pixels * 3) }, *row = malloc(pixels * 12);
    float* off[2] = { malloc(pixels * sizeof(float)), malloc(pixels * sizeof(float)) };
    const float3 look_at = p->look_at;
    const byte look = p->look;
    p->look = model_picture_grey;
    p->look_at = (float3) { low + spot->at * high, spot->tall * high, 0 };
    for (byte j = 0; j < 2; j++) {
        picture_lit_draw(p, &lights[j], colors, spot->angle, rgb[j], off[j]);
    }
    p->look_at = look_at;
    p->look = look;
    const float to_hundredths = 100 / high;
    double sum = 0;
    int both = 0, right = 0, faced = 0, facing = 0;
    const float each = spot->tall * high / size.y;                              // a pixel
    const int round = int_max(1, roundf(picture_spot_round * 0.01f * high / each));
    for (int y = 0; y < size.y; y++) for (int x = 0; x < size.x; x++) {
        const size_t i = (size_t) y * size.x + x;
        const float a = off[0][i], b = off[1][i], light = rgb[a ? 0 : 1][i * 3 + 1] / 255.0f;
        const float by = a && b ? (b - a) * to_hundredths : a ? picture_spot_full : -picture_spot_full;
        const float3 c = a || b ? picture_spot_color(by, light) : float3_single(0.04f);
        if (a && b) {
            sum += fabsf(by);
            both++;
            right += fabsf(by) < picture_spot_near;
        }
        const float3 way = picture_spot_way(off[0], size, x, y, round, each), other = picture_spot_way(off[1], size, x, y, round, each);
        const byte ways = way.z && other.z;
        const float turned = ways ? acosf(clampf(float3_dot(way, other), -1, 1)) * radians_to_degrees : 0;
        faced += ways;
        facing += ways && turned < picture_spot_facing;
        const float3 t = ways ? float3_scale(float3_lerp(float3_single(0.95f), (float3) { 0.9f, 0.05f, 0.1f }, fminf(1, turned / picture_spot_turned)), 0.35f + 0.65f * light) :
            float3_single(a && b ? 0.3f : 0.04f);
        byte* to = row + (size_t) y * size.x * 12;
        memcpy(to + x * 3, rgb[0] + i * 3, 3);
        memcpy(to + (size.x + x) * 3, rgb[1] + i * 3, 3);
        to += (size.x * 2 + x) * 3;
        to[0] = clampf(c.x, 0, 1) * 255;
        to[1] = clampf(c.y, 0, 1) * 255;
        to[2] = clampf(c.z, 0, 1) * 255;
        to += size.x * 3;
        to[0] = clampf(t.x, 0, 1) * 255;
        to[1] = clampf(t.y, 0, 1) * 255;
        to[2] = clampf(t.z, 0, 1) * 255;
    }
    zox_log("[picture] %s: %s, off by %.2f a place, %i in a hundred within %.1f, %i face the same way. Over 0 it's to come in, under 0 out", name, spot->name, sum / int_max(1, both), (int) (100.0f * right / int_max(1, both)), picture_spot_near, (int) (100.0f * facing / int_max(1, faced)));
    // the grid: how high a line is, and how far to the right of the middle its first and last are
    const float half = spot->tall * 50 * size.x / size.y * (picture_spot_grid - 1) / picture_spot_grid;
    zox_log("[picture] %s: %s, each %.1f across from %.1f to %.1f", name, spot->name, half * 2 / (picture_spot_grid - 1), -half, half);
    for (int j = 0; j < picture_spot_grid; j++) {
        char line[picture_spot_grid * 7 + 1] = { 0 };
        for (int i = 0; i < picture_spot_grid; i++) {
            const size_t at = (size_t) ((j + 0.5f) / picture_spot_grid * size.y) * size.x + (int) ((i + 0.5f) / picture_spot_grid * size.x);
            const float a = off[0][at], b = off[1][at];
            char* to = line + strlen(line);
            if (a && b) {
                snprintf(to, 8, " %5.1f ", (b - a) * to_hundredths);
            } else {
                snprintf(to, 8, "%s", a ? "  ours " : b ? " other " : "     . ");
            }
        }
        zox_log("[picture] %s: %5.1f |%s", name, 100 * (spot->at + spot->tall * (0.5f - (j + 0.5f) / picture_spot_grid)), line);
    }
    char path[1200];
    snprintf(path, sizeof(path), "%s/%02i_%s_spot_%s.png", p->out, p->index, name, spot->name);
    zox_save_png(path, row, size.x * 4, size.y);
    for (byte j = 0; j < 2; j++) {
        free(rgb[j]);
        free(off[j]);
    }
    free(row);
}

// file: the other's as it's read, a and b their shapes
static void picture_spots(ModelPicture* p, const PictureVoxels* ours, const PictureVoxels* file, const PictureShape* a, const PictureShape* b, const ColorRGBs* colors, const char* name) {
    const float high = (float) (a->high - a->low) / ours->side, low = (float) a->low / ours->side;
    PictureVoxels two[2] = { picture_voxels_copy(ours),
        picture_voxels_as(file, ours->side, (float) (a->high - a->low) / (b->high - b->low), (float3) { b->x, b->low, b->z }, (float3) { a->x, a->low, a->z }) };
    PictureLight lights[2];
    for (byte j = 0; j < 2; j++) {
        const PictureShape shape = create_picture_shape(&two[j]);
        picture_no_arms(&two[j], &shape, 0, a->chin);
        free(shape.rows);
        lights[j] = create_picture_light(&two[j], p->smooth);
    }
    for (byte i = 0; i < p->spots_count; i++) {
        picture_spot_draw(p, &p->spots[i], lights, colors, low, high, name);
    }
    for (byte j = 0; j < 2; j++) {
        dispose_picture_light(&lights[j]);
        dispose_picture_voxels(&two[j]);
    }
}
