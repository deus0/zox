// tst: sharing_copies, a thing told to a peer comes to another as it was, changes there and goes
//  - in one world: what one peer was told is kept, the things deleted, then said by another peer
//  - sharing_broken: every byte of it changed in turn, and cut short everywhere. What can't be read ends that peer, nothing else
//  - sharing_behind: what changed while a peer had too much on its way is as it is now after, links to it too. A thing too
//    big for an entry isn't told, and is once it's smaller
//  - sharing_between: a member goes and comes back as one is told whole, and another goes as the notes of that are read. All have it as it is
//    after
//  - no systems: what they'd call is called here
//  - run: bash bsh/tst.sh sharing_copies

static byte zox_tst_sharing_ready(ecs* world) {
    (void) world;
    return 1;
}

entity zox_tst_sharing_peer(ecs* world) {
    const entity e = zox_new();
    share_peer* peer = calloc(1, sizeof(share_peer));
    peer->asked = peer->opened = 1;
    zox_setv(e, SharePeer, peer);
    return e;
}

static void zox_tst_sharing_identify(ecs* world) {
    entity_array_d* definitions = zox_each_collect(world, zox_id(Shared));
    entity_array_d* identify = zox_each_collect(world, zox_id(ShareIdentify));
    for (size_t j = 0; j < identify->size; j++) {
        share_identify(world, definitions, identify->data[j]);
        zox_remove(identify->data[j], ShareIdentify);
    }
    dispose_entity_array_d(identify);
    dispose_entity_array_d(definitions);
}

// what was noted turned to be read
static void zox_tst_sharing_turn(ecs* world) {
    entity_array_d* things = zox_each_collect(world, zox_id(ShareDirty));
    for (size_t j = 0; j < things->size; j++) {
        if (zox_has(things->data[j], ShareUpdate)) {
            continue;   // its last ones are still to be read
        }
        share_turn(zox_getv(things->data[j], ShareNotes));
        zox_remove(things->data[j], ShareDirty);
        zox_add(things->data[j], ShareUpdate);
    }
    dispose_entity_array_d(things);
}

// every peer told of it
static void zox_tst_sharing_read(ecs* world) {
    entity_array_d* peers = zox_each_collect(world, zox_id(SharePeer));
    for (size_t j = 0; j < peers->size; j++) {
        share_tell_all(world, peers->data[j], zox_getv(peers->data[j], SharePeer));
    }
    dispose_entity_array_d(peers);
    entity_array_d* things = zox_each_collect(world, zox_id(ShareUpdate));
    for (size_t j = 0; j < things->size; j++) {
        zox_remove(things->data[j], ShareUpdate);
    }
    dispose_entity_array_d(things);
}

// all that's noted told, IDs given first to what lacks them
static void zox_tst_sharing_frame(ecs* world) {
    share_watch(world);
    for (byte i = 0; i < 2; i++) {
        zox_tst_sharing_turn(world);
        zox_tst_sharing_read(world);
        zox_tst_sharing_identify(world);
    }
}

// what a peer has been told since the last time
trees_buffer zox_tst_sharing_told(ecs* world, entity e) {
    zox_tst_sharing_frame(world);
    share_peer* peer = zox_getv(e, SharePeer);
    const trees_buffer told = peer->out;
    peer->out = (trees_buffer) { 0 };
    return told;
}

void zox_tst_sharing_say(ecs* world, entity e, const trees_buffer* told, size_t length) {
    share_peer* peer = zox_getv(e, SharePeer);
    trees_put(&peer->in, told->data, length);
    share_hear(world, e);
}

static entity zox_tst_sharing_part(ecs* world, entity thing) {
    entity part = 0;
    zox_each_child(world, thing, zox_id(ShareTestInt), child) {
        part = zox_get_link(world, child, SharedSource) ? child : part;
    }
    return part;
}

static void zox_tst_sharing_list(ecs* world, entity e, int length) {
    ShareTestList list = { 0 };
    initialize_ShareTestList(&list, length);
    for (int i = 0; i < length; i++) {
        list.value[i] = i + 7;
    }
    zox_set_ptr(e, ShareTestList, list);
    dispose_ShareTestList(&list);
}

