// What a colour is for on a thing (ColorRole): its main colour, a second, an accent, what glows, its metal. A file says "primary:206,210,214", and it's that
//  of the theme it's asked of, or as it was designed where there's no theme
//  - first, second and third are the thing's own by its seed, of its theme's scheme: two things of a realm are unlike, and of one realm
//  - others are always one place in the theme (a harmony, a lightness and a chroma tag, as a ColorPick), steel stays steel: ColorPull is how far it goes there
//  - ColorVary is how much each thing's own is off that, by its seed
//  - a light has no colour of its own, only a rule (light_color): its hue from the theme, bright, vivid and clear of the realm's shells. A realm's own lights
//    (spawn_color_light) are the same on all in it, and told from each other by how far round the wheel each is
//  - a game has its own, and takes the place of one of these by spawning another of its name. A ColorPick is one too, all of its theme
static entity find_color_role_called(ecs* world, const char* name) {
    entity_array_d* roles = zox_each_collect(world, zox_id(ColorRole));
    entity found = 0;
    for (size_t i = 0; i < roles->size && !found; i++) {
        found = !strcmp(zox_get(roles->data[i], ZoxName)->value, name) ? roles->data[i] : 0;
    }
    dispose_entity_array_d(roles);
    return found;
}

// by its name, else a pick's, 0 if none
entity find_color_role(ecs* world, const char* name) {
    const entity role = find_color_role_called(world, name);
    return role ? role : find_color_pick(world, name, NULL, 0);
}

// in place of any called that: what's linked to that one finds this when it's next readied
entity spawn_color_role(ecs* world, const char* name, float pull, float vary) {
    const entity was = find_color_role_called(world, name);
    if (was) {
        zox_delete(was);
    }
    const entity e = zox_new();
    zox_add(e, ColorRole);
    zox_setv(e, ColorPull, pull);
    zox_setv(e, ColorVary, vary);
    set_ZoxName(world, e, name);
    return e;
}

// one that's a place in a theme
entity spawn_color_role_at(ecs* world, const char* name, float pull, float vary, entity harmony, entity lightness, entity chroma) {
    const entity e = spawn_color_role(world, name, pull, vary);
    zox_add_id(e, harmony);
    zox_add_id(e, lightness);
    zox_add_id(e, chroma);
    return e;
}

// a realm's light, turn degrees round the wheel from the realm's own hue: 60 or more from another's is told from it
entity spawn_color_light(ecs* world, const char* name, float turn) {
    const entity e = spawn_color_role_at(world, name, 1, 0, zox_id(ColorBase), zox_id(ColorLight), zox_id(ColorVivid));
    zox_add(e, ColorGlowing);
    zox_setv(e, ColorTurn, turn);
    return e;
}

// those any game has
static void spawn_color_roles(ecs* world) {
    zox_add(spawn_color_role(world, "primary", 1, 0.6f), ColorFirst);
    zox_add(spawn_color_role(world, "secondary", 1, 0.6f), ColorSecond);
    zox_add(spawn_color_role(world, "accent", 1, 0.4f), ColorThird);
    const entity glow = spawn_color_role(world, "glow", 1, 0.5f);
    zox_add(glow, ColorThird);
    zox_add(glow, ColorGlowing);
    // a realm's own two lights, across the wheel from each other, and what lights its rooms
    spawn_color_light(world, "signal", 0);
    spawn_color_light(world, "counter", 180);
    spawn_color_light(world, "lamp", 30);
    spawn_color_role_at(world, "metal", 0.7f, 0.4f, zox_id(ColorNeutral), zox_id(ColorMid), zox_id(ColorVivid));
    spawn_color_role_at(world, "dark", 0.7f, 0.4f, zox_id(ColorNeutral), zox_id(ColorDark), zox_id(ColorVivid));
    spawn_color_role_at(world, "pale", 0.7f, 0.4f, zox_id(ColorNeutral), zox_id(ColorLight), zox_id(ColorVivid));
    // wood, leaves, clay: what it is, in the light of its realm
    spawn_color_role_at(world, "natural", 0.42f, 0.7f, zox_id(ColorBase), zox_id(ColorMid), zox_id(ColorVivid));
}

// a theme's scheme: which of its colours its things are mostly of (ColorFirstLinks), which go beside those and which are the little that stands out
//  - a lightness most are of, two hues near each other and a neutral; beside them one hue across, of the other lightnesses; the accents two others, vivid
//  - by its own stream, so a theme's colours are what they were
#define color_scheme_most 12
static void link_theme_scheme(ecs* world, entity theme, lint seed, entity made[color_harmonies][color_lightnesses][color_chromas]) {
    enum { base, analogous, complement, split, triadic, neutral };
    uint state = (uint) seed_of(seed, "scheme", 0);
    const byte mood = seed_next_range(&state, 0, 3), side = (mood + 1 + seed_next_range(&state, 0, 2)) % 3, other = 3 - mood - side;
    byte across[3] = { complement, split, triadic };
    seed_next_shuffle(&state, across, 3);
    const byte near = seed_next_chance(&state, 60) ? analogous : neutral, soft = seed_next_chance(&state, 50);
    zox_link(world, theme, ColorFirstLinks, made[base][mood][1]);
    zox_link(world, theme, ColorFirstLinks, made[base][mood][0]);
    zox_link(world, theme, ColorFirstLinks, made[near][mood][near == analogous && !soft]);
    zox_link(world, theme, ColorFirstLinks, made[neutral][mood == 0 ? 1 : 2][1]);
    zox_link(world, theme, ColorSecondLinks, made[across[0]][side][1]);
    zox_link(world, theme, ColorSecondLinks, made[across[0]][other][0]);
    zox_link(world, theme, ColorSecondLinks, made[across[0]][other][1]);
    zox_link(world, theme, ColorSecondLinks, made[analogous][side][1]);
    zox_link(world, theme, ColorSecondLinks, made[neutral][side][1]);
    zox_link(world, theme, ColorThirdLinks, made[across[1]][2][1]);
    zox_link(world, theme, ColorThirdLinks, made[across[1]][1][1]);
    zox_link(world, theme, ColorThirdLinks, made[across[2]][2][1]);
    zox_link(world, theme, ColorThirdLinks, made[across[2]][1][1]);
}

