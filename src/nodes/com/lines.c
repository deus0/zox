// A graph's file as a user writes it (io/lines.c): a line a node, its kind, then its inputs by name
typedef enum {
    tool_byte, tool_byte3, tool_ushort, tool_int, tool_int3, tool_float, tool_float2, tool_float3, tool_color, tool_float6, tool_text
} NodegraphPropertyType;

// the graph's variables a file has named so far, each with the value component it has: nothing made is readable yet (io/lines.c)
#define node_line_names 64
typedef struct {
    entity variables[node_line_names], types[node_line_names];
    char names[node_line_names][32];
    int count;
} NodeLineNames;

// what's before a line, for what reads a word of its own (a theme pick, a sound): on is its node, its graph on the first line
typedef struct {
    entity graph, on;
    const char* label;      // the words after its kind, "" if none
    NodeLineNames* names;
} NodeLineAt;

#define node_line_needed 1  // it has to be written
#define node_line_output 4 // what it makes, onto the name after its kind: with none, what's on its PinIn changed
#define node_line_unnamed 8 // it can go without that name
#define node_line_seeded 16 // it's a seed: with one of its thing's own, another (io/seeds.c)
#define node_line_shade 2   // a colour of the palette: its number, or the label of the line that added it
typedef struct {
    const char* name;
    entity* at;                     // its pin's role (PinA), or a component of the node (Shape3Size)
    NodegraphPropertyType type;
    const char* value;              // what it is when it isn't written, NULL: the node goes without it
    byte flags;
    const char* const* words;       // a byte's values by name, NULL past the last
    // reads it in place of the type; 0 if it can't, what it takes in expected
    byte (*set)(ecs*, const NodeLineAt*, const char* text, char* expected, int size);
    byte (*text)(ecs*, entity on, char* text, int size);        // what set read, written back; 0 if there's none
    entity* carries;                // a wire's: what a graph's variable has to have to be on it (GeometryValue). An output's NULL: as its PinIn's
    entity* other;                  // or this
    byte most;                      // pins it can be, commas between: wires, or numbers of its type (an outline's points); 0 one
    entity* from;                   // it also takes the name of a node before: wired to that one's output of this role (PinSound). On an output: the line's name is that node's
} NodeLineInput;

#define node_line_counted 255       // its "count" of colours
#define node_line_unknown 254       // some, not known till it runs: labels aren't colours after it
// on a node kind's tag (ModelTintNode), or on the tag of what a file is (its first line's: BlockGraph): the kinds there are,
//  found by a query
typedef struct {
    entity* graph;                  // the graphs it's in (ModelGraph), NULL: any with numbers
    const NodeLineInput* inputs;
    byte count;
    byte colours;                   // it adds this many to the palette
    byte whole;                     // only the full form holds its settings
    byte another;                   // it runs another file's nodes (a model's: ModelGraphNode): its words are the file and values for what's in it
    // a first line's:
    const char* word;               // as written, NULL for a node's: its tag's (node_kind_word)
    entity (*begin)(ecs*, const char* name);
    entity (*node)(ecs*, entity kind);
    const char* end;                // its last line, added when it isn't written
    byte numbers;                   // it runs number nodes (fun/numbers.c), and its numbers can be wired to them
    byte values;                    // it runs none, but its numbers can be wired to its values (value name=)
    byte seeds;                     // any of it takes seed=, a thing's own, and so do the files in it (io/seeds.c): none, it's as it was designed
} NodeLine;
zoxc_custom(NodeLine);
// on a number node's kind: what it works out of its inputs, NULL they're a vector
typedef double NodeWork(double a, double b, double c);
typedef struct {
    NodeWork* work;
} NodeNumber;
zoxc_custom(NodeNumber);