static byte zox_tst_sharing_list_is(ecs* world, entity e, int length) {
    const ShareTestList* list = zox_get(e, ShareTestList);
    byte same = list && list->length == length;
    for (int i = 0; same && i < length; i++) {
        same = list->value[i] == i + 7;
    }
    return same;
}

// a thing with a value of each sort, linked to another nobody's told of
static entity zox_tst_sharing_thing(ecs* world, entity kind, entity other) {
    const entity thing = zox_ins(world, kind);
    zox_setv(thing, ShareTestInt, 10);
    zox_setv(thing, ShareTestOwn, 5);
    zox_setv(thing, ShareTestPlace, ((float3) { 1, -2, 3.5f }));
    zox_set(thing, ShareTestText, { "a name" });
    zox_tst_sharing_list(world, thing, 5);
    zox_add(thing, ShareTestTag);
    zox_link(world, thing, ShareTestLink, other);
    zox_link(world, thing, ShareTestLinks, other);
    zox_link(world, thing, ShareTestLinks, zox_tst_sharing_part(world, thing));
    zox_setv(zox_tst_sharing_part(world, thing), ShareTestInt, 20);
    share(world, thing);
    return thing;
}

void zox_tst_sharing_copies_check(ecs* world) {
    const entity kind = zox_tst_sharing_kind(world);
    const entity to = zox_tst_sharing_peer(world);
    const entity other = zox_new();
    zox_setv(other, ShareTestInt, 30);
    entity thing = zox_tst_sharing_thing(world, kind, other);
    trees_buffer said[5];
    said[0] = zox_tst_sharing_told(world, to);
    const ulong part_id = zox_getv(zox_tst_sharing_part(world, thing), ID);
    // set twice, one comes with a value set only after, one goes
    zox_setv(thing, ShareTestInt, 11);
    zox_setv(thing, ShareTestInt, 12);
    zox_tst_sharing_list(world, thing, 0);
    zox_remove(thing, ShareTestTag);
    const entity made = zox_new();
    zox_set_parent(world, made, thing);
    zox_setv(made, ShareTestInt, 40);
    zox_unlink(world, thing, ShareTestLinks, zox_tst_sharing_part(world, thing));
    zox_delete(zox_tst_sharing_part(world, thing));
    said[1] = zox_tst_sharing_told(world, to);
    const ulong made_id = zox_getv(made, ID);
    const trees_buffer quiet = zox_tst_sharing_told(world, to);
    zox_tst_check(!quiet.length, "nothing changed and [%zu] bytes went", quiet.length);
    share(world, other);
    said[2] = zox_tst_sharing_told(world, to);
    // one of the first's to the second, which its other link is to: it's the same one after
    zox_link(world, thing, ShareTestLinks, made);
    zox_set_parent(world, made, other);
    said[3] = zox_tst_sharing_told(world, to);
    const ulong thing_id = zox_getv(thing, ID), other_id = zox_getv(other, ID);
    share_peer* told = zox_getv(to, SharePeer);
    const size_t numbers = told->told.thing_count;
    // its numbers are nobody else's till it's heard that it went
    const ulong number = trees_thing_number(&told->told, thing_id);
    zox_delete(thing);
    zox_tst_check(number && told->told.things[number - 1].id && told->gone_count, "a gone thing's number is free before that's heard");
    share_numbers_heard(told, 100, 99);
    zox_tst_check(told->told.things[number - 1].id, "it's free, though all but the last byte was heard");
    share_numbers_heard(told, 200, 100);
    zox_tst_check(!told->told.things[number - 1].id && !told->gone_count, "it was heard and its number isn't free");
    thing = zox_tst_sharing_thing(world, kind, other);
    zox_setv(thing, ShareTestInt, 13);
    said[4] = zox_tst_sharing_told(world, to);
    zox_tst_check(told->told.thing_count <= numbers + 1, "[%zu] numbers for what [%zu] did for, a gone one's aren't used again",
        told->told.thing_count, numbers);
    const ulong last_id = zox_getv(thing, ID);
    zox_delete(thing);
    zox_delete(other);
    zox_delete(to);
    zox_tst_check(!resolve_entity_id(world, thing_id) && !resolve_entity_id(world, made_id), "it's still here");

    const entity from = zox_tst_sharing_peer(world);
    zox_tst_sharing_say(world, from, &said[0], said[0].length);
    const entity copy = resolve_entity_id(world, thing_id), part = resolve_entity_id(world, part_id);
    zox_tst_check(copy && zox_getp(world, copy) == kind && zox_getv(copy, ShareTestInt) == 10 && !zox_has(copy, ShareTestOwn) &&
        float3_equals(zox_getv(copy, ShareTestPlace), ((float3) { 1, -2, 3.5f })) &&
        !strcmp(zox_get(copy, ShareTestText)->value, "a name") && zox_tst_sharing_list_is(world, copy, 5) && zox_has(copy, ShareTestTag) && !zox_has(copy, Loading) &&
        zox_get_link(world, copy, OwnerLink) == from, "a thing came other than it was");
    zox_tst_check(part && zox_get_parent(world, part) == copy && zox_get_children_count(world, copy) == 1 &&
        zox_getv(part, ShareTestInt) == 20, "its prefab's part came other than it was");
    if (!copy || !part) {
        return;
    }
    zox_tst_check(!zox_get_link(world, copy, ShareTestLink) && zox_get_links_count(world, copy, ShareTestLinks) == 1 &&
        zox_is_linked(world, copy, ShareTestLinks, part), "its links aren't what's here of them");
    zox_tst_sharing_say(world, from, &said[1], said[1].length);
    const entity came = resolve_entity_id(world, made_id);
    zox_tst_check(zox_getv(copy, ShareTestInt) == 12 && zox_tst_sharing_list_is(world, copy, 0) && !zox_has(copy, ShareTestTag) && !zox_alive(part) && came &&
        zox_get_parent(world, came) == copy && zox_getv(came, ShareTestInt) == 40, "its changes came other than they were");
    zox_tst_sharing_say(world, from, &said[2], said[2].length);
    const entity friend = resolve_entity_id(world, other_id);
    zox_tst_check(friend && zox_get_link(world, copy, ShareTestLink) == friend && zox_is_linked(world, copy, ShareTestLinks, friend),
        "a link didn't find who it waited for");
    zox_tst_sharing_say(world, from, &said[3], said[3].length);
    const entity moved = resolve_entity_id(world, made_id);
    zox_tst_check(moved && zox_get_parent(world, moved) == friend && zox_getv(moved, ShareTestInt) == 40 &&
        zox_is_linked(world, copy, ShareTestLinks, moved), "one that went from a thing to another isn't there, or lost its link");

    const int fails = zox_tst_fails;
    zox_setv(friend, ShareTestInt, 99);
    const byte caught = zox_tst_fails == fails + 1;
    zox_tst_fails = fails;      // that one was asked for
    zox_tst_check(caught, "a copy was set here and nobody said so");
    zox_setv(friend, ShareTestOwn, 1);
    zox_tst_check(zox_tst_fails == fails, "a value that isn't shared was taken for one");

    zox_tst_sharing_say(world, from, &said[4], said[4].length);
    zox_tst_check(!zox_alive(copy) && !resolve_entity_id(world, thing_id) && resolve_entity_id(world, last_id) &&
        !zox_has(from, ShareBroken), "one that went is here, or the next with its number isn't");
    // somebody else's word: another peer's now
    const entity last = resolve_entity_id(world, last_id), another = zox_tst_sharing_peer(world);
    zox_set_link(world, last, OwnerLink, another);
    share_peer* heard = zox_getv(from, SharePeer);
    trees_buffer changes = { .form = share_form(&heard->heard, 0) }, entry = { 0 }, out = { 0 };
    trees_put_number(&entry, trees_thing_number(&heard->heard, last_id));
    trees_patch_header(&changes, trees_patch_batch_fields);
    trees_put_id(&changes, last_id);
    zox_add(zox_id(Shared), ShareApplying);
    zox_setv(last, ShareTestInt, 77);
    trees_write_definition(world, &changes, last, zox_id(ShareTestInt), 0, 1, 1);
    zox_setv(last, ShareTestInt, 13);
    zox_remove(zox_id(Shared), ShareApplying);
    trees_put_byte(&changes, trees_end);
    trees_put(&entry, changes.data, changes.length);
    share_put(&out, share_entry_changes, entry.data, entry.length);
    zox_tst_sharing_say(world, from, &out, out.length);
    zox_tst_check(!zox_has(from, ShareBroken) && zox_getv(last, ShareTestInt) == 13, "a peer that isn't its owner changed a thing");
    zox_set_link(world, last, OwnerLink, from);
    zox_tst_sharing_say(world, from, &out, out.length);
    zox_tst_check(zox_getv(last, ShareTestInt) == 77, "its owner didn't");
    zox_delete(from);
    zox_tst_check(!zox_alive(last), "a peer went and its thing stayed");
    zox_delete(another);
    for (byte i = 0; i < 5; i++) {
        free(said[i].data);
    }
    free(changes.data);
    free(entry.data);
    free(out.data);
    zox_delete(kind);
}