// two OKLCH colours' distance, 0.02 just seen
static inline float color_apart(const float3 a, const float3 b) {
    const float ha = a.z * degreesToRadians, hb = b.z * degreesToRadians;
    return float3_distance((float3) { a.x, a.y * cosf(ha), a.y * sinf(ha) }, (float3) { b.x, b.y * cosf(hb), b.y * sinf(hb) });
}

// one of a theme's links by a stream, ranked by what each is and not by its place (ids differ a run). beside: one too like these only when there's no other
static entity find_scheme_color(ecs* world, entity theme, entity link, lint seed, const entity beside[2]) {
    entity best = 0, all[color_scheme_most];
    uint highest = 0;
    const uint count = zox_get_links_internal(world, theme, link, all, color_scheme_most);
    for (uint i = 0; i < count; i++) {
        const entity e = all[i];
        const float3 lch = zox_getv(e, ColorLCH);
        byte fits = 1;
        for (int j = 0; j < 2; j++) {
            // as far apart as they are once each is half as light as its part was designed (color_of_role)
            const float3 other = beside[j] ? zox_getv(beside[j], ColorLCH) : float3_zero;
            fits &= !beside[j] || color_apart((float3) { lch.x * 0.5f, lch.y, lch.z }, (float3) { other.x * 0.5f, other.y, other.z }) > 0.1f;
        }
        const uint rank = ((uint) seed_of(seed, "rank", (uint) (lch.x * 1000) * 4000000u + (uint) (lch.y * 1000) * 1000 + (uint) lch.z) >> 1) | (fits ? 0x40000000u : 0);
        if (!best || rank > highest) {
            best = e;
            highest = rank;
        }
    }
    return best;
}

// the theme's colour a role's is on a thing of a seed
static entity find_role_color(ecs* world, entity theme, entity role, lint seed) {
    const byte second = zox_has(role, ColorSecond), third = zox_has(role, ColorThird);
    if (!second && !third && !zox_has(role, ColorFirst)) {
        return find_color_entity_like(world, theme, role);
    }
    entity own[2] = { 0 };
    own[0] = find_scheme_color(world, theme, zox_id(ColorFirstLinks), seed_of(seed, "first", 0), own);
    if (!second && !third) {
        return own[0];
    }
    own[1] = find_scheme_color(world, theme, zox_id(ColorSecondLinks), seed_of(seed, "second", 0), own);
    return second ? own[1] : find_scheme_color(world, theme, zox_id(ColorThirdLinks), seed_of(seed, "third", 0), own);
}

// a light of a hue: of those bright enough the one that's both vivid and clear of all its theme's things are mostly of
//  - clear of: far apart in OKLCH, its contrast. By the theme alone, so a realm's light is one colour on all its things
#define color_light_clear 0.16f
static float3 light_color(ecs* world, entity theme, float hue) {
    entity shells[color_scheme_most];
    const uint count = zox_get_links_internal(world, theme, zox_id(ColorFirstLinks), shells, color_scheme_most);
    float3 best = { 0 };
    float best_fits = -1;
    for (float light = 0.7f; light < 0.89f; light += 0.02f) {
        const float3 lch = { light, oklch_max_chroma(light, hue) * 0.95f, hue };
        float clear = color_light_clear;
        for (uint i = 0; i < count; i++) {
            clear = fminf(clear, color_apart(lch, zox_getv(shells[i], ColorLCH)));
        }
        if (clear * lch.y > best_fits) {
            best = lch;
            best_fits = clear * lch.y;
        }
    }
    return best;
}

// a role's colour on a thing of a seed: owner is a theme or has one. designed: what it is with none, and what's left of it where the role doesn't pull all the way
//  - its lightness goes half as far as its hue and chroma: what was the light part of it stays that
color color_of_role(ecs* world, entity owner, entity role, const color designed, lint seed) {
    const entity theme = find_color_theme(world, owner), of = theme && zox_valid(role) ? find_role_color(world, theme, role, seed) : 0;
    if (!of) {
        return designed;
    }
    const float3 to = zox_getv(of, ColorLCH), is = color_rgb_to_oklch(color_to_color_rgb(designed));
    const float pull = zox_has(role, ColorPull) ? zox_getv(role, ColorPull) : 1;
    // a grey has no hue of its own to keep
    const float hue = pull >= 1 || is.y < 0.02f ? to.z : hue_toward(is.z, to.z, 100 * pull);
    float3 lch = { is.x + (to.x - is.x) * pull * 0.5f, is.y + (to.y - is.y) * pull, hue };
    if (zox_has(role, ColorGlowing)) {
        lch = light_color(world, theme, hue_wrap(to.z + (zox_has(role, ColorTurn) ? zox_getv(role, ColorTurn) : 0)));
    }
    const color own = color_rgb_to_color(oklch_to_color_rgb(lch));
    return zox_has(role, ColorVary) ? vary_color(own, seed_of(seed, zox_get(role, ZoxName)->value, 1), zox_getv(role, ColorVary)) : own;
}
