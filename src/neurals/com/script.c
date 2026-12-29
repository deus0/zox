// a brain worked on in text (dbg/): off until it's asked for with --brain
typedef struct {
    FILE* lines;
    FILE* inputs;           // what it's shown (play), a line a situation
    FILE* before;           // how it was written last, for changes
    char folder[200];       // where the files are that it names
    entity brain;
    int line;
    int run;                // frames to go before the next line
    int frame;              // it has run
    int times, played;      // through the inputs
    char show[200];         // a line for who watches it (show), who empties it: it waits till then
    byte watched;           // by one that does, and that ends the program
    int asked, right;       // of its answers since the last count
    int wanted;             // the action asked for by what it's shown, -1 none
} BrainScript;
zoxc_custom(BrainScript);
// on a brain that's looked into (brain_open)
zoxc_arrayd(BrainNumbers, entity)   // the neurons by their number in the text, the brain at 0
zoxc_arrayd(BrainLines, char)       // lines to be done to it between two frames, each ends with a \n

static void zox_components_brain_script(ecs* world) {
    zoxd(BrainScript);
    zoxd_arrayd(BrainNumbers);
    zoxd_arrayd(BrainLines);
}
