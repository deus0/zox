// --model-variety <request>: builds of a graph, a seed each, drawn from four sides and measured against each other, then quits (bsh/tools/model_variety.sh)
//  - each is read, run and meshed by itself, as the game does it, and what's measured is what it has to draw
//  - with each theme asked for they're made again, under an owner with that theme
//  - one more has the first's seed again: it has to be the same to the last point
//  - the request's a file, a line a setting: out <folder>, graph <file> to read, model <name>, seeds <first>, theme <seed> (0 none)
//  - numbers.tsv: a line a model and theme. <model>_pairs.tsv: each two of them. What the numbers are: doc/modules/builder.md
#define variety_count 16
#define variety_most 32                 // models, themes
#define variety_cell 150                // pixels a side, one in a sheet
#define variety_wait 3000               // frames

typedef struct {
    char out[512];
    char models[variety_most][64];
    int themes[variety_most];
    int models_count, themes_count, first;
    // how far it is
    int model, theme, stage, waited;
    entity owner, builds[variety_count + 1];
    VarietyPalette* palettes;           // a model's, of each theme
} ModelVariety;
zoxc_custom(ModelVariety);

typedef struct {
    VarietyShape shape;
    VarietyMask* masks;                 // three of a view: as large as it is, each as large, each as wide and high
    VarietyPalette palette;
    byte there;
    int flickers;                       // faces of other materials in one place
} VarietyOne;

// two of them: how much of their outlines is the same, and the rest as how far apart
typedef struct {
    float same, sized, stretched, relief, color;
} VarietyPair;

static inline VarietyMask* variety_mask_of(const VarietyOne* one, int view, int fit) {
    return &one->masks[view * 3 + fit];
}

static void variety_masks(VarietyOne* one, const VarietyFit* all) {
    VarietyPixel* pixels = malloc(variety_mask * variety_mask * sizeof(VarietyPixel));
    const float3 middle = float3_mid(one->shape.low, one->shape.high), size = float3_sub(one->shape.high, one->shape.low);
    const float whole = variety_mask * 0.94f, each = whole / sqrtf(3);
    const VarietyFit fits[3] = { *all, { middle, float3_single(whole / fmaxf(1e-4f, variety_diagonal(&one->shape))) },
        { middle, { each / fmaxf(1e-4f, size.x), each / fmaxf(1e-4f, size.y), each / fmaxf(1e-4f, size.z) } } };
    one->masks = malloc(variety_views * 3 * sizeof(VarietyMask));
    for (int view = 0; view < variety_views; view++) {
        for (int fit = 0; fit < 3; fit++) {
            variety_masked(&one->shape, view, &fits[fit], pixels, variety_mask_of(one, view, fit));
            for (int i = 0; fit == 1 && i < variety_mask * variety_mask; i++) {
                if (pixels[i].near > 0) {
                    variety_palette_add(&one->palette, one->shape.all[pixels[i].triangle].fill, 1);
                }
            }
        }
    }
    variety_palette_share(&one->palette);
    free(pixels);
}

static VarietyPair variety_pair(const VarietyOne* a, const VarietyOne* b) {
    VarietyPair pair = { .color = variety_palettes_apart(&a->palette, &b->palette) };
    float* same[3] = { &pair.same, &pair.sized, &pair.stretched };
    for (int view = 0; view < variety_views; view++) {
        for (int fit = 0; fit < 3; fit++) {
            *same[fit] += picture_same(variety_mask_of(a, view, fit)->filled, variety_mask_of(b, view, fit)->filled, variety_mask * variety_mask) / variety_views;
        }
        pair.relief += variety_relief(variety_mask_of(a, view, 1), variety_mask_of(b, view, 1)) / variety_views;
    }
    return pair;
}

