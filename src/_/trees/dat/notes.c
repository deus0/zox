// What changed in a tree since it was last written: which definition of which member, who came and went. The values stay
//  in their entities until then
typedef struct {
    entity member;
    entity definition;
    ulong id;
    byte unchanged;
} trees_field_note;

typedef struct {
    entity member;
    ulong id;
    size_t sequence;
    ulong origin;
    byte leaving;
    uint depth;
} trees_branch_note;

typedef struct {
    trees_field_note* fields;
    size_t count;
    size_t capacity;
    trees_branch_note* branches;
    size_t branch_count;
    size_t branch_capacity;
    byte overflow;                  // one couldn't be kept: only the whole tree says it all
#ifdef zox_tests
    byte fail_field_growth;
#endif
} trees_notes;
