// The faces an operation works on, by the way they look and where they are
enum { builder_faces_all, builder_faces_top, builder_faces_bottom, builder_faces_sides, builder_faces_north, builder_faces_south, builder_faces_east,
    builder_faces_west, builder_faces_last };
static const char* const builder_faces_words[] = { "all", "top", "bottom", "sides", "north", "south", "east", "west", "last", NULL };     // north +z, east +x
#define builder_faces_facing 0.7f     // how near to a way a face looks for it to be one that does

typedef struct {
    byte faces;                     // builder_faces_*
    float above, below;             // metres its middle is between
    int every;                      // only each so many'th of those, 0 all
    float chance;                   // only as many of those, 0 to 1 and by its roll; 0 all
    uint roll;
    float3 looking;                 // only what faces this way, 0,0,0 any
} builder_pick;

static const builder_pick builder_pick_all = { .below = FLT_MAX, .above = -FLT_MAX };

static byte builder_is_picked(const builder_geometry* g, const builder_face* f, const builder_pick* pick) {
    const float3 normal = builder_face_normal(g, f);
    const float y = builder_face_centre(g, f).y;
    const byte away = float3_length(pick->looking) > 0 && float3_dot(normal, float3_normalize(pick->looking)) < builder_faces_facing;
    if (y < pick->above || y > pick->below || away) {
        return 0;
    }
    switch (pick->faces) {
        case builder_faces_top: return normal.y > builder_faces_facing;
        case builder_faces_bottom: return normal.y < -builder_faces_facing;
        case builder_faces_sides: return fabsf(normal.y) <= builder_faces_facing;
        case builder_faces_north: return normal.z > builder_faces_facing;
        case builder_faces_south: return normal.z < -builder_faces_facing;
        case builder_faces_east: return normal.x > builder_faces_facing;
        case builder_faces_west: return normal.x < -builder_faces_facing;
        case builder_faces_last: return (f->flags & builder_last) != 0;
        default: return 1;
    }
}

// marks them: how many
int builder_faces_pick(builder_geometry* g, const builder_pick* pick) {
    int count = 0, met = 0;
    for (int i = 0; i < g->faces_count; i++) {
        builder_face* f = &g->faces[i];
        byte is = builder_is_picked(g, f, pick);
        if (is) {
            const byte in = pick->every < 2 || met % pick->every == 0;
            is = in && (pick->chance <= 0 || (position_seed(pick->roll, (int3) { met, 3, 5 }) % 10000) < pick->chance * 10000);
            met++;
        }
        f->flags = is ? f->flags | builder_picked : f->flags & ~builder_picked;
        count += is;
    }
    return count;
}

void builder_faces_material(builder_geometry* g, const builder_pick* pick, byte material) {
    builder_faces_pick(g, pick);
    for (int i = 0; i < g->faces_count; i++) {
        g->faces[i].material = g->faces[i].flags & builder_picked ? material : g->faces[i].material;
    }
}
