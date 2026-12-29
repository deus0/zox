typedef struct {
    entity member;
    entity definition;
    ulong target;
    size_t sequence;
    byte waits;         // looked for and not here
} trees_replay_link;

typedef struct {
    trees_replay_link* records;
    size_t count;
    size_t capacity;
} trees_replay_links;

static byte trees_replay_link_add(trees_replay_links* links, entity member, entity definition, ulong target) {
    if (links->count == links->capacity) {
        const size_t next = links->capacity ? links->capacity * 2 : 32;
        if (next <= links->capacity || next > SIZE_MAX / sizeof(*links->records)) return 0;
        trees_replay_link* records = realloc(links->records, next * sizeof(*records));
        if (!records) return 0;
        links->records = records;
        links->capacity = next;
    }
    const size_t sequence = links->count;
    links->records[links->count++] = (trees_replay_link) { member, definition, target, sequence, 0 };
    return 1;
}

// one of a peer's goes: its other things' links to it wait, as it may come back in another tree. If not they're told so
static byte trees_replay_links_keep(ecs* world, trees_replay_links* links, const trees_form* form, entity target, ulong id) {
    byte ok = 1;
    iter definitions = zox_each_id(world, form->tag);
    while (zox_each_next(definitions)) {
        for (int i = 0; i < definitions.count; i++) {
            const entity definition = definitions.entities[i];
            if (zox_component_size(world, definition)) continue;
            iter sources = zox_each_id(world, zox_pair_id(definition, target));
            while (zox_each_next(sources)) {
                for (int j = 0; j < sources.count; j++) {
                    const entity thing = trees_root(world, sources.entities[j], form->root);
                    if (thing && trees_takes(world, form, thing, definition)) {
                        ok &= trees_replay_link_add(links, sources.entities[j], definition, id);
                    }
                }
            }
        }
    }
    return ok;
}

byte trees_replay_link_remove_branch(
    ecs* world, trees_replay_links* links, const trees_form* form, entity member, uint depth)
{
    if (depth >= 256) return 0;
    const ID* id = zox_get(member, ID);
    if (id && id->value && !(form->numbers ? trees_replay_links_keep(world, links, form, member, id->value) :
        trees_replay_link_add(links, 0, 0, id->value))) return 0;
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (!trees_replay_link_remove_branch(world, links, form, children.entities[i], depth + 1)) {
                zox_children_end(children);
                return 0;
            }
        }
    }
    return 1;
}

static int trees_replay_link_order(const void* left, const void* right) {
    const trees_replay_link* a = left;
    const trees_replay_link* b = right;
    if (a->member != b->member) return a->member < b->member ? -1 : 1;
    if (a->definition != b->definition) return a->definition < b->definition ? -1 : 1;
    if (!a->member) return (a->target > b->target) - (a->target < b->target);
    return (a->sequence > b->sequence) - (a->sequence < b->sequence);
}

static byte trees_replay_link_target_removed(const trees_replay_links* links, size_t removed, ulong target) {
    const trees_replay_link key = { .target = target };
    return removed && bsearch(&key, links->records, removed, sizeof(*links->records), trees_replay_link_order);
}

// Apply the final link operations for each surviving source. A clear supersedes
// earlier targets, and a removed target no longer participates in replay.
//  - a target that isn't here fails a file. A peer's stays in links and waits (trees_replay_links_came)
byte trees_replay_links_resolve(ecs* world, trees_replay_links* links, const trees_form* form) {
    if (!links->count) return 1;
    qsort(links->records, links->count, sizeof(*links->records), trees_replay_link_order);
    size_t removed = 0;
    while (removed < links->count && !links->records[removed].member) removed++;
    size_t waiting = 0;
    for (size_t i = removed; i < links->count;) {
        const entity member = links->records[i].member;
        const entity definition = links->records[i].definition;
        size_t begin = i;
        byte cleared = 0;
        do {
            if (!links->records[i].target) {
                begin = i + 1;
                cleared = 1;
            }
            i++;
        } while (i < links->count && links->records[i].member == member &&
            links->records[i].definition == definition);
        if (!zox_alive(member)) continue;
        if (cleared) zox_unlink_all_internal(world, member, definition);
        for (size_t j = begin; j < i; j++) {
            const ulong id = links->records[j].target;
            const entity target = links->records[j].waits ? 0 : trees_find_target(world, form, id);
            if (target) zox_link_internal(world, member, definition, target);
            else if (form->numbers) links->records[waiting++] = (trees_replay_link) { member, definition, id, 0, 1 };
            else if (!trees_replay_link_target_removed(links, removed, id)) {
                zox_logw("trees, [%s]'s [%s] links to [%lu], missing", zox_get_name(member), zox_get_name(definition), id);
                return 0;
            }
        }
    }
    if (form->numbers) links->count = waiting;
    for (size_t i = 0; i < waiting; i++) links->records[i].sequence = i;
    return 1;
}

// what some waited for is here
void trees_replay_links_came(ecs* world, trees_replay_links* links, ulong id, entity target) {
    size_t waiting = 0;
    for (size_t i = 0; i < links->count; i++) {
        const trees_replay_link link = links->records[i];
        if (!link.waits || link.target != id) links->records[waiting++] = link;
        else if (zox_alive(link.member)) zox_link_internal(world, link.member, link.definition, target);
    }
    links->count = waiting;
}
