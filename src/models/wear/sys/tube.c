// The cloth a wear node hangs on a body: a tube round the trunk and one round each limb it covers, let fall and settle (fun/drape.c),
//  then what's in it filled. A limb hangs down at rest, so a tube's rows are level
//  - it falls as a coarse sheet first, as coarse on the body at any Character Res. Then a finer one from where that lies, and so on down to the voxels: the coarse one
//    hangs it, the finer ones lay it on the body and fold what's too long
#define tube_row 2              // cells from a row of points to the next, its finest
#define tube_gap 2.6f           // and from a point to the next round it, about
#define tube_steps 30
#define tube_finer_steps 12     // of each sheet after the first
#define tube_finer_most 2       // so many of them
#define tube_rounds 2
#define tube_fall 0.06f         // how far a step pulls it down, of a row
#define tube_keep 0.85f
#define tube_push 0.25f         // how much of a squeeze round it a round puts right: a coarse sheet only bunches
#define tube_finer_push 0.7f    // a finer one folds
#define tube_most 72            // points round its first
#define tube_finest (tube_most << tube_finer_most)
#define tube_folds 4            // the most of them on one
#define tube_fold_round 1.7f    // how far a fold runs each way round it (radians), and falls as it goes (blueprint voxels a radian)
#define tube_fold_down 1.7f
#define tube_pending 254        // a cell filled, whose it is not told yet

// where cloth gathers a fold stands out: a short ridge, slanting round it, gone at its ends
typedef struct {
    float y, angle, down;
} tube_fold;

typedef struct {
    byte parts[wear_entries_max + 1];   // which entries (+ 1) it's round
    int3 low, high;                     // their covered flesh's box
    int top, bottom;                    // its rows, high first
    int held;                           // so many of its lowest rows are held tight (an edge node's hold)
    int beside;                         // its twin limb's side starts at this x, times 4 (wear_drape): none of it there. 0 no twin
    int hollow;                         // under this row it's only a shell: nothing of its own is in it
    int around, rows, row;              // its sheet's points round it, its rows, cells from one to the next
    tube_fold folds[tube_folds];
    int folds_count;
    byte threads;                       // its threads are told (wear_grid's): it's woven, or has stitches
} wear_tube;

// how wide a row of flesh is each way from c, 0 none of it
static byte tube_outline(const wear_grid* g, const wear_tube* t, int y, const float2* ways, float2* middle, float* wide) {
    float2 sum = { 0, 0 };
    int count = 0;
    for (int i = 0; i < t->around; i++) {
        wide[i] = -1000;
    }
    for (int x = t->low.x; x <= t->high.x; x++)
    for (int z = t->low.z; z <= t->high.z; z++) {
        if (t->parts[g->flesh[wear_at(g, (int3) { x, y, z })]]) {
            sum = (float2) { sum.x + x, sum.y + z };
            count++;
        }
    }
    if (!count) {
        return 0;
    }
    *middle = (float2) { sum.x / count, sum.y / count };
    for (int x = t->low.x; x <= t->high.x; x++)
    for (int z = t->low.z; z <= t->high.z; z++) {
        if (t->parts[g->flesh[wear_at(g, (int3) { x, y, z })]]) {
            for (int i = 0; i < t->around; i++) {
                wide[i] = float_max(wide[i], (x - middle->x) * ways[i].x + (z - middle->y) * ways[i].y);
            }
        }
    }
    return 1;
}

static void tube_link(drape_sheet* s, int a, int b, float length, float pull, float push) {
    s->links[s->links_count++] = (drape_link) { a, b, length, pull, push };
}

// which way each point round it is from its middle
static void tube_ways(int around, float2* ways) {
    for (int i = 0; i < around; i++) {
        const float angle = 2 * (float) M_PI * i / around;
        ways[i] = (float2) { cosf(angle), sinf(angle) };
    }
}

static inline int tube_row_at(const wear_tube* t, int r) {
    return int_max(t->bottom, t->top - r * t->row);
}

static inline int tube_rows(const wear_tube* t) {
    return (t->top - t->bottom + t->row - 1) / t->row + 1;
}

