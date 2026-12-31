// a mesh as voxels, for view_model --over to lay a model of ours over: or to draw it beside one: obj_voxels <file.obj> <side> <out> [tall]
//  - as high as the cube, or so much of it, and in its middle, y up. Written as "voxels <side>" and a line's end, then a byte each: x, then y, then z
//  - inside is where a line along an axis has gone in more than out, by the ways its faces are turned: shells in one another are one. Two of the
//    three axes have to say so, so a hole in it lets nothing out
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float at[3]; } Point;

static int side;

static inline size_t cell(int x, int y, int z) {
    return ((size_t) x * side + y) * side + z;
}

// a triangle's crossings of the lines along an axis, each where it is: 1 in, -1 out
static void cross(signed char* turns, const Point* a, const Point* b, const Point* c, int axis) {
    const int u = (axis + 1) % 3, v = (axis + 2) % 3;
    const double area = (double) (b->at[u] - a->at[u]) * (c->at[v] - a->at[v]) - (double) (b->at[v] - a->at[v]) * (c->at[u] - a->at[u]);
    if (fabs(area) < 1e-12) {
        return;
    }
    const int low_u = fmaxf(0, floorf(fminf(a->at[u], fminf(b->at[u], c->at[u])))), high_u = fminf(side - 1, ceilf(fmaxf(a->at[u], fmaxf(b->at[u], c->at[u]))));
    const int low_v = fmaxf(0, floorf(fminf(a->at[v], fminf(b->at[v], c->at[v])))), high_v = fminf(side - 1, ceilf(fmaxf(a->at[v], fmaxf(b->at[v], c->at[v]))));
    for (int i = low_u; i <= high_u; i++) for (int j = low_v; j <= high_v; j++) {
        const double pu = i + 0.50013, pv = j + 0.49971;       // never right on an edge
        const double s = ((pu - a->at[u]) * (c->at[v] - a->at[v]) - (pv - a->at[v]) * (c->at[u] - a->at[u])) / area;
        const double t = ((b->at[u] - a->at[u]) * (pv - a->at[v]) - (b->at[v] - a->at[v]) * (pu - a->at[u])) / area;
        if (s < 0 || t < 0 || s + t > 1) {
            continue;
        }
        const double far = a->at[axis] + s * (b->at[axis] - a->at[axis]) + t * (c->at[axis] - a->at[axis]);
        int p[3];
        p[axis] = fmax(0, ceil(far - 0.5));
        p[u] = i;
        p[v] = j;
        if (p[axis] < side) {
            turns[cell(p[0], p[1], p[2])] += area < 0 ? 1 : -1;
        }
    }
}

int main(int count, char** words) {
    FILE* file = count == 4 || count == 5 ? fopen(words[1], "r") : NULL;
    side = file ? atoi(words[2]) : 0;
    if (side < 8 || side > 1024) {
        fprintf(stderr, "obj_voxels <file.obj> <side, 8 to 1024> <out> [how much of the cube it stands]\n");
        return 2;
    }
    Point* points = NULL;
    int* faces = NULL;
    int points_count = 0, faces_count = 0, points_room = 0, faces_room = 0;
    char line[4096];
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == 'v' && line[1] == ' ') {
            if (points_count == points_room) {
                points = realloc(points, (points_room = points_room * 2 + 1024) * sizeof(Point));
            }
            Point* p = &points[points_count++];
            if (sscanf(line + 2, "%f %f %f", &p->at[0], &p->at[1], &p->at[2]) != 3) {
                return fprintf(stderr, "a point it can't read: %s", line), 2;
            }
        } else if (line[0] == 'f' && line[1] == ' ') {
            // a face of many is a fan of three
            int corners[3], n = 0;
            for (char* word = strtok(line + 2, " \t\r\n"); word; word = strtok(NULL, " \t\r\n")) {
                const int number = atoi(word), at = number < 0 ? points_count + number : number - 1;
                if (at < 0 || at >= points_count) {
                    return fprintf(stderr, "a face of a point there isn't: %s\n", word), 2;
                }
                corners[n < 2 ? n : 2] = at;
                if (++n < 3) {
                    continue;
                }
                if (faces_count == faces_room) {
                    faces = realloc(faces, (faces_room = faces_room * 2 + 1024) * 3 * sizeof(int));
                }
                memcpy(&faces[faces_count++ * 3], corners, sizeof(corners));
                corners[1] = corners[2];
            }
        }
    }
    fclose(file);
    if (!faces_count) {
        return fprintf(stderr, "no faces in %s\n", words[1]), 2;
    }
    float low[3] = { 1e9f, 1e9f, 1e9f }, high[3] = { -1e9f, -1e9f, -1e9f };
    for (int i = 0; i < points_count; i++) for (int j = 0; j < 3; j++) {
        low[j] = fminf(low[j], points[i].at[j]);
        high[j] = fmaxf(high[j], points[i].at[j]);
    }
    const float size = (count == 5 ? atof(words[4]) : 1) * side / fmaxf(high[1] - low[1], fmaxf(high[0] - low[0], high[2] - low[2]));
    for (int i = 0; i < points_count; i++) for (int j = 0; j < 3; j++) {
        points[i].at[j] = j == 1 ? (points[i].at[j] - low[j]) * size : (points[i].at[j] - (low[j] + high[j]) * 0.5f) * size + side * 0.5f;
    }
    const size_t cells = (size_t) side * side * side;
    unsigned char* votes = calloc(cells, 1);
    signed char* turns = malloc(cells);
    const size_t steps[3] = { (size_t) side * side, side, 1 };
    for (int axis = 0; axis < 3; axis++) {
        memset(turns, 0, cells);
        for (int i = 0; i < faces_count; i++) {
            cross(turns, &points[faces[i * 3]], &points[faces[i * 3 + 1]], &points[faces[i * 3 + 2]], axis);
        }
        for (int i = 0; i < side; i++) for (int j = 0; j < side; j++) {
            const size_t start = i * steps[(axis + 1) % 3] + j * steps[(axis + 2) % 3];
            int in = 0;
            for (int k = 0; k < side; k++) {
                in += turns[start + k * steps[axis]];
                votes[start + k * steps[axis]] += in != 0;
            }
        }
    }
    size_t filled = 0;
    for (size_t i = 0; i < cells; i++) {
        votes[i] = votes[i] >= 2 ? 255 : 0;
        filled += votes[i] > 0;
    }
    file = fopen(words[3], "wb");
    const int written = file && fprintf(file, "voxels %i\n", side) > 0 && fwrite(votes, 1, cells, file) == cells;
    if (!file || fclose(file) || !written) {
        return fprintf(stderr, "couldn't write %s\n", words[3]), 2;
    }
    printf("> %s: %i faces, %zu voxels in %i a side\n", words[1], faces_count, filled, side);
    free(turns);
    free(votes);
    free(faces);
    free(points);
    return 0;
}