void zox_tst_sharing_behind_check(ecs* world) {
    const entity kind = zox_tst_sharing_kind(world);
    const entity to = zox_tst_sharing_peer(world);
    share_peer* told = zox_getv(to, SharePeer);
    const entity big = zox_new(), linked = zox_new();
    zox_setv(big, ShareTestInt, 1);
    share(world, big);
    zox_link(world, linked, ShareTestLink, big);
    share(world, linked);
    trees_buffer said = zox_tst_sharing_told(world, to);
    told->behind = 1;
    zox_setv(big, ShareTestInt, 2);
    trees_buffer more = zox_tst_sharing_told(world, to);
    zox_tst_check(!more.length, "a peer that's behind was told [%zu] bytes more", more.length);
    told->behind = 0;
    told->whole = 1;
    more = zox_tst_sharing_told(world, to);
    trees_put(&said, more.data, more.length);
    free(more.data);

    entity members[3000];
    for (int i = 0; i < 3000; i++) {
        members[i] = zox_new();
        zox_set(members[i], ShareTestText, { "fifteen letters" });
        zox_set_parent(world, members[i], big);
    }
    zox_log("the next error is what's tested");
    trees_buffer big_said = zox_tst_sharing_told(world, to);
    zox_tst_check(!trees_thing_number(&told->told, zox_getv(big, ID)), "a thing too big for an entry was told");
    for (int i = 0; i < 3000; i++) {
        zox_delete(members[i]);
    }
    zox_setv(big, ShareTestInt, 3);
    more = zox_tst_sharing_told(world, to);
    const ulong big_id = zox_getv(big, ID), linked_id = zox_getv(linked, ID);
    zox_delete(big);
    zox_delete(linked);
    zox_delete(to);

    const entity from = zox_tst_sharing_peer(world);
    zox_tst_sharing_say(world, from, &said, said.length);
    const entity copy = resolve_entity_id(world, linked_id), caught_up = resolve_entity_id(world, big_id);
    zox_tst_check(copy && caught_up && zox_getv(caught_up, ShareTestInt) == 2 && zox_get_link(world, copy, ShareTestLink) == caught_up,
        "what changed while a peer was behind isn't as it is, or a link to it is lost");
    zox_tst_sharing_say(world, from, &big_said, big_said.length);
    zox_tst_check(copy && !resolve_entity_id(world, big_id) && !zox_get_link(world, copy, ShareTestLink) &&
        !zox_has(from, ShareBroken), "one that got too big is still here");
    zox_tst_sharing_say(world, from, &more, more.length);
    const entity came = resolve_entity_id(world, big_id);
    zox_tst_check(came && zox_getv(came, ShareTestInt) == 3 && zox_get_link(world, copy, ShareTestLink) == came,
        "one told again isn't as it is, or a link to it is lost");
    free(said.data);
    free(big_said.data);
    free(more.data);
    zox_delete(from);
    zox_delete(kind);
}