// a sheet: the four sides, two and two, and in each the sixteen in rows, all from as far. shapes: only what they fill
static void variety_sheet(const ModelVariety* v, const VarietyOne* ones, const VarietyFit* all, byte shapes, const char* name) {
    const int side = variety_cell * 4, width = side * 2 + 12;
    byte* rgb = malloc((size_t) width * width * 3);
    VarietyPixel* pixels = malloc(variety_cell * variety_cell * sizeof(VarietyPixel));
    const VarietyFit fit = { all->middle, float3_scale(all->scale, (float) variety_cell / variety_mask) };
    memset(rgb, shapes ? 255 : 46, (size_t) width * width * 3);
    for (int view = 0; view < variety_views; view++) {
        float3 right, up, to_eye;
        variety_ways(view, &right, &up, &to_eye);
        const float3 sun = float3_normalize(float3_add(to_eye, float3_sub(float3_scale(up, 0.9f), float3_scale(right, 0.6f))));
        for (int i = 0; i < variety_count; i++) {
            const int2 at = { (view % 2) * (side + 12) + i % 4 * variety_cell, view / 2 * (side + 12) + i / 4 * variety_cell };
            variety_draw(&ones[i].shape, view, &fit, variety_cell, pixels);
            for (int j = 0; j < variety_cell * variety_cell; j++) {
                byte* to = &rgb[((size_t) (at.y + j / variety_cell) * width + at.x + j % variety_cell) * 3];
                const VarietyPixel* p = &pixels[j];
                const byte ground = (i + i / 4) % 2 ? 206 : 214;
                if (p->near <= 0 || shapes) {
                    memset(to, p->near > 0 ? 20 : shapes ? ground + 30 : ground, 3);
                    continue;
                }
                const VarietyTriangle* t = &ones[i].shape.all[p->triangle];
                const float3 normal = float3_dot(p->normal, to_eye) < 0 ? float3_scale(p->normal, -1) : p->normal;
                const float lit = 0.5f + 0.55f * fmaxf(0, float3_dot(normal, sun)), light = lit + (1 - lit) * fminf(1, t->glow / 50.0f);
                const float3 is = float3_scale((float3) { t->fill.r, t->fill.g, t->fill.b }, light);
                memcpy(to, (byte[]) { fminf(255, is.x), fminf(255, is.y), fminf(255, is.z) }, 3);
            }
        }
    }
    char path[800];
    snprintf(path, sizeof(path), "%s/%s.png", v->out, name);
    if (!zox_save_png(path, rgb, width, width)) {
        zox_loge("[variety] couldn't write [%s]", path);
    }
    free(pixels);
    free(rgb);
}

// as a file's name: crate size=0.4 is crate_size=0.4
static void variety_file_name(const ModelVariety* v, char* name, int size) {
    snprintf(name, size, "%s", v->models[v->model]);
    for (char* c = name; *c; c++) {
        *c = *c == ' ' ? '_' : *c;
    }
}

typedef struct {
    float shape, shape_least, structure, size, relief, color, color_least;
    int identical, distinct;
} VarietySums;

// what each two are as far apart as, and how many of them there are that aren't another again
static VarietySums variety_pairs(const ModelVariety* v, const VarietyOne* ones, const char* name) {
    VarietySums sums = { .shape_least = 1, .color_least = 1 };
    byte again[variety_count] = { 0 };
    int pairs = 0;
    char path[800];
    snprintf(path, sizeof(path), "%s/%s_pairs.tsv", v->out, name);
    FILE* file = fopen(path, "w");
    if (file) {
        fprintf(file, "a\tb\tsame\tsame_sized\tsame_stretched\trelief\tcolor\n");
    }
    for (int i = 0; i < variety_count; i++) for (int j = i + 1; j < variety_count; j++) {
        if (!ones[i].there || !ones[j].there) {
            continue;
        }
        const VarietyPair pair = variety_pair(&ones[i], &ones[j]);
        const float shape = 1 - pair.sized;
        const byte same = shape < 0.01f && pair.relief < 0.02f;
        sums.shape += shape;
        sums.structure += 1 - pair.stretched;
        sums.size += fabsf(logf(variety_diagonal(&ones[i].shape) / variety_diagonal(&ones[j].shape)));
        sums.relief += pair.relief;
        sums.color += pair.color;
        sums.shape_least = fminf(sums.shape_least, shape);
        sums.color_least = fminf(sums.color_least, pair.color);
        sums.identical += same;
        again[j] |= same;
        pairs++;
        if (file) {
            fprintf(file, "%i\t%i\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\n", v->first + i, v->first + j, pair.same, pair.sized, pair.stretched, pair.relief, pair.color);
        }
    }
    if (file) {
        fclose(file);
    }
    for (int i = 0; i < variety_count; i++) {
        sums.distinct += ones[i].there && !again[i];
    }
    const float each = 1.0f / int_max(1, pairs);
    sums.shape *= each;
    sums.structure *= each;
    sums.size *= each;
    sums.relief *= each;
    sums.color *= each;
    return sums;
}

