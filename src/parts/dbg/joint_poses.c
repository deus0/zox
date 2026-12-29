// a body in every way its joints go, skin_body.c looking it over: the poses are its joints' own, each one's axis, limits and
//  cone, so a body of any limbs is covered
//  - each joint alone: a hinge to both its ends, a ball to the edge of its cone eight ways and to both ends of its twist, in
//    steps, then the angle its fault begins at between two of them
//  - then together: each limb with all its joints at their ends, the limbs of both sides in, out, forward and back, and
//    seeded poses with every joint anywhere in its range
#define joint_steps 4           // to an end
#define joint_finds 4           // halvings to where a fault begins
#define joint_ways 8            // round a ball's cone
#define joint_seeded 32
#define joint_picture 400       // pixels a side
#define joint_words 200

typedef struct {
    skin_body* body;
    const char* name;       // the body's, in words
    const char* out;        // a folder for its pictures, none with NULL
    int pictures;
    int faults;             // poses with one
    int poses;
    int torn, cracked, skin, inside, crossed;      // all poses' together
} joint_run;

// a joint turned a share of the way to an end: a hinge's 0 or 1, a ball's ways round its cone, then its twist's two
static float4 joint_turn(const skin_body* b, byte k, byte way, float share, float* degrees) {
    const float3 axis = b->axes[k];
    const byte hinge = b->joints[k] == skin_joint_hinge;
    float4 turn;
    float angle;
    if (hinge || way >= joint_ways) {
        angle = ((hinge ? way : way - joint_ways) ? b->limits[k].y : b->limits[k].x) * share;
        turn = quaternion_from_axis_angle(axis, angle);
    } else {
        angle = float_min(b->cones[k], (float) M_PI) * share;
        const float3 other = fabsf(axis.x) < 0.7f ? (float3) { 1, 0, 0 } : (float3) { 0, 0, 1 };
        const float3 u = float3_normalize(float3_cross(axis, other)), v = float3_cross(axis, u);
        const float round = way * 2 * (float) M_PI / joint_ways;
        turn = quaternion_from_axis_angle(float3_add(float3_scale(u, cosf(round)), float3_scale(v, sinf(round))), angle);
    }
    *degrees = angle * 180 / (float) M_PI;
    return turn;
}

static inline byte joint_turns(const skin_body* b, byte k) {
    return b->joints[k] == skin_joint_hinge ? 2 : b->joints[k] == skin_joint_ball ? joint_ways + 2 : 0;
}

// which way it goes: where a swing takes the limb, else a bend or a twist
static void joint_way_name(const skin_body* b, byte k, byte way, char* name, int size) {
    if (b->joints[k] == skin_joint_hinge || way >= joint_ways) {
        snprintf(name, size, "%s", b->joints[k] == skin_joint_hinge ? "bent" : "twisted");
        return;
    }
    float degrees;
    const float3 to = float3_sub(float4_rotate_float3(joint_turn(b, k, way, 0.1f, &degrees), b->axes[k]), b->axes[k]);
    const float most = float_max(fabsf(to.x), float_max(fabsf(to.y), fabsf(to.z))) * 0.5f;
    snprintf(name, size, "%s%s%s", fabsf(to.z) > most ? to.z > 0 ? "forward " : "back " : "", fabsf(to.y) > most ? to.y > 0 ? "up " : "down " : "",
        fabsf(to.x) > most ? (to.x > 0) == (b->pivots[k].x > 0) ? "out" : "in" : "");
}

static void joint_rest(skin_body* b) {
    for (int k = 0; k < b->count; k++) {
        b->turns[k] = quaternion_identity;
    }
}

static int joint_pose(joint_run* run, skin_found* found) {
    skin_body_pose(run->body, found, 0);
    run->poses++;
    run->faults += skin_found_count(found) > 0;
    run->torn += found->torn;
    run->cracked += found->cracked;
    run->skin += found->skin;
    run->inside += found->inside;
    run->crossed += found->crossed;
    return skin_found_count(found);
}

// the pose it's in: marked, painted by bone, plain
static void joint_draw(joint_run* run, const skin_found* found, const char* what) {
    if (!run->out) {
        return;
    }
    static const byte looks[] = { skin_draw_marked, skin_draw_bones, skin_draw_plain };
    const int2 size = { joint_picture * (int) sizeof(looks), joint_picture };
    byte* rgb = malloc((size_t) size.x * size.y * 3);
    for (byte i = 0; i < sizeof(looks); i++) {
        skin_body_draw(run->body, found->side, looks[i], rgb, size, i, joint_picture);
    }
    char path[400];
    snprintf(path, sizeof(path), "%s/joint_%s_%02i_%s.png", run->out, run->name, run->pictures++, what);
    for (char* c = path + strlen(run->out); *c; c++) {
        *c = *c == ' ' ? '_' : *c;
    }
    zox_save_png(path, rgb, size.x, size.y);
    free(rgb);
}

