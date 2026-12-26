// reads a file of exported entities (the game's --export, src/debug/dbg/export.c says what's in it), for the C tools here:
//  export_load(path), then export_entities, each its parts by export_part_of(e, "name"). A bad file ends the tool with 2
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char* name; int size, count; unsigned char* data; } ExportPart;
typedef struct { unsigned long long id; int parent, parts, parts_count; char* name; } ExportEntity;     // parent: its place here, -1 none

static ExportEntity* export_entities;
static ExportPart* export_parts;
static int export_entities_count, export_parts_count;

static void export_fail(const char* path, const char* why) {
    fprintf(stderr, "[%s] %s\n", path, why);
    exit(2);
}

// room for one more, doubled at each power of 2
static void* export_grown(void* list, int count, size_t size) {
    if (count & (count - 1)) {
        return list;
    }
    list = realloc(list, (count ? (size_t) count * 2 : 1) * size);
    if (!list) {
        export_fail("tool", "out of memory");
    }
    return list;
}

static void export_take(FILE* file, const char* path, void* into, size_t size) {
    if (size && fread(into, size, 1, file) != 1) {
        export_fail(path, "is cut short");
    }
}

static char* export_take_text(FILE* file, const char* path) {
    int length = 0;
    export_take(file, path, &length, sizeof(length));
    if (length < 0 || length > 4096) {
        export_fail(path, "is broken");
    }
    char* text = calloc(1, length + 1);
    export_take(file, path, text, length);
    return text;
}

static const ExportPart* export_part_of(int e, const char* name) {
    for (int i = 0; i < export_entities[e].parts_count; i++) {
        const ExportPart* part = &export_parts[export_entities[e].parts + i];
        if (!strcmp(part->name, name)) {
            return part;
        }
    }
    return NULL;
}

// a part of whole numbers' first, or missing
static int export_int_of(int e, const char* name, int missing) {
    const ExportPart* part = export_part_of(e, name);
    int value = 0;
    if (!part) {
        return missing;
    }
    memcpy(&value, part->data, part->size < 4 ? part->size : 4);
    return value;
}

static void export_load(const char* path) {
    FILE* file = fopen(path, "rb");
    int kind = 0;
    if (!file || fread(&kind, sizeof(kind), 1, file) != 1 || kind != 0x3158455a) {
        export_fail(path, "isn't an export");
    }
    for (export_take(file, path, &kind, sizeof(kind)); kind; export_take(file, path, &kind, sizeof(kind))) {
        if (kind == 1) {
            export_entities = export_grown(export_entities, export_entities_count, sizeof(ExportEntity));
            ExportEntity* e = &export_entities[export_entities_count];
            unsigned long long parent;
            *e = (ExportEntity) { .parent = -1, .parts = export_parts_count };
            export_take(file, path, &e->id, sizeof(e->id));
            export_take(file, path, &parent, sizeof(parent));
            e->name = export_take_text(file, path);
            // it's one of the last's above
            for (int i = export_entities_count - 1; i >= 0; i = export_entities[i].parent) {
                if (export_entities[i].id == parent) {
                    e->parent = i;
                    break;
                }
            }
            export_entities_count++;
        } else if (kind == 2 && export_entities_count) {
            export_parts = export_grown(export_parts, export_parts_count, sizeof(ExportPart));
            ExportPart* part = &export_parts[export_parts_count++];
            part->name = export_take_text(file, path);
            export_take(file, path, &part->size, sizeof(int));
            export_take(file, path, &part->count, sizeof(int));
            if (part->size < 0 || part->count < 0) {
                export_fail(path, "is broken");
            }
            part->data = calloc((size_t) part->size * part->count + 8, 1);
            export_take(file, path, part->data, (size_t) part->size * part->count);
            export_entities[export_entities_count - 1].parts_count++;
        } else {
            export_fail(path, "is broken");
        }
    }
    fclose(file);
}
