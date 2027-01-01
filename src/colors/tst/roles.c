// tst: colors_roles, what a colour's for on a thing, by its theme and its own seed (ins/role.c)
//  - no theme or no such role: as it was designed. One theme and seed: the same each time
//  - a thing's second is told from its first, its accent from both, in any theme and by any seed
//  - of 16 things of a realm enough are unlike, and each is nearer its own realm's colours than another's is, by the mean
//  - a realm's lights are bright, vivid, clear of its shells and of each other, and not the same in two realms
//  - what's natural stays near what it is, what glows is bright and vivid, and a role takes the place of the one of its name
//  - run: bash bsh/tst.sh colors_roles
#define zox_tst_roles_themes 12
#define zox_tst_roles_things 16
entity zox_tst_roles_owners[zox_tst_roles_themes];

byte zox_tst_colors_roles_ready(ecs* world) {
    if (!zox_tst_roles_owners[0]) {
        for (int i = 0; i < zox_tst_roles_themes; i++) {
            zox_tst_roles_owners[i] = zox_new();
            spawn_color_theme(world, zox_tst_roles_owners[i], i + 1);
        }
        spawn_color_light(world, "tst light a", 60);
        spawn_color_light(world, "tst light b", -60);
        return 0;
    }
    return 1;
}

static inline float3 zox_tst_role_lch(ecs* world, entity owner, const char* role, const color designed, lint seed) {
    return color_rgb_to_oklch(color_to_color_rgb(color_of_role(world, owner, find_color_role(world, role), designed, seed)));
}