// a joint alone, every way it goes: where its first fault begins, its worst in words and in a picture
static void joint_alone(joint_run* run, byte k) {
    skin_body* b = run->body;
    int worst = -1;
    byte worst_way = 0;
    float worst_share = 1, first = 1000, degrees = 0;
    char way_name[40] = "", worst_name[40], words[joint_words];
    skin_found found;
    for (byte way = 0; way < joint_turns(b, k); way++) {
        float clean = 0;
        byte begun = 0;
        for (byte step = 1; step <= joint_steps; step++) {
            const float share = step / (float) joint_steps;
            b->turns[k] = joint_turn(b, k, way, share, &degrees);
            const int wrong = joint_pose(run, &found);
            if (wrong > worst || (wrong == worst && way == worst_way)) {
                worst = wrong;
                worst_way = way;
                worst_share = share;
            }
            if (begun || !wrong) {
                clean = begun ? clean : share;
                continue;
            }
            begun = 1;
            float low = clean, high = share;
            for (byte n = 0; n < joint_finds; n++) {
                const float middle = (low + high) * 0.5f;
                b->turns[k] = joint_turn(b, k, way, middle, &degrees);
                skin_body_pose(b, &found, 0);
                *(skin_found_count(&found) ? &high : &low) = middle;
            }
            joint_turn(b, k, way, high, &degrees);
            if (fabsf(degrees) < fabsf(first)) {
                first = degrees;
                joint_way_name(b, k, way, way_name, sizeof(way_name));
            }
        }
    }
    b->turns[k] = joint_turn(b, k, worst_way, worst_share, &degrees);
    skin_body_pose(b, &found, 0);
    if (worst > 0) {
        joint_way_name(b, k, worst_way, worst_name, sizeof(worst_name));
        skin_found_words(b, &found, words, sizeof(words));
        zox_log("[view_character] %s: %s past %.0f %s, at worst %.0f %s: %s", run->name, b->names[k], first, way_name, degrees, worst_name, words);
    }
    if (worst > 0 || !strstr(b->names[k], "finger")) {
        joint_draw(run, &found, b->names[k]);
    }
    b->turns[k] = quaternion_identity;
}

static byte joint_under(const skin_body* b, byte k, byte limb) {
    for (byte n = 0; k < b->count && n < 64; n++) {
        if (k == limb) {
            return 1;
        }
        k = b->parents[k];
    }
    return 0;
}

// the worst of many poses of joints together
typedef struct { float4 turns[256]; int worst; char name[60]; } joint_worst;

static void joint_together(joint_run* run, joint_worst* worst, const char* name) {
    skin_found found;
    const int wrong = joint_pose(run, &found);
    if (wrong > worst->worst) {
        worst->worst = wrong;
        memcpy(worst->turns, run->body->turns, sizeof(worst->turns));
        snprintf(worst->name, sizeof(worst->name), "%s", name);
    }
    joint_rest(run->body);
}

static void joint_together_end(joint_run* run, joint_worst* worst, const char* kind) {
    skin_found found;
    char words[joint_words];
    if (worst->worst > 0) {
        memcpy(run->body->turns, worst->turns, sizeof(worst->turns));
        skin_body_pose(run->body, &found, 0);
        skin_found_words(run->body, &found, words, sizeof(words));
        zox_log("[view_character] %s: %s, at worst %s: %s", run->name, kind, worst->name, words);
        joint_draw(run, &found, kind);
        joint_rest(run->body);
    }
    worst->worst = 0;
}

// each limb (hung from a bone that has others) with all its joints at an end
static void joint_limbs(joint_run* run, joint_worst* worst) {
    skin_body* b = run->body;
    char name[60];
    float degrees;
    for (int limb = 0; limb < b->count; limb++) {
        int beside = 0;
        for (int k = 0; k < b->count; k++) {
            beside += b->parents[k] == b->parents[limb];
        }
        if (!b->joints[limb] || beside < 2 || b->parents[limb] >= b->count || strstr(b->names[limb], "finger")) {
            continue;
        }
        for (byte way = 0; way < joint_ways + 2; way++) {
            for (int k = 0; k < b->count; k++) {
                if (b->joints[k] && joint_under(b, k, limb)) {
                    b->turns[k] = joint_turn(b, k, way % joint_turns(b, k), 1, &degrees);
                }
            }
            snprintf(name, sizeof(name), "all from the %s, way %i", b->names[limb], way);
            joint_together(run, worst, name);
        }
    }
    joint_together_end(run, worst, "a limb at its ends");
}