void zox_tst_sharing_between_check(ecs* world) {
    const entity kind = zox_tst_sharing_kind(world);
    const entity first = zox_tst_sharing_peer(world), second = zox_tst_sharing_peer(world);
    share_peer* late = zox_getv(second, SharePeer);
    late->asked = 0;
    const entity thing = zox_ins(world, kind), other = zox_ins(world, kind), made = zox_new(), under = zox_new(), away = zox_new();
    zox_setv(thing, ShareTestInt, 10);
    zox_setv(other, ShareTestInt, 30);
    zox_setv(under, ShareTestInt, 41);
    zox_set_parent(world, under, made);
    zox_set_parent(world, made, thing);
    zox_setv(made, ShareTestInt, 40);
    share(world, thing);
    share(world, other);
    trees_buffer said[2];
    said[0] = zox_tst_sharing_told(world, first);
    // a member is out of it as the second is told whole, and back before what's noted of that is read. The first had it all along
    zox_set_parent(world, made, away);
    late->asked = late->whole = 1;
    zox_tst_sharing_read(world);
    zox_tst_check(trees_thing_number(&late->told, share_id(world, thing)) && !trees_thing_number(&late->told, share_id(world, made)),
        "one told late was told of what isn't in it");
    zox_set_parent(world, made, thing);
    zox_tst_sharing_turn(world);
    // noted after, and there as the first notes are read: the lower one gone to the other thing
    zox_set_parent(world, under, other);
    zox_setv(under, ShareTestInt, 43);
    zox_tst_check(zox_has(thing, ShareDirty) && zox_has(thing, ShareUpdate), "what came as its notes are read isn't noted apart");
    trees_buffer more = zox_tst_sharing_told(world, first);
    trees_put(&said[0], more.data, more.length);
    free(more.data);
    said[1] = zox_tst_sharing_told(world, second);
    const ulong thing_id = zox_getv(thing, ID), other_id = zox_getv(other, ID), made_id = zox_getv(made, ID), under_id = zox_getv(under, ID);
    zox_delete(thing);
    zox_delete(other);
    zox_delete(first);
    zox_delete(second);
    zox_delete(away);
    for (byte i = 0; i < 2; i++) {
        const entity from = zox_tst_sharing_peer(world);
        zox_tst_sharing_say(world, from, &said[i], said[i].length);
        const entity copy = resolve_entity_id(world, thing_id), made_copy = resolve_entity_id(world, made_id);
        const entity under_copy = resolve_entity_id(world, under_id), other_copy = resolve_entity_id(world, other_id);
        zox_tst_check(!zox_has(from, ShareBroken) && copy && other_copy && made_copy && under_copy &&
            zox_get_parent(world, made_copy) == copy && zox_getv(made_copy, ShareTestInt) == 40 && zox_get_children_count(world, copy) == 2 &&
            zox_get_parent(world, under_copy) == other_copy && zox_getv(under_copy, ShareTestInt) == 43 &&
            zox_get_children_count(world, other_copy) == 2, "%s has it other than it is", i ? "one told late" : "the first");
        zox_delete(from);
        free(said[i].data);
    }
    zox_delete(kind);
}