void zox_tst_colors_roles_check(ecs* world) {
    const color shell = { 190, 190, 192, 255 }, leaf = { 104, 140, 62, 255 };
    const char* const parts[3] = { "primary", "secondary", "accent" };
    const entity primary = find_color_role(world, "primary");
    const color none = color_of_role(world, 0, primary, shell, 3), nothing = color_of_role(world, zox_tst_roles_owners[0], find_color_role(world, "no such"), shell, 3);
    zox_tst_check(primary && !memcmp(&none, &shell, sizeof(color)) && !memcmp(&nothing, &shell, sizeof(color)), "with no theme or role it isn't what was designed");
    float3 signals[zox_tst_roles_themes];
    float dimmest = 1, greyest = 1, clearest = 1, lights_apart = 1, signals_apart = 0;
    float nearest = 1, within = 0, between = 0, turned = 0, dullest = 1;
    int unlike = 0, fewest = zox_tst_roles_things, withins = 0, betweens = 0;
    float3 all[zox_tst_roles_themes][zox_tst_roles_things][3];
    for (int t = 0; t < zox_tst_roles_themes; t++) {
        const entity owner = zox_tst_roles_owners[t];
        int kinds = 0;
        for (int i = 0; i < zox_tst_roles_things; i++) {
            float3* is = all[t][i];
            for (int j = 0; j < 3; j++) {
                is[j] = zox_tst_role_lch(world, owner, parts[j], shell, i + 1);
                unlike += color_apart(is[j], zox_tst_role_lch(world, owner, parts[j], shell, i + 1)) > 0;
            }
            nearest = fminf(nearest, fminf(color_apart(is[0], is[1]), fminf(color_apart(is[0], is[2]), color_apart(is[1], is[2]))));
            byte again = 0;
            for (int k = 0; k < i; k++) {
                const float apart = (color_apart(is[0], all[t][k][0]) + color_apart(is[1], all[t][k][1]) + color_apart(is[2], all[t][k][2])) / 3;
                again |= apart < 0.03f;
                within += apart;
                withins++;
            }
            kinds += !again;
            const float3 green = color_rgb_to_oklch(color_to_color_rgb(leaf)), natural = zox_tst_role_lch(world, owner, "natural", leaf, i + 1), glow = zox_tst_role_lch(world, owner, "glow", shell, i + 1);
            turned = fmaxf(turned, hues_apart(green.z, natural.z));
            dullest = fminf(dullest, fminf(glow.x, glow.y * 8));
        }
        fewest = int_min(fewest, kinds);
        const char* const lights[] = { "signal", "counter", "tst light a", "tst light b" };
        float3 lit[4];
        entity shells[color_scheme_most];
        const entity theme = find_color_theme(world, owner);
        const uint shells_count = zox_get_links_internal(world, theme, zox_id(ColorFirstLinks), shells, color_scheme_most);
        for (int i = 0; i < 4; i++) {
            lit[i] = zox_tst_role_lch(world, owner, lights[i], shell, 1);
            dimmest = fminf(dimmest, lit[i].x);
            greyest = fminf(greyest, lit[i].y);
            for (uint j = 0; j < shells_count; j++) {
                clearest = fminf(clearest, color_apart(lit[i], zox_getv(shells[j], ColorLCH)));
            }
            for (int j = 0; j < i; j++) {
                lights_apart = fminf(lights_apart, color_apart(lit[i], lit[j]));
            }
        }
        signals[t] = lit[0];
        for (int i = 0; i < t; i++) {
            signals_apart += color_apart(lit[0], signals[i]) / (zox_tst_roles_themes * (zox_tst_roles_themes - 1) / 2);
        }
    }
    for (int a = 0; a < zox_tst_roles_themes; a++) for (int b = a + 1; b < zox_tst_roles_themes; b++) for (int i = 0; i < zox_tst_roles_things; i++) {
        between += (color_apart(all[a][i][0], all[b][i][0]) + color_apart(all[a][i][1], all[b][i][1]) + color_apart(all[a][i][2], all[b][i][2])) / 3;
        betweens++;
    }
    within /= withins;
    between /= betweens;
    zox_log("[tst] [metric] colors_roles a thing's two nearest [%.3f], [%i] kinds of 16 at least, apart [%.3f] in a realm and [%.3f] in two, leaves turned [%.0f], glow [%.2f]", nearest, fewest, within, between,
        turned, dullest);
    zox_log("[tst] [metric] colors_roles lights: dimmest [%.2f], greyest [%.3f], [%.3f] clear of shells, [%.3f] of each other, [%.3f] in two realms", dimmest, greyest, clearest, lights_apart, signals_apart);
    zox_tst_check(dimmest > 0.69f && greyest > 0.1f, "a light is [%.2f] bright, [%.3f] vivid", dimmest, greyest);
    zox_tst_check(clearest > 0.08f && lights_apart > 0.08f && signals_apart > 0.1f, "lights are [%.3f] clear of shells, [%.3f] of each other, [%.3f] in two realms", clearest, lights_apart, signals_apart);
    zox_tst_check(!unlike, "[%i] colours aren't the same twice", unlike);
    zox_tst_check(nearest > 0.05f, "two of a thing's three colours are [%.3f] apart", nearest);
    zox_tst_check(fewest >= 9, "a realm has [%i] kinds of 16 things", fewest);
    zox_tst_check(between > within * 1.25f, "things are [%.3f] apart in two realms, [%.3f] in one", between, within);
    zox_tst_check(turned < 65 && dullest > 0.6f, "leaves are turned [%.0f] degrees, the dullest glow is [%.2f]", turned, dullest);
    const entity was = spawn_color_role(world, "tst banner", 1, 0), own = spawn_color_role(world, "tst banner", 0, 0);
    zox_add(own, ColorFirst);
    const color kept = color_of_role(world, zox_tst_roles_owners[0], find_color_role(world, "tst banner"), shell, 5);
    zox_tst_check(!zox_valid(was) && find_color_role(world, "tst banner") == own && abs(kept.r - shell.r) < 3, "a role isn't in the place of the one of its name");
    zox_delete(own);
    zox_delete(find_color_role(world, "tst light a"));
    zox_delete(find_color_role(world, "tst light b"));
    for (int i = 0; i < zox_tst_roles_themes; i++) {
        zox_delete(zox_tst_roles_owners[i]);
    }
}
