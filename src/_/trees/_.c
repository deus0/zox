// trees: a thing with its members and links as bytes in memory, whoever they're for: a file (saves), a peer (sharing, to come)
//  - written: a tree whole (write.c), or what was noted as changed since (notes.c, structure.c)
//  - read: a tree made again, changes put on one that's here (read.c), its links once all of it is there (replay_links.c)
//  - who asks says for whom (trees_form, dat/form.c): each tag it goes by, names and IDs in full or as numbers
//  - it knows no module: frames are saves', a peer's entries networking's. How: doc/engine/trees.md
#include "dat/_.c"
#include "fun/_.c"
