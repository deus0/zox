// What a tree's bytes are made of. The numbers are part of the journals' format
enum {
    trees_end,
    trees_value,
    trees_link,
    trees_tag,
    trees_remove,
    trees_reset,
    trees_clear_links,
    trees_typed_value,
    trees_prefab_source,
    trees_omit_prefab_child,
    trees_detached_prefab_source,
    trees_dynamic_member
};

enum {
    trees_patch_fields = 1,
    trees_patch_branch,
    trees_patch_remove,
    trees_patch_batch_fields,
    trees_patch_structure,
    trees_patch_transaction
};

enum {
    trees_structure_add = 1,
    trees_structure_move,
    trees_structure_remove
};

#define trees_max_place 1e7f     // how far a peer's place can be: none is further, and it counts as a chunk still
enum { trees_max_size = 64 * 1024 * 1024 };     // of one tree, or of one write of its changes

// a list of bytes as its component holds it, any zoxc_bytes
typedef struct {
    int length;
    byte* value;
    spinlock lock;
} trees_bytes;

typedef struct {
    byte operation;
    entity definition;
    const byte* value;
    size_t size;
    ulong target;       // a link's: its ID
    byte schema;
} trees_field_record;
