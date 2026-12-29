// A peer that joined is told every edit there is, so it can go on without its host: those nearest it first, a piece at a time
#define edits_ahead 8192        // bytes in its journal: more waits till those are heard, what's said meanwhile isn't behind them all

typedef struct {
    entity e;
    float far;
} edits_place_far;

static int edits_place_order(const void* left, const void* right) {
    const float a = ((const edits_place_far*) left)->far, b = ((const edits_place_far*) right)->far;
    return (a < b) - (a > b);       // the nearest last: they're taken from the end
}

static void edits_tell_all(ecs* world, entity peer, entity terrain) {
    const int3_hashmap* map = zox_get(terrain, EditsLinks)->value;
    const float size = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    const float3 at = zox_getv(peer, NetPosition);
    uint count = 0;
    for (uint b = 0; b < map->size; b++) {
        for (const int3_hashmap_pair* pair = map->data[b]; pair; pair = pair->next) {
            count++;
        }
    }
    edits_place_far* places = malloc((count + 1) * sizeof(edits_place_far));
    count = 0;
    for (uint b = 0; b < map->size; b++) {
        for (const int3_hashmap_pair* pair = map->data[b]; pair; pair = pair->next) {
            if (zox_valid(pair->value) && zox_has(pair->value, EditsPlace)) {
                const int3 place = zox_getv(pair->value, EditsPlace);
                places[count++] = (edits_place_far) { pair->value,
                    float3_distance(at, (float3) { (place.x + 0.5f) * size, (place.y + 0.5f) * size, (place.z + 0.5f) * size }) };
            }
        }
    }
    qsort(places, count, sizeof(edits_place_far), edits_place_order);
    EditsToTell left = { 0 };
    resize_EditsToTell(&left, count);
    for (uint i = 0; i < count; i++) {
        left.value[i] = places[i].e;
    }
    free(places);
    zox_set_ptr(peer, EditsToTell, left);
    dispose_EditsToTell(&left);
}

static void edits_tell_some(ecs* world, entity peer) {
    EditsToTell* left = zox_getm(peer, EditsToTell);
    while (left->length && zox_get(peer, NetJournal)->length < edits_ahead) {
        const entity e = left->value[left->length - 1];
        if (zox_valid(e) && zox_has(e, ChunkEdits)) {
            edits_say(world, peer, zox_net_host_peer, zox_getv(e, EditsPlace), zox_get(e, ChunkEdits));
        }
        resize_EditsToTell(left, left->length - 1);
    }
}
