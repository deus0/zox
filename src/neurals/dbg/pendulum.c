// a pendulum on a brain, which keeps it up: its centre tips off its feet as gravity has it, and they press back somewhere under them
//  - an ask reaches its feet as late as it's set to (PendulumAsks). Where they press is exact, any frame rate goes the same way
//  - today's rule (balance_system) is a spring: it presses twice as far as where it would come to rest. Told, it first reckons that from
//    what it has asked already
//  - a brain's first 6 neurons feel how far it's off and how fast it goes, aside and ahead, and where its feet press, all by its feet's
//    reach. It does one of 5: nothing, ahead, back, left, right. One that learns by what it picked, others by how likely each is
//  - it's praised for how much nearer to rest it is than if it had done nothing, and blamed for losing its footing. Then it's put upright again
#define pendulum_dt (1 / 60.0f)
#define pendulum_senses 6
#define pendulum_does 5
#define pendulum_side 0.24f         // of its height: how far its feet reach aside from its middle
#define pendulum_ahead 0.11f        // and ahead
#define pendulum_correct 2.0f       // how far past where it would rest a rule presses (balance_correct, and 1)
#define pendulum_push_every 2.0f    // seconds
#define pendulum_blame 3.0f         // for losing its footing, where 1 is a frame of all its feet can do on the edge of it

static inline float pendulum_rate(const pendulum* p) {
    return sqrtf(9.8f / p->height);
}

static inline float2 pendulum_feet(const pendulum* p) {
    return (float2) { p->height * pendulum_side, p->height * pendulum_ahead };
}

static inline float2 pendulum_clamp(float2 v, float2 most) {
    return (float2) { clampf(v.x, -most.x, most.x), clampf(v.y, -most.y, most.y) };
}

// where it would come to rest, if its feet pressed there
static inline float2 pendulum_rests(const pendulum* p) {
    return float2_add(p->tip, float2_multiply_float(p->tipping, 1 / pendulum_rate(p)));
}

// how far off its feet that is, 1 is where they can't bring it back from
static inline float pendulum_off(const pendulum* p) {
    const float2 rests = pendulum_rests(p), feet = pendulum_feet(p);
    return float_max(fabsf(rests.x) / feet.x, fabsf(rests.y) / feet.y);
}

// how much what it does is worth: from where it would rest a frame ago to now, over what no press at all had made of it. 1 is all its
//  feet can do, on the very edge of falling
static float pendulum_praise(const pendulum* p, float2 was) {
    const float2 rests = pendulum_rests(p), feet = pendulum_feet(p);
    const float grows = expf(pendulum_rate(p) * pendulum_dt);
    const float2 now = { rests.x / feet.x, rests.y / feet.y }, left = { was.x * grows / feet.x, was.y * grows / feet.y };
    return (left.x * left.x + left.y * left.y - now.x * now.x - now.y * now.y) / (grows * grows - 1);
}

// a frame of it, its feet pressing there
static void pendulum_swing(pendulum* p, float2 press) {
    const float rate = pendulum_rate(p), c = coshf(rate * pendulum_dt), s = sinhf(rate * pendulum_dt);
    const float2 off = float2_sub(p->tip, press), tipping = p->tipping;
    p->press = press;
    p->tip = float2_add(press, float2_add(float2_multiply_float(off, c), float2_multiply_float(tipping, s / rate)));
    p->tipping = float2_add(float2_multiply_float(off, rate * s), float2_multiply_float(tipping, c));
}

// pushed that way, by this much of the most its feet could hold from rest
static void pendulum_push(pendulum* p, float angle, float hard) {
    const float2 way = { cosf(angle), sinf(angle) }, feet = pendulum_feet(p);
    const float most = float_min(feet.x / float_max(fabsf(way.x), 1e-4f), feet.y / float_max(fabsf(way.y), 1e-4f));
    p->tipping = float2_add(p->tipping, float2_multiply_float(way, hard * most * pendulum_rate(p)));
    p->pushed++;
}

static float2 pendulum_rule(const pendulum* p, const PendulumAsks* asks) {
    pendulum then = *p;
    for (int i = 0; p->by == pendulum_by_told && i < asks->length; i++) {
        pendulum_swing(&then, asks->value[i]);
    }
    return pendulum_clamp(float2_multiply_float(pendulum_rests(&then), pendulum_correct), pendulum_feet(p));
}

// how much of each a brain does
static float2 pendulum_brain(const pendulum* p, const BrainChances* chances, int action, byte learns) {
    float does[pendulum_does] = { 0 };
    for (int i = 0; i < pendulum_does && chances && i < chances->length; i++) {
        does[i] = learns ? i == action : chances->value[i];
    }
    const float2 feet = pendulum_feet(p);
    // pressing ahead is what brings one back that tips ahead
    return (float2) { (does[4] - does[3]) * feet.x, (does[1] - does[2]) * feet.y };
}

