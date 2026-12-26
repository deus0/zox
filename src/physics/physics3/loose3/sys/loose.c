// The frame of the loose bodies and of those that stand by something, all of them together: who touches whom, what's held, then a
//  few passes over it all till no two move into each other and every hand has its hold
//  - what comes out is forces (Acceleration3D, Alpha3D), each push given back; their own steps move them (sys/acceleration.c)
//  - one that stands with nobody near is no more than a place here (sys/near.c); a loose one that nobody touches lies as its terrain has it
//  - who pushes whom is told once a frame (overlap_tell)
#define loose_passes 40             // at most: a few boxes settle in ten or so
#define loose_settled 0.001f        // metres a second: a pass that changes none more is the last

typedef struct {
    loose_body* bodies;
    loose_place* places;
    loose_pair* pairs;
    int place_count, pair_count;
    loose_contact* contacts;
    loose_hold* holds;
    int count, loose, contact_count, contacts_held, hold_count, holds_held;
} loose_frame;

static loose_contact* loose_contact_next(loose_frame* f) {
    if (f->contact_count == f->contacts_held) {
        f->contacts_held = f->contacts_held ? f->contacts_held * 2 : 32;
        f->contacts = zox_realloc(f->contacts, f->contacts_held * sizeof(loose_contact));
    }
    return &f->contacts[f->contact_count];
}

static int loose_index(const loose_frame* f, entity e) {
    for (int i = 0; i < f->loose; i++) {
        if (f->bodies[i].e == e) {
            return i;
        }
    }
    return -1;
}

// what one that stands holds
static void loose_holds_add(ecs* world, loose_frame* f, int holder) {
    if (!zox_has(f->bodies[holder].e, Grips3D)) {
        return;
    }
    Grips3D* grips = zox_getm(f->bodies[holder].e, Grips3D);
    for (int i = 0; i < grips->length; i++) {
        const int body = loose_index(f, grips->value[i].body);
        grips->value[i].force = grips->value[i].stopped = float3_zero;
        if (body < 0) {
            continue;
        }
        if (f->hold_count == f->holds_held) {
            f->holds_held = f->holds_held ? f->holds_held * 2 : 8;
            f->holds = zox_realloc(f->holds, f->holds_held * sizeof(loose_hold));
        }
        loose_hold* h = &f->holds[f->hold_count++];
        *h = (loose_hold) { .holder = holder, .body = body, .grip = &grips->value[i] };
        loose_hold_find(f->bodies, h);
        f->bodies[body].touched = f->bodies[holder].touched = f->bodies[body].stirred = 1;
    }
}

// in its arms it doesn't bump its holder: it's held off it
static byte loose_held_by(const loose_frame* f, int holder, int body) {
    for (int i = 0; i < f->hold_count; i++) {
        if (f->holds[i].holder == holder && f->holds[i].body == body && float3_equals(f->holds[i].grip->press, float3_zero)) {
            return 1;
        }
    }
    return 0;
}

static void loose_contacts_add(loose_frame* f, float dt) {
    for (int i = 0; i < f->pair_count; i++) {
        const int a = f->pairs[i].a, b = f->pairs[i].b;
        loose_contact* c = loose_contact_next(f);
        const byte stand = b >= f->loose;
        if (stand ? !loose_crowd_find(&f->bodies[a], &f->bodies[b], dt, c) :
            !loose_contact_find(&f->bodies[a], &f->bodies[b], dt, c) || (a >= f->loose && loose_held_by(f, a, b)))
        {
            continue;
        }
        c->a = a;
        c->b = b;
        f->bodies[a].touched = f->bodies[b].touched = 1;
        if (stand) {
            loose_crowd_way(c, f->bodies, dt);
        }
        const float up = float3_dot(c->normal, f->bodies[a].up);
        f->bodies[a].on_loose |= up > 0.7f;
        f->bodies[b].on_loose |= stand && up < -0.7f;
        f->bodies[a].rests |= up > 0.7f;
        f->bodies[b].rests |= up < -0.7f;
        f->bodies[a].stirred |= a >= f->loose;
        f->bodies[b].stirred |= a >= f->loose;
        f->contact_count++;
    }
    for (int a = 0; a < f->loose; a++) {
        loose_body* b = &f->bodies[a];
        if (b->grounded && (b->touched || float3_length(physics3_flatten(b->velocity, b->up)) > loose_still)) {
            loose_contact* c = loose_contact_next(f);
            loose_ground_find(b, dt, c);
            c->a = a;
            c->b = -1;
            b->touched = b->rests = 1;
            f->contact_count++;
        }
    }
}

// what a stirred one touches is too
static void loose_stir(loose_frame* f) {
    for (byte more = 1; more;) {
        more = 0;
        for (int i = 0; i < f->contact_count; i++) {
            const loose_contact* c = &f->contacts[i];
            if (c->b >= 0 && f->bodies[c->a].stirred != f->bodies[c->b].stirred) {
                f->bodies[c->a].stirred = f->bodies[c->b].stirred = more = 1;
            }
        }
    }
}

