typedef struct {
    int3 place;                 // its block in the world
    uint joins;                 // the sides it holds and the edges it crosses (chunks3 fun/block_joins.c), 0 its side alone
    byte side;                  // the side its back is turned to
} ModelJoins;                   // a model of its own for one place (a clinging block up close), its creepers grown to fit
zoxc_custom(ModelJoins);
