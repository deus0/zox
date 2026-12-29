// A number is a thing's till the other side has heard that it went: packets that aren't in the journal name things by it, and one can come
//  before what the journal says of it
#define share_number_gone (~(ulong) 0)     // whose number it is by then: nothing's ID

static byte share_number_within(const trees_numbers* numbers, ulong number, ulong of) {
    for (uint depth = 0; number && number != of && depth < 256; depth++) {
        number = numbers->things[number - 1].parent;
    }
    return number == of;
}

// one went with all under it: that's said, not heard yet
static void share_keep_numbers(share_peer* peer, ulong number) {
    trees_numbers* numbers = &peer->told;
    for (ulong i = 1; i <= numbers->thing_count; i++) {
        trees_thing* thing = &numbers->things[i - 1];
        if (!thing->id || thing->id == share_number_gone || !share_number_within(numbers, i, number)) {
            continue;
        }
        if (peer->gone_count == peer->gone_capacity) {
            const size_t capacity = peer->gone_capacity ? peer->gone_capacity * 2 : 32;
            share_gone* gone = realloc(peer->gone, capacity * sizeof(*gone));
            if (!gone) {
                thing->id = share_number_gone;      // never another's: a number less, nothing wrong
                continue;
            }
            peer->gone = gone;
            peer->gone_capacity = capacity;
        }
        thing->id = share_number_gone;
        peer->gone[peer->gone_count++] = (share_gone) { .number = i };
    }
}

// what's said by now is in the journal, that ends at a place and was heard up to another: numbers whose end was heard are free
static void share_numbers_heard(share_peer* peer, uint ends, uint heard) {
    size_t kept = 0;
    for (size_t i = 0; i < peer->gone_count; i++) {
        share_gone gone = peer->gone[i];
        if (!gone.went) {
            gone.went = 1;
            gone.place = ends;
        }
        if ((int) (heard - gone.place) >= 0) {
            peer->told.things[gone.number - 1] = (trees_thing) { 0 };
        } else {
            peer->gone[kept++] = gone;
        }
    }
    peer->gone_count = kept;
}