// how much what there is of each differs, of its mean
static float variety_spread(const float* values, int count) {
    float mean = 0, sum = 0;
    for (int i = 0; i < count; i++) {
        mean += values[i] / count;
    }
    for (int i = 0; i < count; i++) {
        sum += (values[i] - mean) * (values[i] - mean) / count;
    }
    return mean > 0 ? sqrtf(sum) / mean : 0;
}

static void variety_report(ecs* world, ModelVariety* v, VarietyOne* ones) {
    char name[80], file_name[112];
    variety_file_name(v, name, sizeof(name));
    const int theme = v->themes[v->theme];
    snprintf(file_name, sizeof(file_name), theme ? "%s_theme%i" : "%s", name, theme);
    // all from one place, as far as the largest needs
    float3 low = float3_zero, high = float3_zero;
    int there = 0, broken = 0, flickers = 0;
    float areas[variety_count], triangles[variety_count];
    for (int i = 0; i < variety_count; i++) {
        if (ones[i].there) {
            low = there ? float3_min(low, ones[i].shape.low) : ones[i].shape.low;
            high = there ? float3_max(high, ones[i].shape.high) : ones[i].shape.high;
            areas[there] = variety_area(&ones[i].shape);
            triangles[there++] = ones[i].shape.count;
            broken += ones[i].shape.broken;
            flickers += ones[i].flickers;
        }
    }
    const VarietyFit all = { float3_mid(low, high), float3_single(variety_mask * 0.94f / fmaxf(1e-4f, float3_distance(low, high))) };
    float off = 0, hues = 0, contrast = 0;
    const entity owner_theme = theme ? find_color_theme(world, v->owner) : 0;
    for (int i = 0; i < variety_count; i++) {
        if (ones[i].there) {
            variety_masks(&ones[i], &all);
            off += owner_theme ? variety_palette_off(world, &ones[i].palette, owner_theme) / there : 0;
            hues += (float) variety_palette_hues(&ones[i].palette) / there;
            contrast += variety_palette_contrast(&ones[i].palette) / there;
        }
        v->palettes[v->theme * variety_count + i] = ones[i].palette;
    }
    const VarietySums sums = variety_pairs(v, ones, file_name);
    variety_sheet(v, ones, &all, 0, file_name);
    if (!v->theme) {
        snprintf(file_name, sizeof(file_name), "%s_shapes", name);
        variety_sheet(v, ones, &all, 1, file_name);
    }
    const byte again = ones[0].there && ones[variety_count].there && variety_hash(&ones[0].shape) == variety_hash(&ones[variety_count].shape);
    char path[800];
    snprintf(path, sizeof(path), "%s/numbers.tsv", v->out);
    FILE* file = fopen(path, "a");
    if (file) {
        fprintf(file, "%s\t%i\t%i\t%i\t%i\t%i\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%i\t%.3f\t%.3f\t%.3f\t%.2f\t%.3f\t%i\n", name, theme, there - broken, sums.distinct, sums.identical, again, sums.shape,
            sums.shape_least, sums.structure, sums.size, sums.relief, variety_spread(areas, there), variety_spread(triangles, there), (int) (there ? triangles[0] : 0), sums.color, sums.color_least,
            off, hues, contrast, flickers);
        fclose(file);
    }
    zox_log("[variety] %s, theme %i: %i there, %i of them unlike, outlines %.3f apart, surfaces %.3f, colours %.3f%s", name, theme, there, sums.distinct, sums.shape, sums.relief, sums.color,
        again ? "" : ", and the first's seed made another again");
}

// how far the same seed's colours are in two themes, by how far two seeds' are in one
static void variety_themes_report(const ModelVariety* v) {
    float between = 0, within = 0;
    int betweens = 0, withins = 0;
    for (int a = 0; a < v->themes_count; a++) for (int i = 0; i < variety_count; i++) {
        const VarietyPalette* one = &v->palettes[a * variety_count + i];
        for (int b = a + 1; b < v->themes_count && v->themes[a]; b++) {
            between += variety_palettes_apart(one, &v->palettes[b * variety_count + i]);
            betweens++;
        }
        for (int j = i + 1; j < variety_count && v->themes[a]; j++) {
            within += variety_palettes_apart(one, &v->palettes[a * variety_count + j]);
            withins++;
        }
    }
    char path[800], name[80];
    variety_file_name(v, name, sizeof(name));
    snprintf(path, sizeof(path), "%s/themes.tsv", v->out);
    FILE* file = withins ? fopen(path, "a") : NULL;
    if (file) {
        fprintf(file, "%s\t%.3f\t%.3f\n", name, between / int_max(1, betweens), within / withins);
        fclose(file);
    }
}