// what holds its points together, rounds how long each row is round
static void tube_links(const wear_tube* t, const wear_look* look, const float* rounds, float push, drape_sheet* s) {
    const int n = t->around;
    s->links = calloc(t->rows * n * 5 + 1, sizeof(drape_link));
    for (int r = 0; r < t->rows; r++)
    for (int i = 0; i < n; i++) {
        const int p = r * n + i;
        tube_link(s, p, r * n + (i + 1) % n, rounds[r] / n, 1, push);
        if (r) {
            tube_link(s, p, p - n, tube_row_at(t, r - 1) - tube_row_at(t, r), 1, 0.5f);
        }
        if (r > 1 && look->stiff > 0) {
            tube_link(s, p, p - 2 * n, tube_row_at(t, r - 2) - tube_row_at(t, r), look->stiff, look->stiff);
        }
        if (look->stiff > 0) {
            tube_link(s, p, r * n + (i + 2) % n, 2 * rounds[r] / n * cosf((float) M_PI / n), look->stiff, look->stiff);
        }
    }
}

// its points: each row as wide as the flesh in it, as long round as the widest over it by fall (a sleeve is cut as one tube)
static void tube_sheet(const wear_grid* g, const wear_tube* t, const wear_look* look, float off, float* rounds, drape_sheet* s) {
    const int n = t->around;
    s->points_count = t->rows * n;
    s->points = calloc(s->points_count + 1, sizeof(drape_point));
    float2 ways[tube_finest];
    float wide[tube_finest], round = 0;
    const int loose = t->bottom + t->held;
    float2 middle = { (t->low.x + t->high.x) * 0.5f, (t->low.z + t->high.z) * 0.5f };
    const float flare = t->hollow ? (float) wear_reach(look->flare) / int_max(1, t->hollow - t->bottom) : 0;     // (a cell down, under the hips)
    tube_ways(n, ways);
    memset(wide, 0, sizeof(wide));
    for (int r = 0; r < t->rows; r++) {
        const int y = tube_row_at(t, r);
        // (gathered where it's held, a voxel off the skin)
        const byte held = !r || y < loose;
        const float out = y < loose ? float_min(off, wear_reach(1) + 0.45f) : off;
        float own[tube_finest], around = 0;
        if (y >= 0 && y < g->size.y && tube_outline(g, t, y, ways, &middle, own)) {
            memcpy(wide, own, n * sizeof(float));
        }
        for (int i = 0; i < n; i++) {
            around += (wide[i] + out) * 2 * (float) M_PI / n;     // (Cauchy: as long round as its widths' mean)
        }
        const float further = flare * int_max(0, t->hollow - y);
        round = y < loose ? around : float_max(around, float_lerp(around, round, look->fall));
        rounds[r] = round + 2 * (float) M_PI * further;
        for (int i = 0; i < n; i++) {
            const float far = wide[i] + out + further;
            const float3 at = { middle.x + ways[i].x * far, y, middle.y + ways[i].y * far };
            s->points[r * n + i] = (drape_point) { at, at, held };
        }
    }
    tube_links(t, look, rounds, tube_push, s);
}

// twice as many points round it and rows, between those it has, none of them in the body
static void tube_finer(wear_tube* t, const wear_look* look, const drape_field* body, float off, float* rounds, drape_sheet* s) {
    const wear_tube from = *t;
    drape_sheet fine = { 0 };
    t->around *= 2;
    t->row /= 2;
    t->rows = tube_rows(t);
    fine.points_count = t->rows * t->around;
    fine.points = calloc(fine.points_count + 1, sizeof(drape_point));
    float* before = malloc(from.rows * sizeof(float));
    memcpy(before, rounds, from.rows * sizeof(float));
    const int n = from.around;
    for (int r = 0; r < t->rows; r++) {
        const int over = int_min(r / 2, from.rows - 1), under = int_min(over + 1, from.rows - 1), y = tube_row_at(t, r);
        const int high = tube_row_at(&from, over), low = tube_row_at(&from, under);
        const float share = high > low ? (high - y) / (float) (high - low) : 0;
        rounds[r] = float_lerp(before[over], before[under], share);
        const byte held = !r || y < t->bottom + t->held;
        const float out = y < t->bottom + t->held ? float_min(off, wear_reach(1) + 0.45f) : off;
        for (int i = 0; i < t->around; i++) {
            float3 at[2];
            for (byte k = 0; k < 2; k++) {
                const drape_point* row = &s->points[(k ? under : over) * n];
                const int j = i / 2;
                at[k] = row[j].at;
                if (i & 1) {        // (on the curve through the two by it and the two past those)
                    const float3 near = float3_add(row[j].at, row[(j + 1) % n].at), past = float3_add(row[(j + n - 1) % n].at, row[(j + 2) % n].at);
                    at[k] = float3_sub(float3_scale(near, 0.5625f), float3_scale(past, 0.0625f));
                }
            }
            const float3 p = drape_out(body, float3_lerp(at[0], at[1], share), out);
            fine.points[r * t->around + i] = (drape_point) { p, p, held };
        }
    }
    free(before);
    free(s->points);
    free(s->links);
    *s = fine;
    tube_links(t, look, rounds, tube_finer_push, s);
}