static void loose_solve(loose_frame* f, float dt) {
    float changed = 1;
    for (byte pass = 0; pass < loose_passes && changed > loose_settled; pass++) {
        changed = 0;
        for (int i = 0; i < f->hold_count; i++) {
            changed = fmaxf(changed, loose_hold_solve(&f->holds[i], f->bodies, dt));
        }
        // there and back again, so none of them always has the last word
        const byte back = pass & 1;
        for (int i = 0; i < f->contact_count; i++) {
            changed = fmaxf(changed, loose_contact_solve(&f->contacts[back ? f->contact_count - 1 - i : i], f->bodies, back));
        }
    }
    for (int i = 0; i < f->contact_count; i++) {
        if (f->contacts[i].b >= f->loose) {
            loose_crowd_stop(&f->contacts[i], f->bodies);
        } else {
            loose_contact_stop(&f->contacts[i], f->bodies);
        }
    }
    for (int i = 0; i < f->hold_count; i++) {
        loose_hold_stop(&f->holds[i], f->bodies, dt);
    }
    loose_stir(f);
    for (int i = 0; i < f->loose; i++) {
        loose_lie(&f->bodies[i], dt);
    }
    for (int i = 0; i < f->hold_count; i++) {
        f->holds[i].grip->force = float3_scale(f->holds[i].pushed, 1 / dt);
        f->holds[i].grip->off = float3_length(f->holds[i].off);
    }
}

// whoever pushes or is pushed by another hears of it
static void loose_tell(ecs* world, const loose_frame* f) {
    for (int i = 0; i < f->contact_count; i++) {
        const loose_contact* c = &f->contacts[i];
        float pressed = 0;
        for (int k = 0; k < c->count; k++) {
            pressed += c->pressed[k];
        }
        if (c->b >= 0 && pressed > 0) {
            overlap_tell(world, f->bodies[c->a].e, f->bodies[c->b].e);
            overlap_tell(world, f->bodies[c->b].e, f->bodies[c->a].e);
        }
    }
}

// where they all are, in the order the query has them. The paused aren't there
static void loose_places_add(iter* it, loose_frame* f, const float dt) {
    zox_sys_world();
    zox_sys_query();
    int room = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(Position3D);
        zox_sys_in_2(Bounds3D);
        zox_sys_in_2(Velocity3D);
        zox_sys_in_2(ClockDelta);
        zox_sys_in_2(Grips3D);
        zox_sys_in_2(OnLoose3D);
        const byte loose = it2.count && zox_has(it2.entities[0], Loose3D);
        room += it2.count;
        f->places = zox_realloc(f->places, room * sizeof(loose_place));
        for (int j = 0; j < it2.count; j++) {
            zox_sys_e_2();
            if (ClockDeltas_2 && ClockDeltas_2[j].value <= 0) {
                continue;
            }
            zox_sys_i_2(Position3D, position);
            zox_sys_i_2(Bounds3D, half);
            zox_sys_i_2(Velocity3D, velocity);
            f->places[f->place_count++] = (loose_place) {
                .e = e2,
                .at = position->value,
                .reach = float3_length(half->value) + float3_length(velocity->value) * dt + loose_near_more * 0.5f,
                .loose = loose,
                .wanted = loose || (Grips3Ds_2 && Grips3Ds_2[j].length) || (OnLoose3Ds_2 && OnLoose3Ds_2[j].value)
            };
        }
    }
    zox_sys_query_end();
}

// the bodies of who's wanted, the loose ones first, and their pairs by those, always in the same order
static void loose_bodies_add(ecs* world, loose_frame* f) {
    int count = 0;
    for (int i = 0; i < f->place_count; i++) {
        count += f->places[i].wanted;
    }
    if (!count) {
        return;
    }
    f->bodies = zox_malloc(count * sizeof(loose_body));
    for (byte stands = 0; stands < 2; stands++) {
        for (int i = 0; i < f->place_count; i++) {
            loose_place* place = &f->places[i];
            if (place->wanted && place->loose != stands) {
                place->index = f->count;
                f->bodies[f->count++] = loose_body_get(world, place->e, !stands);
            }
        }
        f->loose = stands ? f->loose : f->count;
    }
    for (int i = 0; i < f->pair_count; i++) {
        loose_pair* pair = &f->pairs[i];
        const loose_place* a = &f->places[pair->a];
        const loose_place* b = &f->places[pair->b];
        const byte turned = a->loose == b->loose ? a->index > b->index : a->loose;
        *pair = turned ? (loose_pair) { b->index, a->index } : (loose_pair) { a->index, b->index };
    }
    if (f->pair_count > 1) {
        qsort(f->pairs, f->pair_count, sizeof(loose_pair), loose_pair_order);
    }
}

void loose3_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (zox_stage_index(world)) {
        return;     // one worker has them all: on no entities of its own, every worker is given it
    }
    const float dt = (float) zox_delta_time;
    if (!(dt > 0) || dt > zox_physics_max_delta_time) {
        return;
    }
    loose_frame f = { 0 };
    loose_places_add(it, &f, dt);
    f.pair_count = loose_pairs_find(f.places, f.place_count, &f.pairs);
    loose_bodies_add(world, &f);
    if (f.count) {
        for (int i = f.loose; i < f.count; i++) {
            loose_holds_add(world, &f, i);
        }
        loose_contacts_add(&f, dt);
        loose_solve(&f, dt);
        for (int i = 0; i < f.count; i++) {
            const loose_body* b = &f.bodies[i];
            loose_body_set(world, b);
            if (!b->loose && (zox_has(b->e, OnLoose3D) ? zox_getv(b->e, OnLoose3D) != b->on_loose : b->on_loose)) {
                zox_setv(b->e, OnLoose3D, b->on_loose);
            }
        }
        loose_tell(world, &f);
    }
    void* used[] = { f.bodies, f.places, f.pairs, f.contacts, f.holds };
    for (byte i = 0; i < 5; i++) {
        if (used[i]) {
            zox_free(used[i]);
        }
    }
    zox_sys_on_end();
} zoxd_system(loose3_system);

void on_loose3_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(OnLoose3D);
    zox_sys_out(Grounded);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(OnLoose3D, on);
        zox_sys_o(Grounded, grounded);
        if (on->value) {
            grounded->value = ground_state_grounded;
        }
    }
    zox_sys_on_end();
} zoxd_system(on_loose3_system);
