// How a block looks by what's beside it (PlaceRules), its kind's own data: a list of rules, the first that holds gives its look
//  - a look is a number, what it draws is the drawer's (a 2D block's picture: blocks2/looks.c). 0 its plain one, when no rule holds
//  - no more than a block's place is in here, so it's for blocks of tiles and of voxels alike
typedef enum {
    place_open,         // nothing solid there
    place_solid,
    place_same,         // its own kind
    place_other,        // solid, not its own kind
    place_tagged        // a block with the ask's tag
} PlaceIs;

typedef struct {
    int3 at;            // from the block asking, x and y and z turned the way of the part of it that asks
    PlaceIs is;
    entity tag;
} PlaceAsk;

#define place_rule_asks 8       // a 2D block's every neighbour, or the seven round a 3D one's corner and one more
typedef struct {
    PlaceAsk asks[place_rule_asks];     // all have to hold
    byte count;
    byte look;
    byte chance;        // in a hundred, by its place's seed: 0 always
} PlaceRule;
zoxc_arrayd(PlaceRules, PlaceRule);     // no component of blocks had its look by its neighbours: theirs are fixed to a block

// what the rules are asked of: a realm's blocks by their index, read once for all of them
typedef struct {
    entity blocks[256];
    const PlaceRules* rules[256];
    byte solid[256];
    byte any;           // one of them has rules
} PlaceBlocks;
