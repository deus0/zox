// checks chunks' faces in an export (the game's --export, src/debug/dbg/export.c): each voxel's sides against the triangles
//  really drawn there. Built and run by mesh_faces.sh, which has the parts it needs
//  - a side is owed a face by the mesher's rule: its voxel is of the mesh's material, what's beside it doesn't hide it
//    (block_material_hides); into a missing chunk only its top
//  - what's beside it over a border is what the neighbour draws there: its own meshes, each at its own depth
//  - missing: owed, none drawn. extra: drawn, not owed, or twice. turned: drawn the wrong way round, so not seen from outside.
//    broken: two triangles that aren't a rectangle on a voxel's plane
//  - borders between two depths and liquids (their tops are lower) can have extras rightly: counted, not wrong
//  - chunks and meshes still changing as it was written are counted apart
//  usage: mesh_faces <file> [worst meshes shown, 12]; exits 1 if any settled face is wrong, 2 if the file can't be read
#include <math.h>
#include "export_read.c"

enum { state_drawn = 1, state_gpu = 2, state_changing = 4, state_unread = 8 };
enum { place_inside, place_border, place_lod, places };
static const char* const place_names[places] = { "inside chunks", "between chunks", "between lods" };
static const char* const side_names[6] = { "-x", "+x", "-y", "+y", "-z", "+z" };

typedef struct { int depth; float block_scale; const unsigned char* materials; } Terrain;
typedef struct { int material, depth, state, vertices_count, indices_count; float* vertices; int* indices; } Mesh;
typedef struct { int terrain, depth, at[3], changing, meshes, meshes_count; const unsigned short* voxels[8]; int next; } Chunk;
typedef struct { long owed, missing, extra; } Faces;
typedef struct { int chunk, mesh; long wrong, missing, extra, turned, broken; int cell[3], side; } Worst;

static Terrain* terrains; static Chunk* chunks; static Mesh* meshes; static Worst* worst;
static int terrains_count, chunks_count, meshes_count, worst_count;
static int* slots;
static int slots_count;

static float* mesh_points(const ExportPart* part, float scale) {
    // 3 floats a vertex on the cpu, 4 on the gpu (the last packs other things)
    float* points = malloc((size_t) part->count * 3 * sizeof(float) + 1);
    for (int i = 0; i < part->count; i++) {
        memcpy(&points[i * 3], part->data + (size_t) i * part->size, 3 * sizeof(float));
        for (int k = 0; k < 3; k++) {
            points[i * 3 + k] *= scale;
        }
    }
    return points;
}

static void load_mesh(int e) {
    const Chunk* c = &chunks[chunks_count - 1];
    const ExportPart* vertices = export_part_of(e, "vertices");
    const ExportPart* indices = export_part_of(e, "indices");
    const int gpu = export_part_of(e, "rendering.GpuMesh") != NULL;
    Mesh m = { .material = export_int_of(export_entities[e].parent, "blocks.BlockMaterial", 0),
        .depth = export_int_of(e, "rendering.RenderDepth", 0), .state = gpu ? state_gpu : 0 };
    m.state |= export_part_of(e, "rendering.MeshBuilt") && !export_part_of(e, "core.Disabled") ? state_drawn : 0;
    m.state |= export_part_of(e, "unread") ? state_unread : 0;
    if (export_part_of(e, "rendering.BuildMesh") || export_part_of(e, "rendering.MeshDirty") || export_int_of(e, "rendering.MeshFence", 0)) {
        m.state |= state_changing;
    }
    if ((m.state & state_drawn) && vertices && indices) {
        const float voxel = gpu ? (float) (1 << (terrains[c->terrain].depth - m.depth)) : 1 / terrains[c->terrain].block_scale;
        m.vertices = mesh_points(vertices, voxel);
        m.vertices_count = vertices->count;
        m.indices = (int*) indices->data;
        m.indices_count = indices->count;
    }
    meshes = export_grown(meshes, meshes_count, sizeof(Mesh));
    meshes[meshes_count++] = m;
    chunks[chunks_count - 1].meshes_count++;
}

