// A peer's names and IDs go as numbers, from 1 up: each way of a connection has its own. A name goes once, in names, sent
//  before what uses its number. An ID goes with the thing itself, as it comes, and its number is another's once it's gone
typedef struct {
    ulong id;           // 0: free
    entity e;           // the reader's: what was made for it
    uint parent;        // the writer's: its parent's number, 0 a root's
    byte stale;         // the writer's: a root's copy missed changes, it has to be told whole again
    byte going;
} trees_thing;

typedef struct trees_numbers trees_numbers;

// who a tree is for, said by whoever writes or reads it: each tag here is that one's own
typedef struct {
    entity tag;                     // the definitions that go
    entity root;                    // what marks a root, another's tree within it stays out
    entity link;                    // the definitions that are links, by who they're to. 0: what has a link by one says so
    entity slot;                    // a link to the prefab's child a member was made from
    entity detail;                  // a byte, a root's and a definition's least: one over the root's waits. 0 none
    entity apart;                   // marks what no link to is written, as it's kept elsewhere. 0 none
    trees_numbers* numbers;         // none: names and IDs in full, as a file has them
    entity from;                    // the reader's: who it came from
    byte (*takes)(ecs* world, entity from, entity thing, entity what);     // whether they may: change a definition of it, or have
                                    //  it made from a prefab, asked by the writer as well. none: they may
} trees_form;

typedef struct {
    byte* data;
    size_t length;
    size_t capacity;
    trees_form form;
} trees_buffer;

typedef struct {
    const byte* next;
    size_t remaining;
    trees_form form;
} trees_cursor;

struct trees_numbers {
    entity* names;
    size_t name_count;
    size_t name_capacity;
    trees_thing* things;
    size_t thing_count;
    size_t thing_capacity;
    trees_buffer fresh;         // the writer's: names numbered and not sent yet
};