// the limbs of both sides swung alike: against the body, across it, wide, forward and back
static void joint_pairs(joint_run* run, joint_worst* worst) {
    static const struct { const char* name; float3 to; } sides[] = { { "in", { -1, 0, 0 } }, { "out", { 1, 0, 0 } },
        { "forward", { 0, 0, 1 } }, { "back", { 0, 0, -1 } }, { "forward and in", { -1, 0, 1 } }, { "back and in", { -1, 0, -1 } } };
    skin_body* b = run->body;
    char name[60];
    for (int limb = 0; limb < b->count; limb++) {
        if (b->joints[limb] != skin_joint_ball || strncmp(b->names[limb], "left ", 5)) {
            continue;
        }
        int other = 0;
        while (other < b->count && (strncmp(b->names[other], "right ", 6) || strcmp(b->names[other] + 6, b->names[limb] + 5))) {
            other++;
        }
        for (byte s = 0; s < sizeof(sides) / sizeof(*sides) && other < b->count; s++)
        for (byte step = 1; step <= joint_steps; step++) {
            const int both[2] = { limb, other };
            for (byte n = 0; n < 2; n++) {
                const float3 round = float3_cross(b->axes[both[n]], (float3) { n ? -sides[s].to.x : sides[s].to.x, 0, sides[s].to.z });
                if (float3_length(round) > 0.01f) {
                    b->turns[both[n]] = quaternion_from_axis_angle(float3_normalize(round), b->cones[both[n]] * step / joint_steps);
                }
            }
            snprintf(name, sizeof(name), "%ss %s by %.0f", b->names[limb] + 5, sides[s].name, b->cones[limb] * step / joint_steps * 180 / M_PI);
            joint_together(run, worst, name);
        }
    }
    joint_together_end(run, worst, "both sides");
}

static void joint_anywhere(joint_run* run, joint_worst* worst) {
    skin_body* b = run->body;
    char name[60];
    float degrees;
    for (int n = 0; n < joint_seeded; n++) {
        for (int k = 0; k < b->count; k++) {
            const uint seed = (n + 1) * 7919 + k * 104729;
            const byte ways = b->joints[k] == skin_joint_hinge ? 2 : joint_ways;
            if (b->joints[k]) {
                b->turns[k] = joint_turn(b, k, seed_range(seed, 0, ways) % ways, seed_range(seed + 1, 0, 100) / 100.0f, &degrees);
            }
        }
        snprintf(name, sizeof(name), "seed %i", n);
        joint_together(run, worst, name);
    }
    joint_together_end(run, worst, "every joint anywhere");
}

// the joints with the most, in words
static void joint_counts_words(const skin_body* b, int* counts, char* words, int size) {
    int at = 0;
    words[0] = 0;
    for (byte n = 0; n < 16 && at < size; n++) {
        int best = 0;
        for (int k = 1; k < b->count; k++) {
            best = counts[k] > counts[best] ? k : best;
        }
        if (!counts[best]) {
            break;
        }
        at += snprintf(words + at, size - at, " %s %i", b->names[best], counts[best]);
        counts[best] = 0;
    }
}

// which joints move each cloth's voxels, and those in pieces cut off from the rest of it, which part from it as it moves
static void joint_cloths(const joint_run* run) {
    const skin_body* b = run->body;
    const int count = b->length * b->length * b->length;
    char words[joint_words * 2];
    int moves[256] = { 0 };
    const int loose = skin_body_pieces(b, 0, moves);
    if (loose) {
        joint_counts_words(b, moves, words, sizeof(words));
        zox_log("[view_character] %s: %i voxels loose from the body, with:%s", run->name, loose, words);
    }
    for (int j = 1; j < 256; j++) {
        int all = 0;
        memset(moves, 0, sizeof(moves));
        for (int i = 0; i < count; i++) {
            if (b->bones_grid[i] != 255 && b->cloths[i] == j) {
                moves[b->bones_grid[i]]++;
                all++;
            }
        }
        if (!all) {
            continue;
        }
        joint_counts_words(b, moves, words, sizeof(words));
        zox_log("[view_character] %s: %s's %i voxels move with:%s", run->name, b->cloth_names[j], all, words);
        memset(moves, 0, sizeof(moves));
        const int cut = skin_body_pieces(b, j, moves);
        if (cut) {
            joint_counts_words(b, moves, words, sizeof(words));
            zox_log("[view_character] %s: %s has %i voxels cut off from the rest of it, with:%s", run->name, b->cloth_names[j], cut, words);
        }
    }
}

// a body through all of them, in the log and, with a folder, in pictures
void joint_poses_run(joint_run* run) {
    skin_body* b = run->body;
    skin_found found;
    char words[joint_words];
    joint_rest(b);
    skin_body_pose(b, &found, 1);
    skin_found_words(b, &found, words, sizeof(words));
    zox_log("[view_character] %s: at rest, %i faces: %s", run->name, b->faces, words);
    if (b->insides) {
        zox_log("[view_character] %s: %i voxels of what's inside a part seen, its bone", run->name, b->insides);
    }
    joint_draw(run, &found, "rest");
    joint_cloths(run);
    for (int k = 0; k < b->count; k++) {
        if (b->joints[k]) {
            joint_alone(run, k);
        } else if (b->parents[k] < b->count) {
            zox_log("[view_character] %s: %s has no joint, so no limits", run->name, b->names[k]);
        }
    }
    joint_worst* worst = calloc(1, sizeof(joint_worst));
    joint_limbs(run, worst);
    joint_pairs(run, worst);
    joint_anywhere(run, worst);
    free(worst);
    zox_log("[view_character] %s: a fault in %i of %i poses: %i faces torn, %i corners cracked, %i voxels of skin seen, %i seen into; limbs inside each other %i voxels",
        run->name, run->faults, run->poses, run->torn, run->cracked, run->skin, run->inside, run->crossed);
}
