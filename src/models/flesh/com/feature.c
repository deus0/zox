typedef struct {
    byte part;                  // its bone, 0 none: what's after it goes as it says itself
    float at, aside, push;      // its middle
    float size, wide, high;
    float tilt;                 // how far up it goes to its outside
    float lean;                 // how far back it goes to its top
} ModelFeature;                 // what a strand's and a mark's places are measured from