// where column i of it is at row y
static float2 tube_at(const wear_tube* t, const drape_sheet* s, int i, int y) {
    const drape_point* over = &s->points[i];
    for (int r = 1; r < t->rows; r++) {
        const drape_point* under = &s->points[r * t->around + i];
        if (under->at.y <= y && over->at.y > under->at.y) {
            const float share = clampf((over->at.y - y) / (over->at.y - under->at.y), 0, 1);
            return (float2) { float_lerp(over->at.x, under->at.x, share), float_lerp(over->at.z, under->at.z, share) };
        }
        over = under;
    }
    return (float2) { over->at.x, over->at.z };
}

// how far out its folds are at angle in row y, 1 at a ridge's middle
static float tube_folded(const wear_tube* t, float angle, float y) {
    const float unit = float_max(1, wear_reach(1));
    float out = 0;
    for (int i = 0; i < t->folds_count; i++) {
        const tube_fold* f = &t->folds[i];
        const float round = remainderf(angle - f->angle, 2 * (float) M_PI);
        const float off = fabsf(y - f->y + round * f->down * unit) / unit;
        out = float_max(out, float_min(1, 2 * (1 - fabsf(round) / tube_fold_round)) * float_max(0, 1.5f - off));
    }
    return float_min(1, out);
}

// which thread is nearest a cell, 1 to 4 and round again: as many fours as fit, so the last meets the first. Its points were set out evenly by angle, so it's near its own
static byte tube_thread(const float2* ring, int n, int fours, float2 middle, float2 p) {
    const int from = (int) lroundf(atan2f(p.y - middle.y, p.x - middle.x) * n / (2 * (float) M_PI)) + n;
    int near = 0;
    float least = FLT_MAX;
    for (int k = from - n / 8; k <= from + n / 8; k++) {
        const int i = k % n;
        const float x = ring[i].x - p.x, z = ring[i].y - p.y, away = x * x + z * z;
        if (away < least) {
            least = away;
            near = i;
        }
    }
    // (how far on to the next point, or back to the one before)
    const float2 a = ring[(near + n - 1) % n], b = ring[(near + 1) % n];
    const float x = b.x - a.x, z = b.y - a.y, long2 = x * x + z * z;
    const float on = long2 > 0 ? clampf(((p.x - ring[near].x) * x + (p.y - ring[near].y) * z) / long2 * 2, -0.5f, 0.5f) : 0;
    return 1 + (int) ((near + on + n) * fours * 4 / n) % 4;
}

// a thread of it shows there: twill's slant up it, knit's stand in columns of v's, a rib's go straight down
static byte tube_woven(byte weave, int thread, int row) {
    switch (weave) {
        case wear_twill: return (thread + row) % 4 == 0;
        case wear_knit: return (row + int_min(thread, 3 - thread)) % 3 == 0;
        case wear_rib: return thread == 0;
        default: return 0;
    }
}

// the cells of a level in a ring, 1 each, by x then z. Cloth that folds back over itself goes round some of them twice: still in it
static void tube_level(const wear_grid* g, const float2* ring, int n, byte* level) {
    const int wide = g->size.x, deep = g->size.z;
    memset(level, 0, (size_t) wide * deep);
    for (int i = 0, j = n - 1; i < n; j = i++) {
        // (each side of it goes round the cells on its low x, one way or the other)
        const signed char round = ring[i].y < ring[j].y ? 1 : -1;
        const float low = float_min(ring[i].y, ring[j].y), high = float_max(ring[i].y, ring[j].y);
        for (int z = int_max(0, (int) ceilf(low)); z < deep && z < high; z++) {
            const int x = (int) ceilf((ring[j].x - ring[i].x) * (z - ring[i].y) / (ring[j].y - ring[i].y) + ring[i].x) - 1;
            if (x >= 0) {
                level[int_min(x, wide - 1) * deep + z] += round;
            }
        }
    }
    for (int i = (wide - 1) * deep - 1; i >= 0; i--) {
        level[i] += level[i + deep];
    }
}