static void variety_measure(ecs* world, ModelVariety* v) {
    VarietyOne* ones = calloc(variety_count + 1, sizeof(VarietyOne));
    for (int i = 0; i <= variety_count; i++) {
        const entity build = v->builds[i];
        if (zox_has(build, BuilderDone)) {
            variety_shape_add(world, &ones[i].shape, build, &(builder_place) { float3_zero, quaternion_identity, float3_one });
            ones[i].there = ones[i].shape.count > 0;
            // the same in any theme
            ones[i].flickers = v->theme || i == variety_count ? 0 : builder_overlaps_said(world, builder_graph_find(world, zox_get(build, ZoxName)->value));
        } else {
            zox_loge("[variety] [%s] isn't built", zox_get(build, ZoxName)->value);
        }
    }
    variety_report(world, v, ones);
    for (int i = 0; i <= variety_count; i++) {
        free(ones[i].shape.all);
        free(ones[i].masks);
    }
    free(ones);
}

// are they all built, or refused: its words are read once, and there's no graph of them then
static byte variety_built(ecs* world, const ModelVariety* v) {
    int done = 0;
    for (int i = 0; i <= variety_count; i++) {
        const entity build = v->builds[i];
        done += zox_has(build, BuilderDone) || (v->waited > 10 && zox_has(build, BuilderWaits) && !builder_graph_find(world, zox_get(build, ZoxName)->value));
    }
    return done == variety_count + 1;
}

static void model_variety_step(ecs* world, ModelVariety* v) {
    if (v->model == v->models_count) {
        zox_log("[variety] done");
        free(v->palettes);
        v->palettes = NULL;
        engine_end();
    } else if (v->stage == 0) {         // its theme's colours are there the next frame
        v->palettes = v->palettes ? v->palettes : calloc(variety_most * variety_count, sizeof(VarietyPalette));
        v->owner = zox_new();
        if (v->themes[v->theme]) {
            spawn_color_theme(world, v->owner, v->themes[v->theme]);
        }
        v->stage = 1;
    } else if (v->stage == 1) {
        for (int i = 0; i <= variety_count; i++) {
            char name[64];
            // the first's again is 01: another name, so read again too
            snprintf(name, sizeof(name), i < variety_count ? "%s seed=%i" : "%s seed=0%i", v->models[v->model], v->first + i % variety_count);
            v->builds[i] = spawn_build(world, v->owner, name, float3_zero, quaternion_identity);
        }
        v->waited = 0;
        v->stage = 2;
    } else if (v->stage == 2) {
        v->waited++;
        v->stage += variety_built(world, v) || v->waited > variety_wait;
    } else {
        variety_measure(world, v);
        zox_delete(v->owner);
        v->stage = 0;
        if (++v->theme == v->themes_count) {
            variety_themes_report(v);
            v->theme = 0;
            v->model++;
        }
    }
}

void model_variety_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ModelVariety);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ModelVariety, variety);
        model_variety_step(world, variety);
    }
    zox_sys_on_end();
} zoxd_system(model_variety_system);

static void model_variety_launch(ecs* world, const char* request) {
    ModelVariety v = { .first = 1 };
    FILE* file = fopen(request, "r");
    char line[700], text[600];
    while (file && fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;
        if (sscanf(line, "graph %599[^\n]", text) == 1) {
            load_nodegraph(world, 0, text);
        } else if (v.models_count < variety_most && sscanf(line, "model %63[^\n]", v.models[v.models_count]) == 1) {
            v.models_count++;
        } else if (v.themes_count < variety_most && sscanf(line, "theme %i", &v.themes[v.themes_count]) == 1) {
            v.themes_count++;
        } else if (line[0] && sscanf(line, "out %511[^\n]", v.out) != 1 && sscanf(line, "seeds %i", &v.first) != 1) {
            zox_loge("[variety] a setting it doesn't know: %s", line);
        }
    }
    if (!file || !v.models_count || !v.out[0]) {
        zox_loge("[variety] no model or no folder in [%s]", request);
        engine_end();
    } else {
        v.themes_count += !v.themes_count;
        render_sun_light = float3_zero;         // all lit as much: what's measured is their own colour
        render_ambient_light = float3_one;
        zox_set_ptr(zox_new(), ModelVariety, v);
        zox_enable(zox_id(model_variety_system));
        zox_module_loop_requested = 1;
    }
    if (file) {
        fclose(file);
    }
}
