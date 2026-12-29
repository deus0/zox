// tst: neural_pendulum, a body's centre kept over its feet as it's pushed about (dbg/pendulum.c): by today's rule, by that told how late its
//  signals are, and by ten brains that learnt it from nothing
//  - a child's and a grown up's, signals at once, 0.07 and 0.13 seconds late, all on the same pushes
//  - what each catches: the hardest push it holds from rest, of the most its feet could, over 8 ways. How often it loses its footing in 10
//    minutes with a push every 2 seconds. How far off it stands 5 seconds after a small one
//  - run: bash bsh/tst.sh neural_pendulum --release
#define pendulum_brains 10
#define pendulum_learns 0.01f            // how much a reward moves a weight
#define pendulum_school 120.0f          // minutes each learns
#define pendulum_ways 8
#define pendulum_thinks 3               // frames from what a brain senses to what it does
#define pendulum_pushes 0.8f            // the hardest, of the most its feet could hold
#define pendulum_frames(seconds) ((int) ((seconds) / pendulum_dt + 0.5f))
enum { pendulum_bodies = 2, pendulum_lates = 4, pendulum_kinds = pendulum_bodies * pendulum_lates,
    pendulum_rules = 4, pendulum_each = pendulum_brains + pendulum_rules, pendulum_all = pendulum_kinds * pendulum_each };
static const float pendulum_heights[] = { 0.5f, 0.9f };
static const char* pendulum_names[] = { "child", "grown" };
static const float pendulum_late[] = { 0, 0.07f, 0.13f, 0.2f };

typedef struct {
    entity e;
    float catches;      // the mean of all ways
    int lost;
    float stands;       // metres off, at most
} pendulum_pupil;

// 6 senses each heard by all 5 it picks from. By hand: each way as loud as it would come to rest that way, else at random
static entity spawn_pendulum_brain(ecs* world, uint seed, byte by_hand) {
    const float loud = 6;
    const float ways[pendulum_does][2] = { { 0, 0 }, { 0, loud }, { 0, -loud }, { -loud, 0 }, { loud, 0 } };
    const entity e = spawn_brain(world, prefab_brain);
    entity senses[pendulum_senses];
    for (int i = 0; i < pendulum_senses; i++) {
        senses[i] = neural_sensor(world, e);
    }
    for (int i = 0; i < pendulum_does; i++) {
        const entity does = spawn_neuron(world, prefab_neuron, e);
        for (int j = 0; j < pendulum_senses; j++) {
            neuron_hear(world, does, senses[j], 0, by_hand ? j < 4 ? ways[i][j & 1] : 0 : neural_random(&seed, 0.1f));
        }
        neuron_hear(world, e, does, 0, 1);
    }
    zox_setm(e, Seed, seed_stream(seed, 3));
    zox_setm(e, ClockDelta, pendulum_dt);
    zox_setm(e, Rate, 60);
    return e;
}

static void pendulum_frames_run(ecs* world, int frames) {
    for (int f = 0; f < frames; f++) {
        neural_frame(world);
        zox_run(world, zox_id(pendulum_system));
    }
}

static void pendulum_rest(ecs* world, entity e, float angle, float hard, float pushes, uint seed) {
    pendulum* p = &zox_getm(e, Pendulum)->value;
    PendulumAsks* asks = zox_getm(e, PendulumAsks);
    *p = (pendulum) { .height = p->height, .by = p->by, .pushes = pushes, .seed = seed, .wait = pendulum_push_every };
    for (int i = 0; i < asks->length; i++) {
        asks->value[i] = float2_zero;
    }
    pendulum_push(p, angle, hard);
}

static void pendulum_catches(ecs* world, pendulum_pupil* all) {
    for (int way = 0; way < pendulum_ways; way++) {
        byte held[pendulum_all];
        memset(held, 1, sizeof(held));
        for (int hard = 1; hard <= 20; hard++) {
            for (int i = 0; i < pendulum_all; i++) {
                pendulum_rest(world, all[i].e, (way + 0.5f) * 2 * (float) M_PI / pendulum_ways, hard * 0.05f - 0.001f, 0, 1);
            }
            pendulum_frames_run(world, pendulum_frames(3));
            for (int i = 0; i < pendulum_all; i++) {
                held[i] &= !zox_get(all[i].e, Pendulum)->value.lost;
                all[i].catches += held[i] * 0.05f / pendulum_ways;
            }
        }
    }
}