// the cells an arm is at or right by (the hand on it too), 1 each: what hangs goes round it on its inside, still closed
static byte* tube_arms(const wear_grid* g) {
    byte arms[wear_entries_max + 1] = { 0 };
    for (int i = 0; i < g->body->count; i++) {
        arms[i + 1] = wear_by_arm(g->body, i);
    }
    byte* by = calloc((size_t) g->size.x * g->size.y * g->size.z + 1, 1);
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        for (byte n = 0; n < 27 && arms[g->flesh[wear_at(g, p)]]; n++) {
            const int3 q = { p.x + n / 9 - 1, p.y + n / 3 % 3 - 1, p.z + n % 3 - 1 };
            if (wear_inside(g, q)) {
                by[wear_at(g, q)] = 1;
            }
        }
    }
    return by;
}

// each cell in it is marked, but flesh and cloth there already
static void tube_fill(wear_grid* g, const wear_tube* t, const drape_sheet* s, int folds, byte weave) {
    float2 ring[tube_finest], ways[tube_finest];
    byte* level = malloc((size_t) g->size.x * g->size.z);
    byte* over = calloc((size_t) g->size.x * g->size.z, 1);      // the row over it
    byte* arms = t->hollow ? tube_arms(g) : NULL;
    const int wide = wear_thread_wide();
    const int fours = int_max(1, (int) lroundf((t->high.x - t->low.x + t->high.z - t->low.z + 4) * (float) M_PI * 0.5f / (4 * wide)));
    tube_ways(t->around, ways);
    const float unit = float_max(1, wear_reach(1));
    const int side = 2 * (t->low.x + t->high.x) - t->beside;
    for (int y = int_min(t->top, g->size.y - 1); y >= int_max(0, t->bottom); y--) {
        float2 middle = { 0, 0 };
        for (int i = 0; i < t->around; i++) {
            ring[i] = tube_at(t, s, i, y);
            const float angle = 2 * (float) M_PI * i / t->around, out = folds * tube_folded(t, angle, y);
            ring[i] = (float2) { ring[i].x + ways[i].x * out, ring[i].y + ways[i].y * out };
            middle = (float2) { middle.x + ring[i].x / t->around, middle.y + ring[i].y / t->around };
        }
        tube_level(g, ring, t->around, level);
        const int deep = g->size.z;
        for (int i = 0; i < g->size.x * deep && y < t->hollow; i++) {
            level[i] = level[i] && !arms[wear_at(g, (int3) { i / deep, y, i % deep })];
        }
        for (int x = 0; x < g->size.x; x++)
        for (int z = 0; z < deep; z++) {
            const int at = wear_at(g, (int3) { x, y, z }), i = x * deep + z;
            if (!level[i] || g->flesh[at] || (t->beside && (4 * x - t->beside) * side <= 0)) {
                continue;
            }
            const byte edge = !x || !z || x == g->size.x - 1 || z == deep - 1 || !level[i - deep] || !level[i + deep] || !level[i - 1] || !level[i + 1];
            g->threads[at] = t->threads && (edge || !over[i]) ? tube_thread(ring, t->around, fours, middle, (float2) { x, z }) : 0;
            g->shaded[at] = g->threads[at] && tube_woven(weave, g->threads[at] - 1, y / wide) ? 2 : 0;
            // (a shell's cells meet by their sides, its corners in it too)
            const byte shell = edge || !level[i - deep - 1] || !level[i - deep + 1] || !level[i + deep - 1] || !level[i + deep + 1];
            if (!g->cloth[at] && (y >= t->hollow || shell)) {
                g->cloth[at] = tube_pending;
                if (edge && folds && tube_folded(t, atan2f(z - middle.y, x - middle.x), y + 1.5f * unit) > 0.5f) {
                    g->shaded[at] = 1;
                }
            }
        }
        byte* last = over;
        over = level;
        level = last;
    }
    free(arms);
    free(over);
    free(level);
}