static byte zox_tst_sharing_taken(ecs* world, const trees_buffer* said, size_t length) {
    const entity from = zox_tst_sharing_peer(world);
    zox_tst_sharing_say(world, from, said, length);
    const byte taken = !zox_has(from, ShareBroken);
    zox_delete(from);
    return taken;
}

// some of what a peer was told, then what it's told now
static trees_buffer zox_tst_sharing_then(ecs* world, entity e, const trees_buffer* said) {
    trees_buffer all = { 0 }, more = zox_tst_sharing_told(world, e);
    trees_put(&all, said->data, said->length);
    trees_put(&all, more.data, more.length);
    free(more.data);
    return all;
}

void zox_tst_sharing_broken_check(ecs* world) {
    const entity kind = zox_tst_sharing_kind(world);
    const entity to = zox_tst_sharing_peer(world);
    const entity other = zox_new(), made = zox_new();
    zox_setv(other, ShareTestInt, 30);
    share(world, other);
    const entity thing = zox_tst_sharing_thing(world, kind, other);
    trees_buffer said = zox_tst_sharing_told(world, to);
    const size_t first = said.length;
    zox_set_parent(world, made, thing);
    zox_setv(made, ShareTestInt, 40);
    zox_setv(thing, ShareTestInt, 11);
    zox_delete(zox_tst_sharing_part(world, thing));
    trees_buffer more = zox_tst_sharing_told(world, to);
    trees_put(&said, more.data, more.length);
    free(more.data);
    // a place that's nowhere, one out of any world, a text without an end
    trees_buffer odd[3];
    ShareTestText endless;
    memset(&endless, 88, sizeof(endless));
    zox_setv(thing, ShareTestPlace, ((float3) { 0, NAN, 0 }));
    odd[0] = zox_tst_sharing_then(world, to, &said);
    zox_setv(thing, ShareTestPlace, ((float3) { 0, 1e30f, 0 }));
    odd[1] = zox_tst_sharing_then(world, to, &said);
    zox_setv(thing, ShareTestPlace, float3_zero);
    zox_set_id_bytes(thing, zox_id(ShareTestText), sizeof(endless), &endless);
    odd[2] = zox_tst_sharing_then(world, to, &said);
    const ulong thing_id = zox_getv(thing, ID);
    // one of a prefab nobody may have made: it isn't told
    const entity secret = zox_new();
    zox_make_prefab(secret);
    zox_set_name(secret, "sharing_secret");
    const entity hidden = zox_ins(world, secret);
    share(world, hidden);
    more = zox_tst_sharing_told(world, to);
    size_t at = 0;
    byte kinds = 0;
    trees_cursor entry;
    for (byte type; share_next_entry(&more, &at, &type, &entry);) {
        kinds |= type == share_entry_tree;
    }
    zox_tst_check(!kinds, "a thing of a prefab that isn't share_kind was told");
    free(more.data);
    // and here it's refused, said by its name
    trees_numbers numbers = { 0 };
    trees_buffer tree = { .form = share_form(&numbers, 0) };
    tree.form.takes = NULL;
    more = (trees_buffer) { 0 };
    byte ok = trees_encode(world, &tree, hidden, hidden, 0, 0, 1);
    ok = ok && share_put(&more, share_entry_names, numbers.fresh.data, numbers.fresh.length) &&
        share_put(&more, share_entry_tree, tree.data, tree.length);
    zox_delete(hidden);
    zox_tst_check(ok && !zox_tst_sharing_taken(world, &more, more.length), "a peer had a thing made from any prefab");
    free(more.data);
    free(tree.data);
    trees_numbers_free(&numbers);
    zox_delete(thing);
    zox_delete(other);
    zox_delete(to);

    zox_tst_check(zox_tst_sharing_taken(world, &said, said.length), "the whole of it was refused");
    zox_tst_check(!zox_tst_sharing_taken(world, &odd[0], odd[0].length) && !zox_tst_sharing_taken(world, &odd[1], odd[1].length),
        "a place that's nowhere was taken");
    const entity from = zox_tst_sharing_peer(world);
    zox_tst_sharing_say(world, from, &odd[2], odd[2].length);
    const entity ended = resolve_entity_id(world, thing_id);
    zox_tst_check(ended && zox_get(ended, ShareTestText)->value[0] == 88 && !zox_get(ended, ShareTestText)->value[15],
        "a text without an end was taken as it is");
    zox_delete(from);
    for (byte i = 0; i < 3; i++) {
        free(odd[i].data);
    }
    entity_array_d* before = zox_each_collect(world, zox_id(ID));
    int refused = 0;
    for (size_t i = 0; i < said.length; i++) {
        const byte was = said.data[i];
        const byte flips[] = { 1, 0x80, 0xff };
        for (byte j = 0; j < 3; j++) {
            said.data[i] = was ^ flips[j];
            refused += !zox_tst_sharing_taken(world, &said, said.length);
        }
        said.data[i] = was;
    }
    zox_tst_check(refused, "nothing was refused of [%zu] bytes, each wrong in turn", said.length);
    for (size_t i = 0; i < first; i++) {
        zox_tst_sharing_taken(world, &said, i);
    }
    entity_array_d* after = zox_each_collect(world, zox_id(ID));
    zox_tst_check(after->size == before->size, "[%zu] were left behind", after->size - before->size);
    dispose_entity_array_d(before);
    dispose_entity_array_d(after);
    zox_tst_check(zox_tst_sharing_taken(world, &said, said.length), "the whole of it was refused after them");
    free(said.data);
    zox_delete(kind);
    zox_delete(secret);
}