// the terrains, chunks and meshes among the entities: a chunk is what has voxels and a place, its meshes are under it
static void load(const char* path) {
    export_load(path);
    int terrain = -2;
    for (int e = 0; e < export_entities_count; e++) {
        const ExportPart* voxels = export_part_of(e, "voxels");
        const ExportPart* at = export_part_of(e, "chunks3.ChunkPosition");
        const ExportPart* materials = export_part_of(e, "materials");
        const int parent = export_entities[e].parent;
        if (voxels && at && materials && parent >= 0 && export_part_of(parent, "chunks.NodeDepth")) {
            if (parent != terrain) {
                const ExportPart* scale = export_part_of(parent, "blocks.BlockScale");
                terrain = parent;
                terrains = export_grown(terrains, terrains_count, sizeof(Terrain));
                Terrain* t = &terrains[terrains_count++];
                *t = (Terrain) { .depth = export_int_of(parent, "chunks.NodeDepth", 0), .block_scale = 1 };
                t->materials = materials->data;
                if (scale) {
                    memcpy(&t->block_scale, scale->data, sizeof(float));
                }
            }
            chunks = export_grown(chunks, chunks_count, sizeof(Chunk));
            Chunk* c = &chunks[chunks_count++];
            *c = (Chunk) { .terrain = terrains_count - 1, .depth = -1, .meshes = meshes_count, .next = -1 };
            memcpy(c->at, at->data, sizeof(c->at));
            c->changing = export_part_of(e, "core.Generating") || export_part_of(e, "chunks3.VoxelNodeDirty")
                || export_part_of(e, "chunks3.VoxelNodePostDirty") || export_part_of(e, "chunks3.ChunkUpdate")
                || export_int_of(e, "chunks3.ChunkLodDirty", 0);
            // only as deep as it's drawn, far off
            for (long done = 0; done < voxels->count && c->depth < 7; done += 1l << (c->depth * 3)) {
                c->voxels[++c->depth] = (const unsigned short*) voxels->data + done;
            }
        } else if (export_part_of(e, "rendering.ChunkMesh") && chunks_count && parent >= 0) {
            load_mesh(e);
        }
    }
}

static unsigned slot_of(int terrain, const int* at) {
    return ((unsigned) at[0] * 73856093u ^ (unsigned) at[1] * 19349663u ^ (unsigned) at[2] * 83492791u ^ (unsigned) terrain * 2654435761u)
        % (unsigned) slots_count;
}

static void index_chunks(void) {
    slots_count = chunks_count * 2 + 1;
    slots = malloc(slots_count * sizeof(int));
    for (int i = 0; i < slots_count; i++) {
        slots[i] = -1;
    }
    for (int i = 0; i < chunks_count; i++) {
        const unsigned slot = slot_of(chunks[i].terrain, chunks[i].at);
        chunks[i].next = slots[slot];
        slots[slot] = i;
    }
}

static const Chunk* chunk_beside(const Chunk* c, int side) {
    int at[3] = { c->at[0], c->at[1], c->at[2] };
    at[side / 2] += side % 2 ? 1 : -1;
    for (int i = slots[slot_of(c->terrain, at)]; i >= 0; i = chunks[i].next) {
        if (chunks[i].terrain == c->terrain && !memcmp(chunks[i].at, at, sizeof(at))) {
            return &chunks[i];
        }
    }
    return NULL;
}

// the voxel at a cell (at full detail) as a mesh at depth sees it
static int voxel_at(const Chunk* c, int full, int depth, const int* p) {
    depth = depth < c->depth ? depth : c->depth;
    const int shift = full - depth;
    return c->voxels[depth][(((size_t) (p[0] >> shift) << depth | (p[1] >> shift)) << depth) | (p[2] >> shift)];
}

static int hides(int beside, int material) {
    return beside == 1 || (beside && beside == material);
}

static int is_liquid(int material) {
    return material > 1;
}

// is a neighbour's side of the border hiding a face of material into its cell: by what it draws
static int neighbour_hides(const Chunk* c, const Terrain* t, const int* p, int material) {
    for (int i = c->meshes; i < c->meshes + c->meshes_count; i++) {
        if (meshes[i].state & state_drawn) {
            const int beside = t->materials[voxel_at(c, t->depth, meshes[i].depth, p)];
            if (beside == meshes[i].material && hides(beside, material)) {
                return 1;
            }
        }
    }
    return 0;
}

static int chunk_changing(const Chunk* c) {
    int changing = c->changing;
    for (int i = c->meshes; i < c->meshes + c->meshes_count; i++) {
        changing |= meshes[i].state & (state_changing | state_unread);
    }
    return changing;
}

typedef struct { int axis, plane, u0, u1, v0, v1; int turn; float at; } Face;