// the marked cells are each its nearest part's of its own
static void tube_share(wear_grid* g, const wear_tube* t) {
    const int cells = g->size.x * g->size.y * g->size.z;
    int* queue = malloc((cells + 1) * sizeof(int));
    byte* from = calloc(cells + 1, 1);
    int head = 0, tail = 0;
    for (int i = 0; i < cells; i++) {
        const byte part = g->cloth[i] ? g->cloth[i] : g->flesh[i];
        if (part && part != tube_pending && t->parts[part] && !(t->hollow && wear_part(g->body->slots[part - 1]) == wear_leg)) {
            from[i] = part;
            queue[tail++] = i;
        }
    }
    static const byte ways[6] = { 0, 1, 4, 5, 2, 3 };       // (across before down)
    while (head < tail) {
        const int i = queue[head++];
        const int3 p = { i / (g->size.y * g->size.z), i / g->size.z % g->size.y, i % g->size.z };
        for (byte w = 0; w < 6; w++) {
            const int3 q = int3_add(p, get_direction_int3(ways[w]));
            const int j = wear_inside(g, q) ? wear_at(g, q) : i;
            if (g->cloth[j] == tube_pending) {
                g->cloth[j] = from[j] = from[i];
                queue[tail++] = j;
            }
        }
    }
    for (int i = 0; i < cells; i++) {
        g->cloth[i] = g->cloth[i] == tube_pending ? 0 : g->cloth[i];
    }
    free(queue);
    free(from);
}

// the box of the flesh it covers, 0 if there's none
static byte tube_box(const wear_grid* g, wear_tube* t) {
    t->low = int3_single(wear_no_end);
    t->high = int3_single(-1);
    int3 p;
    for (p.x = 0; p.x < g->size.x; p.x++)
    for (p.y = 0; p.y < g->size.y; p.y++)
    for (p.z = 0; p.z < g->size.z; p.z++) {
        const byte part = g->flesh[wear_at(g, p)];
        if (part && t->parts[part] && wear_covers(g, part, p.y)) {
            t->low = int3_min_each(t->low, p);
            t->high = int3_max_each(t->high, p);
        }
    }
    return t->high.y >= 0;
}

static void tube_hang(wear_grid* g, wear_tube* t, const wear_look* look) {
    if (!tube_box(g, t)) {
        return;
    }
    int3 p;
    t->top = t->high.y;
    t->bottom = t->low.y;
    if (t->top - t->bottom < tube_row) {
        return;
    }
    const float off = wear_reach(look->loose) + 0.45f;
    const int across = t->high.x - t->low.x + t->high.z - t->low.z + 4;
    byte finer = 0;
    while (finer < tube_finer_most && (2 << finer) <= wear_reach(1)) {
        finer++;
    }
    t->row = tube_row << finer;
    t->around = int_clamp((int) (across * (float) M_PI * 0.5f / (tube_gap * (1 << finer))), 12, tube_most);
    t->rows = tube_rows(t);
    // what's in its way: its own parts' flesh, all of it
    const int room = (int) ceilf(off) + wear_reach(look->flare) + 2;
    drape_field field = { .from = { t->low.x - room, t->bottom - room, t->low.z - room } };
    field.size = int3_add(int3_sub((int3) { t->high.x + room, t->top + room, t->high.z + room }, field.from), int3_one);
    byte* in = calloc((size_t) field.size.x * field.size.y * field.size.z + 1, 1);
    for (p.x = 0; p.x < field.size.x; p.x++)
    for (p.y = 0; p.y < field.size.y; p.y++)
    for (p.z = 0; p.z < field.size.z; p.z++) {
        const int3 q = int3_add(p, field.from);
        in[(p.x * field.size.y + p.y) * field.size.z + p.z] = wear_inside(g, q) && t->parts[g->flesh[wear_at(g, q)]];
    }
    drape_field_make(&field, in);
    free(in);
    drape_sheet sheet = { 0 };
    float* rounds = malloc(((t->top - t->bottom) / tube_row + 2) * sizeof(float));
    tube_sheet(g, t, look, off, rounds, &sheet);
    for (byte level = 0; level <= finer; level++) {
        if (level) {
            tube_finer(t, look, &field, off, rounds, &sheet);
        }
        for (byte i = 0; i < (level ? tube_finer_steps : tube_steps); i++) {
            drape_step(&sheet, &field, off, (float3) { 0, -tube_fall * t->row, 0 }, tube_keep, tube_rounds);
        }
    }
    free(rounds);
    tube_fill(g, t, &sheet, wear_reach(look->folds), look->weave);
    tube_share(g, t);
    free(field.apart);
    free(sheet.points);
    free(sheet.links);
}

