// A byte about each of the entities a function meets, asked for once: what a block is to a mesh, a light, a body
//  - by the entity itself: its id falls on a place, the next free one if another has it. Three quarters full it starts again
//  - 0 is none, its byte 0, and so is one that's deleted
//  - what's asked: ask(world, entity). It's begun as { 0 } on the stack of the function that asks: nothing is kept after it
//  - one made by hand (tests) has no world: only what's in it, the rest 0
#define entity_table_places 256

typedef struct {
    ecs* world;
    byte (*ask)(ecs* world, entity e);
    int length;
    entity entities[entity_table_places];
    byte values[entity_table_places];
} entity_table;

__attribute__((noinline, cold)) byte entity_table_ask(entity_table* table, entity e, uint place) {
    ecs* world = table->world;
    if (!world) {
        return 0;
    }
    if (table->length == entity_table_places * 3 / 4) {
        memset(table->entities, 0, sizeof(table->entities));
        table->length = 0;
        place = e % entity_table_places;
    }
    table->length++;
    table->entities[place] = e;
    return table->values[place] = zox_valid(e) ? table->ask(world, e) : 0;
}

static inline byte entity_table_get(entity_table* table, entity e) {
    if (!e) {
        return 0;
    }
    uint place = e % entity_table_places;
    while (table->entities[place] != e) {
        if (!table->entities[place]) {
            return entity_table_ask(table, e, place);
        }
        place = (place + 1) % entity_table_places;
    }
    return table->values[place];
}

// what it asks, set once: again in a loop it keeps what it knows
static inline void entity_table_of(entity_table* table, ecs* world, byte (*ask)(ecs* world, entity e)) {
    table->world = world;
    table->ask = ask;
}
