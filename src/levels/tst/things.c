// tst: level_told, what switches of the game's words power: a door of two that needs both, one that takes any, and one that stays powered once it was
//  - run: bash bsh/tst.sh level_told --module levels
static entity zox_tst_things_level;

static byte zox_tst_things_built(ecs* world, const char* name, const char* lines) {
    zox_tst_step(1.0 / 60);
    if (!zox_tst_things_level) {
        zox_tst_check(zox_tst_level_graph(world, name, lines), "a file isn't read");
        zox_tst_things_level = spawn_level(world, 0, name, 0);
        return 0;
    }
    zox_tst_waiting = "the level to be there";
    return zox_has(zox_tst_things_level, LevelBuilt);
}

static byte zox_tst_level_told_ready(ecs* world) {
    return zox_tst_things_built(world, "tst_told", "level tst_told\nswitch a at=0,0,0 by=told tells=\"done 1\" signal=1\nswitch b at=3,0,0 by=told tells=\"done 2\" signal=1\n"
        "door at=10,0,0 size=1,2,0.2 signal=1\ndoor at=20,0,0 size=1,2,0.2 signal=1 power=any\ndoor at=30,0,0 size=1,2,0.2 signal=1 power=stays\n") &&
        level_tell(world, "done 1", 0) == 1;
}

// which of the three doors have power, a bit each
static byte zox_tst_told_doors(ecs* world) {
    byte powered = 0;
    zox_each_begin(LevelRise);
        powered |= zox_has(e, LevelPowered) << (int) (zox_getv(e, LevelRest).x / 10 - 0.5f);
    zox_each_end();
    return powered;
}

static void zox_tst_level_told_check(ecs* world) {
    zox_tst_check(!level_tell(world, "done 3", 1), "a switch is told words it doesn't have");
    zox_tst_check(!zox_tst_told_doors(world), "a door has power before its switches are on");
    level_tell(world, "done 1", 1);
    zox_tst_check(zox_tst_told_doors(world) == 2, "with one of two on, doors [%i] have power, not the second alone", zox_tst_told_doors(world));
    level_tell(world, "done 2", 1);
    zox_tst_check(zox_tst_told_doors(world) == 7, "with both on, doors [%i] have power, not all", zox_tst_told_doors(world));
    level_tell(world, "done 1", 0);
    level_tell(world, "done 2", 0);
    zox_tst_check(zox_tst_told_doors(world) == 4, "with both off, doors [%i] have power, not the third alone", zox_tst_told_doors(world));
}

// tst: level_maker, a maker with power takes one of each kind and makes its own, which burns if it's left there. What it took is back where it was found
//  - run: bash bsh/tst.sh level_maker --module levels
static byte zox_tst_maker_at;

static entity zox_tst_maker_of(ecs* world, const char* kind, int* count) {
    entity found = 0;
    *count = 0;
    zox_each_begin(Loose3D);
        const entity its = zox_get_link(world, e, LevelKindLink);
        if (zox_valid(its) && !strcmp(zox_get(its, ZoxName)->value, kind)) {
            found = e;
            (*count)++;
        }
    zox_each_end();
    return found;
}

static byte zox_tst_level_maker_ready(ecs* world) {
    if (!zox_tst_things_built(world, "tst_maker", "level tst_maker\nbox at=0,-1,0 size=20,1,20\nswitch power at=-8,0,0 by=told tells=power signal=1\n"
        "crate egg at=4,0,0 size=0.3,0.3,0.3 mass=1 kind=egg\ncrate flour at=6,0,0 size=0.3,0.3,0.3 mass=1 kind=flour\n"
        "crate batter at=0,0,0 size=0.3,0.3,0.3 mass=1 kind=batter made=yes\n"
        "maker bowl at=0,0,0 size=1,0.5,1 takes=egg,flour gives=batter seconds=0.3 burns=1 signal=1\n")) {
        return 0;
    }
    int eggs, flours, batters;
    const entity egg = zox_tst_maker_of(world, "egg", &eggs), flour = zox_tst_maker_of(world, "flour", &flours);
    zox_tst_maker_of(world, "batter", &batters);
    if (!zox_tst_maker_at) {
        zox_tst_check(eggs == 1 && flours == 1 && !batters, "there are [%i] eggs, [%i] flours and [%i] batters to begin with", eggs, flours, batters);
        zox_setv(egg, Position3D, ((float3) { 0, 0.7f, 0 }));
        zox_setv(flour, Position3D, ((float3) { 0.2f, 1, 0 }));
        zox_tst_maker_at = 1;
    } else if (zox_tst_maker_at < 60) {
        zox_tst_maker_at++;
        zox_tst_check(!batters, "it works with no power");
        if (zox_tst_maker_at == 60) {
            zox_tst_check(zox_getv(egg, Position3D).x > 3.9f && zox_getv(flour, Position3D).x > 5.9f, "what it took isn't back where it was found");
            level_tell(world, "power", 1);
        }
    } else if (zox_tst_maker_at == 60) {
        zox_tst_waiting = "the batter";
        zox_tst_maker_at += batters;
    } else {
        zox_tst_waiting = "the batter to burn";
        return !batters;
    }
    return 0;
}

static void zox_tst_level_maker_check(ecs* world) {
    int eggs, flours;
    zox_tst_maker_of(world, "egg", &eggs);
    zox_tst_maker_of(world, "flour", &flours);
    zox_tst_check(eggs == 1 && flours == 1, "there are [%i] eggs and [%i] flours after", eggs, flours);
}

// tst: level_field, a crate in a field is carried along it in the air, and one beside it isn't
//  - run: bash bsh/tst.sh level_field --module levels
static byte zox_tst_level_field_ready(ecs* world) {
    if (!zox_tst_things_built(world, "tst_field", "level tst_field\nbox at=0,-1,0 size=30,1,30\ncrate at=0,2,0 size=0.3,0.3,0.3 mass=1\n"
        "crate at=5,2,0 size=0.3,0.3,0.3 mass=1\nfield at=0,1,3 size=2,3,10 push=0,0,1\n")) {
        return 0;
    }
    zox_tst_waiting = "a crate carried 3 metres";
    byte there = 0;
    zox_each_begin(Loose3D);
        there |= zox_getv(e, Position3D).z > 3;
    zox_each_end();
    return there;
}

static void zox_tst_level_field_check(ecs* world) {
    zox_each_begin(Loose3D);
        const float3 at = zox_getv(e, Position3D);
        const byte in = at.x < 2;
        zox_tst_check(in ? at.z > 3 && at.y > 1.5f : at.z < 0.5f && at.y < 0.5f, "the crate [%s] the field is at [%.2f %.2f %.2f]", in ? "in" : "beside", at.x, at.y, at.z);
    zox_each_end();
}
