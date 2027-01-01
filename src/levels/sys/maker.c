// a maker takes what's put on it, one of each kind it wants, and works for its seconds once it has them all (and power, if it's gated): what it
//  makes is on top of it then, and burns if it's left there too long
//  - what's taken is back where it was found, or gone if it was made itself: no one runs out
#define level_maker_over 0.6f       // metres over its top something's on it

static byte level_maker_holds(ecs* world, entity e, float3 at, float3 half) {
    const float3 off = float3_sub(zox_getv(e, Position3D), at);
    return fabsf(off.x) < half.x + 0.05f && fabsf(off.z) < half.z + 0.05f && off.y > half.y && off.y < half.y + level_maker_over;
}

static byte level_maker_full(ecs* world, entity maker) {
    byte full = 1;
    zox_each_link(world, maker, TakesLinks, kind) {
        full &= zox_is_linked(world, maker, TakenLinks, kind);
    }
    return full;
}

static void level_made_gone(ecs* world, entity e) {
    if (zox_has(e, LevelIsMade)) {
        zox_delete(e);
        return;
    }
    zox_setv(e, Position3D, zox_getv(e, LevelRest));
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Omega3D, float3_zero);
}

static entity spawn_level_made(ecs* world, entity level, entity kind, float3 top) {
    const level_made* made = &zox_get(kind, LevelMade)->value;
    const float3 middle = { top.x, top.y + made->size.y * 0.5f + 0.02f, top.z };
    const entity e = made->look[0] ? zox_new() : spawn_lit_box(world, level, middle, made->size, quaternion_identity, (color) { 240, 220, 160, 0 });
    if (made->look[0]) {
        zox_set_parent(world, e, level);
        const entity drawn = spawn_build_now(world, e, made->look, middle, quaternion_identity, 0, find_color_theme_over(world, level));
        zox_setv(drawn, LocalPosition3D, ((float3) { 0, -0.5f * made->size.y, 0 }));
        zox_setv(drawn, LocalRotation3D, quaternion_identity);
    }
    loose_body_add(world, e, middle, float3_scale(made->size, 0.5f), made->mass);
    zox_link(world, e, LevelKindLink, kind);
    zox_setv(e, LevelRest, middle);
    zox_setv(e, LevelSection, made->section);
    zox_add(e, LevelIsMade);
    return e;
}

// takes what's on it that it still wants
static void level_maker_takes(ecs* world, entity maker, float3 at, float3 half) {
    zox_each_begin(Loose3D);
        const entity kind = zox_get_link(world, e, LevelKindLink);
        if (zox_valid(kind) && level_maker_holds(world, e, at, half) && !body_holder(world, e) && zox_is_linked(world, maker, TakesLinks, kind) &&
            !zox_is_linked(world, maker, TakenLinks, kind)) {
            zox_link(world, maker, TakenLinks, kind);
            level_made_gone(world, e);
            break;      // one a frame: another of its kind isn't wanted
        }
    zox_each_end();
}

void level_maker_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(LevelSeconds);
    zox_sys_in(LevelBurns);
    zox_sys_out(LevelHeld);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, half);
        zox_sys_i(LevelSeconds, seconds);
        zox_sys_i(LevelBurns, burns);
        zox_sys_o(LevelHeld, held);
        const entity made = zox_get_link(world, e, MadeLink);
        byte works = 0;
        if (zox_valid(made)) {
            held->value += (float) delta_time;
            if (!level_maker_holds(world, made, position->value, half->value)) {
                zox_unlink(world, e, MadeLink, made);
                held->value = 0;
            } else if (burns->value > 0 && held->value > burns->value) {
                zox_delete(made);
                held->value = 0;
            }
        } else if (level_maker_full(world, e)) {
            works = !zox_has(e, LevelGated) || zox_has(e, LevelPowered);
            held->value += works ? (float) delta_time : 0;
            const entity gives = zox_get_link(world, e, GivesLink);
            if (held->value >= seconds->value && zox_valid(gives) && zox_has(gives, LevelMade)) {
                const float3 top = { position->value.x, position->value.y + half->value.y, position->value.z };
                zox_link(world, e, MadeLink, spawn_level_made(world, zox_get_parent(world, e), gives, top));
                zox_each_link(world, e, TakesLinks, kind) {
                    zox_unlink(world, e, TakenLinks, kind);
                }
                held->value = 0;
            }
        } else {
            level_maker_takes(world, e, position->value, half->value);
        }
        zox_each_child(world, e, zox_id(LevelLit), lit) {
            if (works == zox_has(lit, Invisible)) {
                level_show(world, lit, works);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(level_maker_system);