// two triangles as a face: a rectangle on a plane. 0 if they aren't one
static int face_of(const Mesh* m, const int* six, int side, Face* face) {
    float low[3] = { 1e9f, 1e9f, 1e9f }, high[3] = { -1e9f, -1e9f, -1e9f }, normals[2][3];
    for (int i = 0; i < 6; i++) {
        if (six[i] < 0 || six[i] >= m->vertices_count) {
            return 0;
        }
        for (int k = 0; k < 3; k++) {
            const float x = m->vertices[six[i] * 3 + k];
            low[k] = fminf(low[k], x);
            high[k] = fmaxf(high[k], x);
        }
    }
    for (int i = 0; i < 2; i++) {
        const float* a = &m->vertices[six[i * 3] * 3];
        const float* b = &m->vertices[six[i * 3 + 1] * 3];
        const float* c = &m->vertices[six[i * 3 + 2] * 3];
        const float u[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, v[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
        normals[i][0] = u[1] * v[2] - u[2] * v[1];
        normals[i][1] = u[2] * v[0] - u[0] * v[2];
        normals[i][2] = u[0] * v[1] - u[1] * v[0];
    }
    const float little = 0.01f;
    int axis = -1;
    for (int k = 0; k < 3; k++) {
        if (high[k] - low[k] < little) {
            axis = axis < 0 ? k : 3;
        }
        if (low[k] < -little || high[k] > side + little) {
            return 0;
        }
    }
    if (axis < 0 || axis > 2) {
        return 0;
    }
    const int a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;
    const float area = (high[a] - low[a]) * (high[b] - low[b]);
    // each half of it, turned the same way
    if (fabsf(normals[0][axis] - normals[1][axis]) > little || fabsf(fabsf(normals[0][axis]) - area) > little * (1 + area)) {
        return 0;
    }
    *face = (Face) { .axis = axis, .at = low[axis], .plane = (int) ceilf(low[axis] - little),
        .u0 = (int) floorf(low[a] + little), .u1 = (int) ceilf(high[a] - little),
        .v0 = (int) floorf(low[b] + little), .v1 = (int) ceilf(high[b] - little), .turn = normals[0][axis] > 0 ? 1 : -1 };
    return 1;
}

static void cell_of(int axis, int along, int u, int v, int* p) {
    p[axis] = along;
    p[axis == 0 ? 1 : 0] = u;
    p[axis == 2 ? 1 : 2] = v;
}

static int is_of(const Chunk* c, const Terrain* t, const Mesh* m, const int* p) {
    const int side = 1 << t->depth;
    for (int k = 0; k < 3; k++) {
        if (p[k] < 0 || p[k] >= side) {
            return 0;
        }
    }
    return t->materials[voxel_at(c, t->depth, m->depth, p)] == m->material;
}

// which way a face's triangles go round when it's seen from outside, along +: most faces' (1 or -1)
static int turn_of_all(void) {
    long along = 0, against = 0;
    for (int i = 0; i < chunks_count; i++) {
        const Chunk* c = &chunks[i];
        const Terrain* t = &terrains[c->terrain];
        for (int j = c->meshes; j < c->meshes + c->meshes_count; j++) {
            for (int k = 0; k + 6 <= meshes[j].indices_count; k += 6) {
                Face f;
                int below[3], above[3];
                if (is_liquid(meshes[j].material) || !face_of(&meshes[j], &meshes[j].indices[k], 1 << t->depth, &f)) {
                    continue;
                }
                cell_of(f.axis, f.plane - 1, f.u0, f.v0, below);
                cell_of(f.axis, f.plane, f.u0, f.v0, above);
                const int of_below = is_of(c, t, &meshes[j], below), of_above = is_of(c, t, &meshes[j], above);
                if (of_below != of_above) {
                    *(of_below == (f.turn > 0) ? &along : &against) += 1;
                }
            }
        }
    }
    return along >= against ? 1 : -1;
}

static Faces settled[places], changing[places], liquids;
static long faces_count, turned_count, broken_count, turned_changing, broken_changing, unread_count, edge_extra, no_mesh, no_mesh_changing;

static void wrong_at(Worst* w, const int* p, int side) {
    if (!w->wrong++) {
        memcpy(w->cell, p, sizeof(w->cell));
        w->side = side;
    }
}

static void check_mesh(int chunk, int mesh, int turn, unsigned char* cover) {
    const Chunk* c = &chunks[chunk];
    const Terrain* t = &terrains[c->terrain];
    const Mesh* m = &meshes[mesh];
    const int side = 1 << t->depth, cells = side * side * side, self_changing = chunk_changing(c);
    Worst w = { .chunk = chunk, .mesh = mesh };
    memset(cover, 0, (size_t) cells * 6);
    for (int k = 0; k + 6 <= m->indices_count; k += 6) {
        Face f;
        faces_count++;
        if (!face_of(m, &m->indices[k], side, &f)) {
            *(self_changing ? &broken_changing : &broken_count) += 1;
            w.broken++;
            continue;
        }
        const int out = f.turn * turn;      // 1: seen from its + side, its voxel's below it
        const int along = out > 0 || f.at < f.plane - 0.02f ? f.plane - 1 : f.plane;     // a liquid's lowered top is in its voxel
        for (int u = f.u0; u < f.u1; u++)
        for (int v = f.v0; v < f.v1; v++) {
            int p[3];
            cell_of(f.axis, along, u, v, p);
            if (along < 0 || along >= side) {
                *(self_changing ? &turned_changing : &turned_count) += 1;     // on the chunk's own edge, facing in
                w.turned++;
                continue;
            }
            unsigned char* covered = &cover[((p[0] * side + p[1]) * side + p[2]) * 6 + f.axis * 2 + (out > 0)];
            *covered += *covered < 255;
        }
    }
    const Chunk* beside[6];
    int beside_changing[6], lod[6];
    for (int d = 0; d < 6; d++) {
        beside[d] = chunk_beside(c, d);
        beside_changing[d] = beside[d] && chunk_changing(beside[d]);
        lod[d] = 0;
        for (int i = 0; beside[d] && i < beside[d]->meshes_count; i++) {
            const Mesh* other = &meshes[beside[d]->meshes + i];
            lod[d] |= (other->state & state_drawn) && other->depth != m->depth;
        }
    }
    int p[3];
    for (p[0] = 0; p[0] < side; p[0]++)
    for (p[1] = 0; p[1] < side; p[1]++)
    for (p[2] = 0; p[2] < side; p[2]++) {
        const unsigned char* covers = &cover[((p[0] * side + p[1]) * side + p[2]) * 6];
        const int own = is_of(c, t, m, p);
        for (int d = 0; d < 6; d++) {
            const int covered = covers[d], axis = d / 2;
            if (!own && !covered) {
                continue;
            }
            int q[3] = { p[0], p[1], p[2] };
            q[axis] += d % 2 ? 1 : -1;
            const int outside = q[axis] < 0 || q[axis] >= side;
            int owed = own;
            if (outside && !beside[d]) {
                owed = own && d == 3;
                if (!owed) {
                    edge_extra += covered;
                    continue;
                }
            } else if (own && outside) {
                q[axis] &= side - 1;
                owed = !neighbour_hides(beside[d], t, q, m->material);
            } else if (own) {
                owed = !hides(t->materials[voxel_at(c, t->depth, m->depth, q)], m->material);
            }
            const int place = !outside ? place_inside : lod[d] ? place_lod : place_border;
            const int unsettled = self_changing || (outside && beside_changing[d]);
            Faces* faces = is_liquid(m->material) ? &liquids : unsettled ? &changing[place] : &settled[place];
            const int missing = owed && !covered, extra = covered - (owed && covered);
            faces->owed += owed;
            faces->missing += missing;
            faces->extra += extra;
            if (unsettled || is_liquid(m->material)) {
                continue;
            }
            if (missing) {
                w.missing++;
                wrong_at(&w, p, d);
            } else if (extra && place != place_lod) {
                w.extra += extra;
                wrong_at(&w, p, d);
            }
        }
    }
    w.wrong += self_changing ? 0 : w.broken + w.turned;
    if (w.wrong) {
        worst = export_grown(worst, worst_count, sizeof(Worst));
        worst[worst_count++] = w;
    }
}

// voxels showing a side to air in their own chunk, no mesh of their material drawn at all
static void check_no_mesh(const Chunk* c) {
    const Terrain* t = &terrains[c->terrain];
    const int side = 1 << c->depth;
    int drawn[256] = { 0 };
    for (int i = c->meshes; i < c->meshes + c->meshes_count; i++) {
        drawn[meshes[i].material & 255] |= meshes[i].state & state_drawn;
    }
    int p[3];
    for (p[0] = 0; p[0] < side; p[0]++)
    for (p[1] = 0; p[1] < side; p[1]++)
    for (p[2] = 0; p[2] < side; p[2]++) {
        const int material = t->materials[voxel_at(c, c->depth, c->depth, p)];
        for (int d = 0; material && !drawn[material] && d < 6; d++) {
            int q[3] = { p[0], p[1], p[2] };
            q[d / 2] += d % 2 ? 1 : -1;
            if (q[d / 2] >= 0 && q[d / 2] < side && !hides(t->materials[voxel_at(c, c->depth, c->depth, q)], material)) {
                *(chunk_changing(c) ? &no_mesh_changing : &no_mesh) += 1;
            }
        }
    }
}

static int worse(const void* a, const void* b) {
    const Worst* x = a;
    const Worst* y = b;
    return (y->missing > x->missing) - (y->missing < x->missing) ?: (y->wrong > x->wrong) - (y->wrong < x->wrong);
}

int main(int count, char** args) {
    if (count < 2) {
        fprintf(stderr, "usage: mesh_faces <file> [worst meshes shown, 12]\n");
        return 2;
    }
    const int shown = count > 2 ? atoi(args[2]) : 12;
    load(args[1]);
    index_chunks();
    const int turn = turn_of_all();
    int drawn = 0, on_gpu = 0, chunks_changing = 0;
    for (int i = 0; i < chunks_count; i++) {
        const Chunk* c = &chunks[i];
        unsigned char* cover = malloc((size_t) 6 << (terrains[c->terrain].depth * 3));
        chunks_changing += chunk_changing(c) != 0;
        for (int j = c->meshes; j < c->meshes + c->meshes_count; j++) {
            unread_count += (meshes[j].state & state_unread) != 0;
            if ((meshes[j].state & state_drawn) && !(meshes[j].state & state_unread)) {
                drawn++;
                on_gpu += (meshes[j].state & state_gpu) != 0;
                check_mesh(i, j, turn, cover);
            }
        }
        free(cover);
        check_no_mesh(c);
    }
    printf("[%i] terrains, [%i] chunks ([%i] still changing), [%i] meshes drawn ([%i] by the gpu), [%li] faces\n", terrains_count,
        chunks_count, chunks_changing, drawn, on_gpu, faces_count);
    long wrong = turned_count + broken_count + unread_count + no_mesh, owed = 0;
    printf("%-16s %10s %10s %10s   %s\n", "solid", "owed", "missing", "extra", "(of chunks still changing)");
    for (int i = 0; i < places; i++) {
        printf("%-16s %10li %10li %10li   (%li missing, %li extra)\n", place_names[i], settled[i].owed, settled[i].missing,
            settled[i].extra, changing[i].missing, changing[i].extra);
        wrong += settled[i].missing + (i == place_lod ? 0 : settled[i].extra);
        owed += settled[i].owed;
    }
    printf("%-16s %10li %10li %10li\n", "liquid", liquids.owed, liquids.missing, liquids.extra);
    printf("turned [%li] (%li), broken [%li] (%li), voxels' sides with no mesh at all [%li] (%li), meshes not read [%li], at the land's edge [%li]\n",
        turned_count, turned_changing, broken_count, broken_changing, no_mesh, no_mesh_changing, unread_count, edge_extra);
    qsort(worst, worst_count, sizeof(Worst), worse);
    for (int i = 0; i < worst_count && i < shown; i++) {
        const Worst* w = &worst[i];
        const Chunk* c = &chunks[w->chunk];
        const Mesh* m = &meshes[w->mesh];
        const int side = 1 << terrains[c->terrain].depth;
        printf("  chunk [%i %i %i] material [%i] depth [%i] %s: [%li] missing [%li] extra [%li] turned [%li] broken, first block [%i %i %i] its %s\n",
            c->at[0], c->at[1], c->at[2], m->material, m->depth, m->state & state_gpu ? "gpu" : "cpu", w->missing, w->extra, w->turned,
            w->broken, c->at[0] * side + w->cell[0], c->at[1] * side + w->cell[1], c->at[2] * side + w->cell[2], side_names[w->side]);
    }
    if (worst_count > shown) {
        printf("  and [%i] more meshes\n", worst_count - shown);
    }
    if (!owed) {
        printf("!! nothing settled to check\n");
        return 2;
    }
    printf(wrong ? "!! [%li] faces wrong\n" : "every settled face is right\n", wrong);
    return wrong != 0;
}