static void tube_fold_add(wear_tube* t, float y, float angle, float down) {
    if (t->folds_count < tube_folds) {
        t->folds[t->folds_count++] = (tube_fold) { y, angle, down };
    }
}

// a limb's: two where a part of it hangs from another (an elbow, a knee), one more at its very end where that rests on something (a leg's
//  on the shoe). mirror: -1 on the other side, both sides alike
static void tube_limb_folds(const wear_grid* g, wear_tube* t, int limb, byte leg, float mirror) {
    const wear_body* body = g->body;
    const float unit = float_max(1, wear_reach(1)), ahead = (float) M_PI * 0.5f, out = mirror > 0 ? 0 : (float) M_PI;
    int end = wear_no_end;
    for (int k = 0; k < body->count; k++) {
        if (!t->parts[k + 1]) {
            continue;
        }
        end = int_min(end, body->at[k].y);
        const int next = body->at[k].y;         // (a shoulder and its arm are one)
        if (k == limb && !leg) {
            continue;
        }
        for (int j = 0; j < body->count; j++) {
            if (t->parts[j + 1] && body->parents[j] == k + 1) {
                // (an elbow closes ahead, a knee behind)
                tube_fold_add(t, next + 2 * unit, leg ? -ahead : ahead, mirror * tube_fold_down);
                tube_fold_add(t, next - 2 * unit, out, -mirror * tube_fold_down);
            }
        }
    }
    if (leg && end >= t->low.y) {
        tube_fold_add(t, end + 4 * unit, ahead, mirror * tube_fold_down * 0.6f);
    }
}

// round a limb, all its parts in one
static wear_tube wear_limb_tube(const wear_grid* g, int limb) {
    wear_tube t = { 0 };
    for (int k = 0; k < g->body->count; k++) {
        t.parts[k + 1] = wear_limb(g->body, k) == limb && g->low[k] <= g->high[k];
    }
    return t;
}

// round the trunk (and both legs, joined), then each limb it covers
static void wear_drape(wear_grid* g, const StackRun* s, const wear_look* look, byte hips) {
    const wear_body* body = g->body;
    const byte threads = look->weave || wear_stitched(s);
    wear_tube trunk = { .threads = threads, .hollow = hips ? wear_hang_top(body, hips) : 0, .held = wear_held(s, wear_chest) };
    byte trunk_any = 0;
    for (int i = 0; i < body->count; i++) {
        const byte part = wear_part(body->slots[i]);
        const byte in = part == wear_chest || part == wear_hips || (part == wear_leg && look->joined);
        trunk.parts[i + 1] = in && g->low[i] <= g->high[i];
        trunk_any |= trunk.parts[i + 1];
    }
    if (trunk_any) {
        // under each arm, down and ahead from where it hangs
        for (int i = 0; i < body->count; i++) {
            if (wear_part(body->slots[i]) == wear_arm && wear_limb(body, i) == i) {
                const byte left = 2 * body->at[i].x < g->size.x;
                tube_fold_add(&trunk, body->at[i].y - 2 * wear_reach(1), left ? (float) M_PI * 0.8f : (float) M_PI * 0.2f, left ? -tube_fold_down : tube_fold_down);
            }
        }
        tube_hang(g, &trunk, look);
    }
    for (int i = 0; i < body->count; i++) {
        const byte part = wear_part(body->slots[i]);
        if (wear_limb(body, i) != i || !(part == wear_arm || (part == wear_leg && !look->joined))) {
            continue;
        }
        wear_tube limb = wear_limb_tube(g, i);
        limb.held = wear_held(s, part);
        limb.threads = threads;
        if (!tube_box(g, &limb)) {
            continue;
        }
        tube_limb_folds(g, &limb, i, part == wear_leg, 2 * body->at[i].x < g->size.x ? -1 : 1);
        // two legs share what's between them evenly, a straight gap down it
        for (int k = 0; k < body->count && part == wear_leg; k++) {
            wear_tube twin = wear_limb_tube(g, k);
            if (k != i && wear_limb(body, k) == k && wear_part(body->slots[k]) == part && tube_box(g, &twin)) {
                limb.beside = limb.low.x + limb.high.x + twin.low.x + twin.high.x;
            }
        }
        tube_hang(g, &limb, look);
    }
}