static void pendulum_feel(ecs* world, entity brain, const pendulum* p) {
    const float2 feet = pendulum_feet(p);
    const float rate = pendulum_rate(p);
    const float felt[pendulum_senses] = { p->tip.x / feet.x, p->tip.y / feet.y, p->tipping.x / rate / feet.x, p->tipping.y / rate / feet.y,
        p->press.x / feet.x, p->press.y / feet.y };
    const ordered_children neurons = zox_get_ordered_children(world, brain);
    for (int i = 0; i < pendulum_senses && i < neurons.length; i++) {
        zox_setm(neurons.value[i], NeuronSense, felt[i]);
    }
}

// asked to press there, a frame goes by. What that's worth
static float pendulum_step(pendulum* p, PendulumAsks* asks, float2 ask) {
    const int last = asks->length - 1;
    const float2 press = last < 0 ? ask : asks->value[0], was = pendulum_rests(p);
    if (last >= 0) {
        memmove(asks->value, asks->value + 1, last * sizeof(float2));
        asks->value[last] = ask;
    }
    pendulum_swing(p, press);
    const float praise = pendulum_praise(p, was);
    p->wait -= pendulum_dt;
    if (p->pushes > 0 && p->wait <= 0) {
        const float angle = seed_next(&p->seed) / 4294967296.0f * 2 * (float) M_PI;
        pendulum_push(p, angle, seed_next(&p->seed) / 4294967296.0f * p->pushes);
        p->wait = pendulum_push_every;
    }
    if (pendulum_off(p) < 1) {
        return praise;
    }
    p->lost++;
    p->tip = p->tipping = p->press = float2_zero;
    memset(asks->value, 0, asks->length * sizeof(float2));
    return praise - pendulum_blame;
}

// by its brain's frames: paused it hangs there too
void pendulum_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(BrainChances);
    zox_sys_in(BrainAction);
    zox_sys_in(NeuronRate);
    zox_sys_out(Pendulum);
    zox_sys_out(PendulumAsks);
    zox_sys_out(BrainReward);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PendulumAsks, asks);
        pendulum* p = &Pendulum_[i].value;
        const byte learns = NeuronRate_ && NeuronRate_[i].value > 0;
        for (int f = 0; f < frames; f++) {
            const float praise = pendulum_step(p, asks, p->by ? pendulum_rule(p, asks) : pendulum_brain(p, &BrainChances_[i], BrainAction_[i].value, learns));
            BrainReward_[i].value += p->by ? 0 : praise;      // nothing to learn from what a rule did
        }
        pendulum_feel(world, e, p);
    }
    zox_sys_on_end();
} zoxd_system(pendulum_system);

// a brain given one to keep up, or to watch a rule do it (by). late: seconds
void brain_give_pendulum(ecs* world, entity brain, byte by, float height, float late, float pushes, uint seed) {
    PendulumAsks asks = { 0 };
    initialize_PendulumAsks(&asks, (int) roundf(late / pendulum_dt));
    if (asks.length) {
        memset(asks.value, 0, asks.length * sizeof(float2));
    }
    zox_set_ptr(brain, PendulumAsks, asks);
    dispose_PendulumAsks(&asks);
    zox_set(brain, Pendulum, { { .height = height, .pushes = pushes, .by = by, .seed = seed, .wait = pendulum_push_every } });
    zox_enable(zox_id(pendulum_system));
}

static const char* const pendulum_rules_names[] = { "brain", "spring", "told" };

// height 0.9 late 0.07 pushes 0.8 by spring, any of them left out
static byte brain_do_pendulum(ecs* world, entity brain, char** save) {
    float height = 0.9f, late = 0, pushes = 0.5f;
    byte by = pendulum_by_brain;
    for (char* word = strtok_r(NULL, " ", save); word; word = strtok_r(NULL, " ", save)) {
        const char* what = strtok_r(NULL, " ", save);
        float* value = !strcmp(word, "height") ? &height : !strcmp(word, "late") ? &late : !strcmp(word, "pushes") ? &pushes : NULL;
        if (value ? !brain_read_number(what, value) : !what || strcmp(word, "by")) {
            return 0;
        }
        while (!value && strcmp(what, pendulum_rules_names[by])) {
            if (++by > pendulum_by_told) {
                return 0;
            }
        }
    }
    if (height <= 0 || late < 0) {
        return 0;
    }
    brain_give_pendulum(world, brain, by, height, late, pushes, zox_getv(brain, Seed));
    return 1;
}

static void brain_write_pendulum(ecs* world, entity brain, FILE* stream) {
    const pendulum* p = &zox_get(brain, Pendulum)->value;
    fprintf(stream, "pendulum height %g late %.3g pushes %g by %s  # lost its footing %i times, pushed %i. %+.1f cm aside, %+.1f ahead\n", p->height,
        zox_get(brain, PendulumAsks)->length * pendulum_dt, p->pushes, pendulum_rules_names[p->by], p->lost, p->pushed, p->tip.x * 100, p->tip.y * 100);
}
