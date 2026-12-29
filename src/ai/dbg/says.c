// what one npc is up to, in words, a line a part (NpcSays): each part is a function of the module whose data it says (npc_says_add)
//  - several can go by one name, the first with something to say has that line: why it does what it does is known by who made it
//  - only read, when it's asked for. The same words are over an npc (card.c), in a film's log and the control pipe's (npc <name>)
#define npc_says_line 34        // letters, a longer one is cut
#define npc_says_length 512
#define npc_says_head 6         // letters of a part's name, padded

// what it says of an npc into text, 0 for nothing
typedef int (*npc_says_way)(ecs* world, entity npc, char* text, int size);
typedef struct {
    const char* name;
    npc_says_way says;
} npc_says_part;
zoxc(NpcSays, npc_says_part);

void npc_says_add(ecs* world, const char* name, npc_says_way says) {
    const entity e = zox_new();
    zox_setv(e, NpcSays, ((npc_says_part) { name, says }));
}

// all lines of its, a part with nothing to say a dash: a line stays where it is. How many
int npc_says(ecs* world, entity npc, char* text, int size) {
    entity_array_d* parts = create_entity_array_d(initial_dynamic_array_size);
    iter it = zox_each_id(world, zox_id(NpcSays));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            entity_array_d_add(parts, it.entities[i]);
        }
    }
    int lines = 0, length = 0;
    text[0] = 0;
    for (size_t i = 0; i < parts->size; i++) {
        const char* name = zox_getv(parts->data[i], NpcSays).name;
        byte said = 0;
        for (size_t j = 0; j < i && !said; j++) {
            said = !strcmp(zox_getv(parts->data[j], NpcSays).name, name);
        }
        if (said || length + npc_says_line + 2 > size) {
            continue;
        }
        char line[npc_says_line - npc_says_head + 1] = "";
        for (size_t j = i; j < parts->size && !line[0]; j++) {
            const npc_says_part part = zox_getv(parts->data[j], NpcSays);
            if (!strcmp(part.name, name) && !part.says(world, npc, line, sizeof(line))) {
                line[0] = 0;
            }
        }
        length += snprintf(text + length, size - length, "%s%-*s%s", lines++ ? "\n" : "", npc_says_head, name, line[0] ? line : "-");
    }
    dispose_entity_array_d(parts);
    return lines;
}

static inline const char* npc_says_a(const char* word) {
    return strchr("aeiou", word[0]) ? "an" : "a";
}

// who someone is: its name, else its kind
const char* npc_says_who(ecs* world, entity e, char* text, int size) {
    if (!zox_valid(e)) {
        snprintf(text, size, "nobody");
    } else if (zox_has(e, ZoxName) && zox_getv(e, ZoxName) && zox_getv(e, ZoxName)[0]) {
        name_text(zox_getv(e, ZoxName), text, size);
    } else {
        const char* kind = character_kind(world, e);
        snprintf(text, size, "%s %s", npc_says_a(kind), kind);
    }
    return text;
}

// metres from one to another, on the level
float npc_says_off(ecs* world, entity e, float3 to) {
    const float3 at = zox_getv(e, Position3D);
    return float3_length((float3) { to.x - at.x, 0, to.z - at.z });
}