static void pendulum_stands(ecs* world, pendulum_pupil* all) {
    for (int i = 0; i < pendulum_all; i++) {
        pendulum_rest(world, all[i].e, 1, 0.2f, 0, 1);
    }
    pendulum_frames_run(world, pendulum_frames(5));
    for (int f = 0; f < pendulum_frames(5); f++) {
        pendulum_frames_run(world, 1);
        for (int i = 0; i < pendulum_all; i++) {
            const pendulum* p = &zox_get(all[i].e, Pendulum)->value;
            all[i].stands = p->lost ? 1 : float_max(all[i].stands, float2_length(p->tip));
        }
    }
}

static void pendulum_pushed(ecs* world, pendulum_pupil* all, float minutes, uint seed) {
    for (int i = 0; i < pendulum_all; i++) {
        pendulum_rest(world, all[i].e, 0, 0, pendulum_pushes, seed);
    }
    pendulum_frames_run(world, pendulum_frames(minutes * 60));
    for (int i = 0; i < pendulum_all; i++) {
        all[i].lost = zox_get(all[i].e, Pendulum)->value.lost;
    }
}

static void pendulum_print(const char* who, int kind, const pendulum_pupil* p) {
    zox_log("[tst] [metric] %s %.2f s late, %-16s catches [%.0f%%] loses its footing [%i] times, stands [%.1f] cm off", pendulum_names[kind / pendulum_lates],
        pendulum_late[kind % pendulum_lates], who, p->catches * 100, p->lost, p->stands * 100);
}

// how many brains do each of what's asked of them to pass (doc/plans/neurals.md)
static void pendulum_marks(int kind, const pendulum_pupil* all) {
    const pendulum_pupil* spring = all, *told = all + 1, *brains = all + pendulum_rules;
    const byte late = kind % pendulum_lates;
    int bigger = 0, seldomer = 0, stands = 0;
    for (int i = 0; i < pendulum_brains; i++) {
        bigger += late ? brains[i].catches > spring->catches && brains[i].catches >= told->catches * 0.9f : brains[i].catches >= spring->catches * 0.8f;
        seldomer += !late || brains[i].lost < spring->lost;
        stands += brains[i].stands < 0.01f;
    }
    zox_log("[tst] [metric] %s %.2f s late, of [%i] brains [%i] catch enough, [%i] lose it seldom enough, [%i] stand still", pendulum_names[kind / pendulum_lates],
        pendulum_late[late], pendulum_brains, bigger, seldomer, stands);
}

static void neural_pendulum_check(ecs* world) {
    static const char* const rules[] = { "spring", "told", "told, 3 frames on", "brain by hand" };
    const byte by[] = { pendulum_by_spring, pendulum_by_told, pendulum_by_told, pendulum_by_brain, pendulum_by_brain };
    pendulum_pupil all[pendulum_all] = { 0 };
    for (int i = 0; i < pendulum_all; i++) {
        const int kind = i / pendulum_each, own = i % pendulum_each;
        const float late = pendulum_late[kind % pendulum_lates];
        all[i].e = spawn_pendulum_brain(world, seed_stream(own + 1, 21), own == 3);
        brain_give_pendulum(world, all[i].e, by[int_min(own, pendulum_rules)], pendulum_heights[kind / pendulum_lates],
            late + (own == 2) * pendulum_thinks * pendulum_dt, pendulum_pushes, 1);
        zox_setv(all[i].e, NeuronRate, own < pendulum_rules ? 0 : pendulum_learns);
        zox_setm(all[i].e, TraceFade, powf(0.5f, 1 / (late / pendulum_dt + pendulum_thinks)));      // half is left once what it did is felt
    }
    pendulum_pushed(world, all, pendulum_school, 100);
    for (int i = 0; i < pendulum_all; i++) {
        zox_setm(all[i].e, NeuronRate, 0);
    }
    pendulum_pushed(world, all, 10, 7);
    pendulum_catches(world, all);
    pendulum_stands(world, all);
    for (int kind = 0; kind < pendulum_kinds; kind++) {
        const pendulum_pupil* of = &all[kind * pendulum_each];
        for (int i = 0; i < pendulum_each; i++) {
            pendulum_print(i < pendulum_rules ? rules[i] : "brain", kind, &of[i]);
        }
        pendulum_marks(kind, of);
        zox_tst_check(of[1].stands < 0.01f, "told how late it is, [%i] stands [%f] m off", kind, of[1].stands);
        for (int i = pendulum_rules; i < pendulum_each && pendulum_late[kind % pendulum_lates] < 0.1f; i++) {
            zox_tst_check(of[i].catches > of[3].catches * 0.8f, "[%i] learnt to catch [%f], by hand [%f]", kind, of[i].catches, of[3].catches);
        }
    }
    for (int i = 0; i < pendulum_all; i++) {
        zox_delete(all[i].e);
    }
}
