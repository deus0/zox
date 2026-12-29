// A byte about each entity of a list, asked for as it's first met: what a realm's blocks are to a mesh, a light, a body
//  - by its place in the list from 1, as a voxel says its block; 0 is none, its byte 0
//  - as long as the list, on the stack of the function that asks: nothing is kept after it
//  - what's asked: ask(world, entity), 0 its entity for one past the list, or without one
//  - link_table_of in a loop keeps what it knows while the list is the same, i.e. a system's chunks, all one realm's
typedef struct {
    ecs* world;
    const entity* links;
    int length, room;       // the list's, and how long a one it has bytes for
    short* bytes;           // -1 until it's asked; one more after the list's, for all past it
    byte (*ask)(ecs* world, entity e);
} link_table;

__attribute__((noinline, cold)) byte link_table_ask(link_table* table, int place) {
    return table->bytes[place] = table->ask(table->world, table->links[place - 1]);
}

static inline byte link_table_get(link_table* table, int place) {
    const short value = table->bytes[place <= table->length ? place : table->length + 1];
    return value >= 0 ? value : link_table_ask(table, place);
}

// the entity at a place, 0 for none
static inline entity link_table_entity(const link_table* table, int place) {
    return place > 0 && place <= table->length ? table->links[place - 1] : 0;
}

// its first bytes, all asked: what takes them whole (a shader's)
static inline void link_table_copy(link_table* table, byte* bytes, int length) {
    for (int i = 0; i < length; i++) {
        bytes[i] = link_table_get(table, i);
    }
}

static inline void link_table_begin(link_table* table, ecs* world, const entity* links, int length, byte (*ask)(ecs*, entity)) {
    table->world = world;
    table->links = links;
    table->length = length;
    table->ask = ask;
    memset(table->bytes, 255, (length + 1) * sizeof(short));
    table->bytes[0] = 0;
    table->bytes[length + 1] = ask(world, 0);
}

// a table (link_table, begun as { 0 }) of a list; its bytes are the calling function's, more only for a longer list
//  - not where a block has a variable length array of its own: they go together at its end, the table outliving its bytes
#define link_table_of(table, world, list, count, asks) { \
    const entity* list_ = list; \
    const int count_ = count; \
    if (!(table).ask || (table).links != list_ || (table).length != count_) { \
        if (!(table).bytes || count_ > (table).room) { \
            (table).bytes = __builtin_alloca((count_ + 2) * sizeof(short)); \
            (table).room = count_; \
        } \
        link_table_begin(&(table), world, list_, count_, asks); \
    } \
}
