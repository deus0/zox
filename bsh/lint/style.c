// Twelve rules read from the source (doc/engine/architecture.md), each problem counted per file against a baseline
//  - ecs: a raw ecs_ name outside the flecs layer (src/_), zox_ wrappers are for that
//  - globals: a variable outside a function, or a static one inside it. State is in ECS. Not counted: tests, const tables,
//    module settings (set/) and prefabs (prefab_*)
//  - shaders: a compute shader storing its vertices in a loop, phones lose them, or shifting a byte out by (i & 3) * 8, NVIDIA
//    takes another cell's (check_shader_text)
//  - setm: a value set through zox_getm(e, T)->value = v, that is zox_setm(e, T, v)
//  - waits: a test waiting for seconds or frames (t < 2, zox_current_time - start < 1.5, frames < 60, step == 20), it waits for the thing itself
//  - reach: a system or observer reading or writing a component of an entity that isn't its own row (zox_getv(parent, T)): its data comes
//    by its query (doc/engine/architecture.md#a-system-fetches-its-data-by-its-query). Not counted: prefabs, materials, what a helper reaches
//  - mainthread: a system registered on the main thread (zox_system_1, zox_system_immediate, zox_system_immediate_all) that creates nothing and draws nothing, itself or
//    in what it calls (calls.c): it's a zox_system, on the workers. Not counted: the drawing phases, a tree by depth (cascade)
//  - haslink: a link asked for by its name alone (zox_has(e, ItemLink)), always 0 as a link is a pair: zox_get_link, zox_is_linked_any.
//    Not counted: a name that's put on as a tag too (zox_add(e, DialogueUI))
//  - places: a declaration outside its folder: components and tags (zox_tag, zoxc_, zoxd_) in com/, systems (zox_system) in sys/, observers
//    (zox_on_add, zox_observer) in eve/. Not counted: samples, tests, dbg/, a link's own cleanup (zox_on_unlink), what a material's or shader's own file declares (mat/, shd/, sha/)
//  - folders: a file in a folder that's no module (its _.c has no import_ function) and isn't one of a module's parts (folder_names,
//    doc/howto/onboarding.md#inside-a-module). Not counted: samples
//  - voxels: a chunk's voxel read or written by getv_VoxelNode or set_VoxelNode, past its own functions (chunk_voxel, set_chunk_voxel, chunks3's fun/chunk_voxels.c);
//    a voxel read, kept in a byte or a ushort or returned as one: it's a block, an entity (doc/modules/chunks.md). Not counted: one
//    compared or looked up, tests, dbg/, models' own voxels (colours of a palette, 255 at most), a node's value read by a field
//  - includes: a file of another folder included past that folder's _.c (#include "fun/skin.c"), which gathers them: #include "fun/_.c"
//    (doc/engine/coding_standards.md#aggregation-files). Not counted: samples
//  - style <baseline> --list <rule> [word]: every place of a rule, in paths with word (src/chunks)
//  - style <baseline> --list creates [word]: the main thread systems that create, not a rule. "below": only something it calls does
//  - style <baseline> [--save] < files, a path a line (they are too many for a windows command line): fails for a file over its count, --save writes today's counts and
//    keeps what is noted after one (when it goes)
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { check_ecs, check_globals, check_shaders, check_setm, check_waits, check_reach, check_mainthread, check_haslink, check_places, check_folders, check_voxel, check_includes, checks_count } Check;
static const char* const check_names[checks_count] = { "ecs", "globals", "shaders", "setm", "waits", "reach", "mainthread", "haslink", "places", "folders", "voxels", "includes" };

typedef struct {
    const char* path;
    int print;                      // the check whose problems are printed, -1 none
    int counts[checks_count];
} File;

static void problem(File* file, Check check, int line, const char* name, int length) {
    file->counts[check]++;
    if (file->print == (int) check) {
        printf("  %s:%d %.*s\n", file->path, line, length, name);
    }
}

static int is_word(char c) {
    return isalnum((unsigned char) c) || c == '_';
}

// comments, strings and characters blanked, lines kept; a macro's body too when macros is set
static void blank(char* text, int macros) {
    char* c = text;
    int line_start = 1;
    while (*c) {
        if (macros && line_start && *c == '#') {
            while (*c && *c != '\n') {
                if (*c == '\\' && c[1] == '\n') {
                    *c++ = ' ';
                    c++;
                } else {
                    *c++ = ' ';
                }
            }
        } else if (c[0] == '/' && c[1] == '/') {
            while (*c && *c != '\n') *c++ = ' ';
        } else if (c[0] == '/' && c[1] == '*') {
            while (*c && !(c[0] == '*' && c[1] == '/')) {
                if (*c != '\n') *c = ' ';
                c++;
            }
            if (*c) {
                c[0] = c[1] = ' ';
                c += 2;
            }
        } else if (*c == '"' || *c == '\'') {
            const char quote = *c;
            *c++ = ' ';
            while (*c && *c != quote && *c != '\n') {
                if (*c == '\\' && c[1] && c[1] != '\n') *c++ = ' ';
                *c++ = ' ';
            }
            if (*c == quote) *c++ = ' ';
        } else {
            line_start = *c == '\n' || (line_start && isspace((unsigned char) *c));
            c++;
        }
    }
}

static int has_word(const char* text, const char* end, const char* word) {
    const size_t length = strlen(word);
    for (const char* c = text; c + length <= end; c++) {
        if (!strncmp(c, word, length) && (c == text || !is_word(c[-1])) && !is_word(c[length])) return 1;
    }
    return 0;
}

static void check_ecs_names(File* file, const char* text) {
    int line = 1;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        if (!strncmp(c, "ecs_", 4) && (c == text || !is_word(c[-1]))) {
            int length = 4;
            while (is_word(c[length])) length++;
            problem(file, check_ecs, line, c, length);
            c += length - 1;
        }
    }
}

// a statement outside functions: a variable is a type and a name, up to its = or [ or end, with no parameters
static void check_statement(File* file, const char* start, const char* end, int line) {
    static const char* const skipped[] = { "typedef", "extern", "const", "return" };
    // macros before it with no ; of their own: name(..)
    for (;;) {
        while (start < end && isspace((unsigned char) *start)) line += *start++ == '\n';
        const char* c = start;
        while (c < end && is_word(*c)) c++;
        if (c == start || c >= end || *c != '(') break;
        int depth = 0;
        do {
            depth += (*c == '(') - (*c == ')');
            c++;
        } while (c < end && depth);
        start = c;
    }
    for (size_t i = 0; i < sizeof(skipped) / sizeof(skipped[0]); i++) {
        if (has_word(start, end, skipped[i])) return;
    }
    const char* stop = start;
    while (stop < end && *stop != '=' && *stop != '[' && *stop != '(') stop++;
    if (stop < end && *stop == '(') {       // a function's, or a pointer to one: type (*name)(..)
        const char* c = stop + 1;
        while (c < end && isspace((unsigned char) *c)) c++;
        if (*c != '*') return;
        const char* name = c + 1;
        for (c = name; is_word(*c); c++) {}
        problem(file, check_globals, line, name, (int) (c - name));
        return;
    }
    while (stop > start && !is_word(stop[-1])) stop--;
    const char* name = stop;
    while (name > start && is_word(name[-1])) name--;
    const char* type = start;
    while (type < end && is_word(*type)) type++;
    if (name <= type || !strncmp(name, "prefab_", 7)) return;      // one word (a macro, a struct's end), or a prefab
    problem(file, check_globals, line, name, (int) (stop - name));
}

static void check_variables(File* file, const char* text) {
    int line = 1, start_line = 1, depth = 0, parens = 0, value = 0;     // value: inside an = { .. }
    const char* start = text;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        parens += (*c == '(') - (*c == ')');
        if (depth && !value && !strncmp(c, "static", 6) && !is_word(c[-1]) && !is_word(c[6])) {
            const char* end = strpbrk(c, ";={");
            if (end && !has_word(c, end, "const")) {
                const char* name = end;
                if (memchr(c, '[', end - c)) name = memchr(c, '[', end - c);
                while (name > c && !is_word(name[-1])) name--;
                const char* name_end = name;
                while (name > c && is_word(name[-1])) name--;
                problem(file, check_globals, line, name, (int) (name_end - name));
            }
            c += 5;
        } else if (*c == '{') {
            if (!depth) {
                value = memchr(start, '=', c - start) != NULL;
            }
            depth++;
        } else if (*c == '}') {
            depth -= depth > 0;
            if (!depth && !value && memchr(start, '(', c - start) && !has_word(start, c, "typedef")) {
                start = c + 1;      // a function's end
                start_line = line;
            }
        } else if (*c == ';' && !depth && parens <= 0) {
            const char* body = memchr(start, '{', c - start);
            if (value || !body) {
                check_statement(file, start, body ? body : c, start_line);
            }
            start = c + 1;
            start_line = line;
            value = parens = 0;
        }
    }
}

// a compute shader's text (a quoted line each) that stores vertices[..] inside a loop of its own function: Adreno phones
//  lose them (doc/modules/rendering.md, Compute shaders). A loop ends at a line indented no deeper than it
//  - and a byte of a uint shifted by (i & 3u) * 8u, not by byte_of
static void check_shader_text(File* file, const char* text) {
    int loop = -1, line = 1;
    for (const char* c = text; *c; line++) {
        const char* end = strchr(c, '\n');
        end = end ? end : c + strlen(c);
        while (c < end && isspace((unsigned char) *c)) c++;
        if (c < end && *c == '"') {
            const char* code = ++c;
            while (c < end && *c == ' ') c++;
            const int indent = (int) (c - code);
            if (loop >= 0 && indent <= loop && *c != '\\') {
                loop = -1;
            }
            if (loop < 0 && (!strncmp(c, "for (", 5) || !strncmp(c, "while (", 7))) {
                loop = indent;
            }
            const char* store = strstr(c, "vertices[");
            const char* set = store && store < end ? strstr(store, "] = ") : NULL;
            if (loop >= 0 && set && set < end && !is_word(store[-1])) {
                problem(file, check_shaders, line, "vertices[", 9);
            }
            const char* shift = strstr(c, "& 3u) * 8u");
            if (shift && shift < end) {
                problem(file, check_shaders, line, shift, 10);
            }
        } else if (c < end) {
            loop = -1;      // the text ended
        }
        c = *end ? end + 1 : end;
    }
}

static void check_setm_calls(File* file, const char* text) {
    int line = 1;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        if (strncmp(c, "zox_getm(", 9) || (c != text && is_word(c[-1]))) continue;
        const char* end = c + 8;
        int depth = 0;
        do {
            depth += (*end == '(') - (*end == ')');
        } while (*end++ && depth);
        if (strncmp(end, "->value", 7)) continue;
        end += 7;
        while (isspace((unsigned char) *end)) end++;
        if (end[0] == '=' && end[1] != '=') {
            problem(file, check_setm, line, c, (int) (end - c));
        }
    }
}

// a word at the end of text, its start
static const char* word_back(const char* text, const char* end) {
    while (end > text && is_word(end[-1])) end--;
    return end;
}

// the links registered in every file read (zoxd_nf_link), names in the files' text, tag once one's put on as a tag too
typedef struct { const char* name; int length, tag; } LinkName;
static LinkName* links;
static int links_count;

static void read_links(const char* text) {
    for (const char* c = strstr(text, "zoxd_nf_link"); c; c = strstr(c + 1, "zoxd_nf_link")) {
        const char* name = strchr(c, '(');
        if (!name++ || memchr(c, '\n', name - c)) continue;
        int length = 0;
        while (is_word(name[length])) length++;
        links = realloc(links, (links_count + 1) * sizeof(LinkName));
        links[links_count++] = (LinkName) { name, length, 0 };
    }
}

// the last word of a call's arguments, NULL for a call that doesn't end
static const char* last_argument(const char* call, int* length) {
    const char* end = strchr(call, '(');
    int depth = 0;
    do {
        depth += (*end == '(') - (*end == ')');
    } while (*end++ && depth);
    if (depth) return NULL;
    const char* name = word_back(call, end - 1);
    *length = (int) (end - 1 - name);
    return name;
}

static LinkName* find_link(const char* name, int length) {
    for (int i = 0; i < links_count; i++) {
        if (links[i].length == length && !strncmp(links[i].name, name, length)) return &links[i];
    }
    return NULL;
}

static void read_link_tags(const char* text) {
    for (const char* c = strstr(text, "zox_add("); c; c = strstr(c + 1, "zox_add(")) {
        int length;
        const char* name = c == text || !is_word(c[-1]) ? last_argument(c, &length) : NULL;
        LinkName* link = name ? find_link(name, length) : NULL;
        if (link) link->tag = 1;
    }
}

static void check_has_links(File* file, const char* text) {
    int line = 1;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        if (strncmp(c, "zox_has(", 8) || (c != text && is_word(c[-1]))) continue;
        int length;
        const char* name = last_argument(c, &length);
        const LinkName* link = name ? find_link(name, length) : NULL;
        if (link && !link->tag) problem(file, check_haslink, line, c, (int) (name + length + 1 - c));
    }
}

// how many letters of a declaration's name are at c, and the folder it goes in: [place] 0 com, 1 sys, 2 eve
static int declaration(const char* c, int* place) {
    static const char* const starts[] = { "zoxc_", "zoxc(", "zoxd_", "zoxd(", "zox_tag(", "zox_system", "zox_on_add(", "zox_observe" };
    static const int places[] = { 0, 0, 0, 0, 0, 1, 2, 2 };
    for (size_t i = 0; i < sizeof(starts) / sizeof(*starts); i++) {
        if (strncmp(c, starts[i], strlen(starts[i]))) continue;
        int length = 0;
        while (is_word(c[length])) length++;
        if (c[length] != '(' || !strncmp(c, "zoxd_system", 11) || !strncmp(c, "zox_systems_", 12)) return 0;
        *place = places[i];
        return length + 1;
    }
    return 0;
}

static void check_declarations(File* file, const char* text) {
    static const char* const folders[] = { "/com/", "/sys/", "/eve/" };
    const int material = strstr(file->path, "/mat/") || strstr(file->path, "/shd/") || strstr(file->path, "/sha/");
    const int kind = !!strstr(file->path, "/nod/");     // a node kind: its tag beside what it does
    int line = 1, place = 0;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        if (*c != 'z' || (c != text && is_word(c[-1]))) continue;
        const int length = declaration(c, &place);
        if (!length || strstr(file->path, folders[place]) || (!place && (material || kind))) continue;
        problem(file, check_places, line, c, (int) (length + strcspn(c + length, ",)\n")));
    }
}

// is a name a count of frames (frames, frame, ticks, step, wait at its end) held to a number that's a wait. Not counted: a small one past
//  frames < n, it's a stage of the test, and a big one it's over, that's where it gives up
static int is_frame_wait(const char* name, int length, int under, int over, int number) {
    static const char* const ends[] = { "frames", "frame", "ticks", "step", "steps", "wait", "waited" };
    for (size_t i = 0; i < sizeof(ends) / sizeof(*ends); i++) {
        const int n = (int) strlen(ends[i]);
        if (length >= n && !strncmp(name + length - n, ends[i], n) && (length == n || name[length - n - 1] == '_')) {
            return (!i && under) || (number >= 10 && !(over && number >= 100));
        }
    }
    return 0;
}

// is c in a for's brackets: a loop, it waits for nothing
static int in_for(const char* text, const char* c) {
    const char* start = c;
    while (start > text && start[-1] != '\n') start--;
    const char* loop = strstr(start, "for (");
    return loop && loop < c && !memchr(loop, '{', c - loop);
}

// a clock or a count of frames against a number: t < 2, zox_current_time - start < 1.5, zox_tst_x_frames >= 60, step == 20
static void check_test_waits(File* file, const char* text) {
    int line = 1;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        if (*c != ' ' || !strchr("<>=", c[1])) continue;
        const int sign = c[2] == '=' ? 2 : 1;
        const char* number = c + 1 + sign + 1;
        if ((c[1] == '=' && sign == 1) || c[1 + sign] != ' ' || !isdigit((unsigned char) *number)) continue;
        const char* name = word_back(text, c);
        const int length = (int) (c - name);
        const char* clock = name - 3 > text ? word_back(text, name - 3) : name;
        const int under = c[1] == '<' && sign == 1;
        if ((under && length == 1 && *name == 't' && name[-1] != '.' && name[-1] != '>') ||
            (under && !strncmp(clock, "zox_current_time - ", 19) && clock + 19 == name) ||
            (is_frame_wait(name, length, under, c[1] == '>', atoi(number)) && !in_for(text, c))) {
            const char* end = number;
            while (is_word(*end) || *end == '.') end++;
            problem(file, check_waits, line, name, (int) (end - name));
        }
    }
}

// what a call's first argument is: the row's own entity (e, it->entities[i]) or a shared asset, else another entity
static int is_own_row(const char* name, int length) {
    static const char* const shared[] = { "prefab_", "material_", "it->entities[" };
    for (size_t i = 0; i < sizeof(shared) / sizeof(shared[0]); i++) {
        if (!strncmp(name, shared[i], strlen(shared[i]))) return 1;
    }
    return length == 1 && *name == 'e';
}

static void check_reaches(File* file, const char* text) {
    static const char* const calls[] = { "zox_getv(", "zox_get(", "zox_getm(", "zox_setm(", "zox_setv(", "zox_set(" };
    int line = 1, depth = 0, in_system = 0;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        depth += (*c == '{') - (*c == '}');
        if (!depth && !strncmp(c, "(iter*", 6)) in_system = 1;
        else if (!depth && *c == '}') in_system = 0;
        if (!depth || !in_system || (c != text && is_word(c[-1]))) continue;
        for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
            const size_t length = strlen(calls[i]);
            if (strncmp(c, calls[i], length)) continue;
            const char* name = c + length;
            const char* end = strchr(name, ',');
            if (end && !is_own_row(name, (int) (end - name))) {
                const char* close = strchr(end, ')');
                problem(file, check_reach, line, c, (int) ((close ? close + 1 : end) - c));
            }
        }
    }
}

#include "calls.c"

static int is_drawing_phase(const char* name, int length) {
    static const char* const phases[] = { "zoxp_gpu_upload", "zoxp_render", "zoxp_render_end" };
    for (size_t i = 0; i < sizeof(phases) / sizeof(phases[0]); i++) {
        if ((int) strlen(phases[i]) == length && !strncmp(name, phases[i], length)) return 1;
    }
    return 0;
}

static int word_length(const char* c) {
    int length = 0;
    while (is_word(c[length])) length++;
    return length;
}

// where a system registered at c runs and what for, -1 for no system there
typedef enum { system_worker, system_creates, system_draws, system_idle, system_kinds } SystemKind;

static int system_kind(const char* text, const char* c, const char** name, int* length) {
    static const char* const calls[] = { "zox_system(", "zox_system_ctx(", "zox_system_1(", "zox_system_ctx_1(", "zox_system_immediate(", "zox_system_immediate_all(" };
    if (strncmp(c, "zox_system", 10) || (c != text && is_word(c[-1]))) return -1;
    for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
        if (strncmp(c, calls[i], strlen(calls[i]))) continue;
        *name = c + strlen(calls[i]);
        while (isspace((unsigned char) **name)) (*name)++;
        *length = word_length(*name);
        if (i < 2) return system_worker;
        const char* phase = *name + *length;
        while (*phase && !is_word(*phase)) phase++;
        const char* end = phase;
        for (int depth = 1; *end && depth; end++) depth += (*end == '(') - (*end == ')');
        const int does = is_main_thread_function(*name, *length);
        if (is_drawing_phase(phase, word_length(phase)) || has_word(phase, end, "cascade") || does == call_draws) return system_draws;
        return does || !next_function(0, *name, *length) ? system_creates : system_idle;
    }
    return -1;
}

// whether the system creates in its own body, not only in what it calls
static int creates_itself(const char* name, int length) {
    for (int i = next_function(0, name, length); i; i = next_function(i, name, length)) {
        for (const char* c = functions[i - 1].body; c < functions[i - 1].end; c++) {
            if (!is_word(*c)) continue;
            const int word = word_length(c);
            if (is_main_thread_call(c, word) == call_creates) return 1;
            c += word - 1;
        }
    }
    return 0;
}

static void check_mainthreads(File* file, const char* text) {
    int line = 1, length;
    const char* name;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        if (system_kind(text, c, &name, &length) == system_idle) problem(file, check_mainthread, line, name, length);
    }
}

// a call that gives a voxel at c, its length up to its ), 0 for none: a chunk's or a tile's read, a finder of one
static int voxel_read(const char* c) {
    static const char* const reads[] = { "chunk_voxel", "chunk_block_of", "chunk_voxel_beside", "terrain_voxel_at" };
    const int name = word_length(c);
    if (!name || c[name] != '(') return 0;
    const char* end = c + name;
    int depth = 0;
    do {
        depth += (*end == '(') - (*end == ')');
    } while (*end++ && depth);
    if (depth) return 0;
    const int length = (int) (end - c);
    if (name > 13 && !strncmp(c + name - 13, "_filler_voxel", 13)) return length;
    for (size_t i = 0; i < sizeof(reads) / sizeof(*reads); i++) {
        if ((int) strlen(reads[i]) != name || strncmp(c, reads[i], name)) continue;
        return length;
    }
    return 0;
}

// a voxel read from c to end and kept as it is: not compared, not a truth, not something else's argument or index
static const char* voxel_kept(const char* c, const char* end) {
    int inside = 0;
    for (; c < end; c++) {
        inside += (*c == '(' || *c == '[') - (*c == ')' || *c == ']');
        const int length = inside || is_word(c[-1]) ? 0 : voxel_read(c);
        if (!length) continue;
        const char* before = c - 1;
        while (isspace((unsigned char) *before)) before--;
        const char* after = c + length;
        while (isspace((unsigned char) *after)) after++;
        if (*before != '!' && !strchr("=!<>&|?", *after)) return c;
        c += length - 1;
    }
    return NULL;
}

// a call that reads or writes an octree's value as it is: a model's colour, but a chunk's place in its own blocks
static int voxel_raw(const char* c) {
    static const char* const calls[] = { "getv_VoxelNode(", "getv_nearby_VoxelNode(", "set_VoxelNode(", "set_clean_VoxelNode(" };
    for (size_t i = 0; i < sizeof(calls) / sizeof(*calls); i++) {
        if (!strncmp(c, calls[i], strlen(calls[i]))) return 1;
    }
    return 0;
}

static void check_voxels(File* file, const char* text) {
    int line = 1, depth = 0, gives_small = 0;   // of the function it's in
    const char* start = text;                   // its statement's
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        // a chunk's voxel read or written past its own functions
        if ((c == text || !is_word(c[-1])) && (c[0] == 'g' || c[0] == 's') && voxel_raw(c)) {
            problem(file, check_voxel, line, c, word_length(c));
        }
        const int is_return = depth && gives_small && !strncmp(c, "return ", 7) && (c == text || !is_word(c[-1]));
        if (is_return || (depth && (!strncmp(c, "byte ", 5) || !strncmp(c, "ushort ", 7)) && !is_word(c[-1]))) {
            const char* const end = c + strcspn(c, ";");
            const char* const from = is_return ? c + 6 : memchr(c, '=', end - c);
            const char* const read = from && *end == ';' ? voxel_kept(from + 1, end) : NULL;
            if (read) {
                int at = line;
                for (const char* l = c; l < read; l++) at += *l == '\n';
                problem(file, check_voxel, at, read, voxel_read(read));
            }
        }
        if (*c == '{') {
            const char* const arguments = depth ? NULL : memchr(start, '(', c - start);
            if (arguments) gives_small = has_word(start, arguments, "byte") || has_word(start, arguments, "ushort");
            depth++;
        } else if (*c == '}') {
            depth -= depth > 0;
        }
        if (!depth && (*c == '}' || *c == ';')) start = c + 1;
    }
}

static char* read_text(const char* path) {
    FILE* in = fopen(path, "rb");
    if (!in) return NULL;
    fseek(in, 0, SEEK_END);
    const long size = ftell(in);
    rewind(in);
    char* text = calloc(size + 1, 1);
    const size_t got = fread(text, 1, size, in);
    text[got] = 0;
    fclose(in);
    return text;
}

// the parts of a module, a folder each
static const char* const folder_names[] = { "com", "dat", "set", "pre", "ins", "fun", "eve", "nod", "sys", "io", "dbg", "tst", "mat", "shd", "sta" };

// a module's folder: its _.c has its import_ function
static int is_module_folder(const char* folder, int length) {
    char path[512];
    snprintf(path, sizeof(path), "%.*s/_.c", length, folder);
    FILE* in = fopen(path, "r");
    if (!in) return 0;
    fclose(in);
    char* text = read_text(path);
    blank(text, 1);
    const int found = strstr(text, "void import_") != NULL;
    free(text);
    return found;
}

static void check_folder(File* file) {
    const char* const end = strrchr(file->path, '/');
    const char* start = end;
    while (start && start > file->path && start[-1] != '/') start--;
    if (!end || start - file->path <= 4) return;      // src/main.c, src/voxes
    for (size_t i = 0; i < sizeof(folder_names) / sizeof(*folder_names); i++) {
        if ((int) strlen(folder_names[i]) == end - start && !strncmp(start, folder_names[i], end - start)) return;
    }
    if (!is_module_folder(file->path, (int) (end - file->path))) problem(file, check_folders, 1, start, (int) (end - start));
}

// includes that reach into a folder: "fun/skin.c", "../eve/drop.c", not "skin.c" nor "fun/_.c"
static void check_folder_includes(File* file, const char* text) {
    int line = 1;
    for (const char* c = text; *c; c += strcspn(c, "\n"), line += *c == '\n', c += *c == '\n') {
        const char* at = c + strspn(c, " \t");
        if (*at++ != '#') continue;
        at += strspn(at, " \t");
        if (strncmp(at, "include", 7)) continue;
        at += 7 + strspn(at + 7, " \t");
        if (*at++ != '"') continue;
        const int length = (int) strcspn(at, "\"\n");
        const int is_source = length > 2 && !strncmp(at + length - 2, ".c", 2);
        const int is_gathered = length > 4 && !strncmp(at + length - 4, "/_.c", 4);
        if (is_source && !is_gathered && memchr(at, '/', length)) problem(file, check_includes, line, at, length);
    }
}

// a sample linked to build it: gam/<name>/_.c, all in one file
static int is_sample(const char* path) {
    const char* const name = strncmp(path, "gam/", 4) ? NULL : strchr(path + 4, '/');
    return name && !strcmp(name, "/_.c");
}

// where voxels are a model's, colours of its palette, no more than 255, and the one file a chunk's are read and written in
static int is_palette_file(const char* path) {
    return !strcmp(path, "src/chunks/chunks3/fun/chunk_voxels.c") || !strncmp(path, "src/models/", 11) || !strncmp(path, "src/parts/", 10) || !strncmp(path, "src/bones/", 10) ||
        !strcmp(path, "src/meshing/meshing3/fun/model_bake.c") || !strcmp(path, "src/vodes/vodes3/fun/smash.c");
}

static int read_file(File* file) {
    memset(file->counts, 0, sizeof(file->counts));
    for (int i = 0; i < checks_count; i++) {
        const int in_tests = strstr(file->path, "/tst/") != NULL;
        if (i == check_includes) {
            char* text = strncmp(file->path, "sam/", 4) && !is_sample(file->path) ? read_text(file->path) : NULL;
            if (text) check_folder_includes(file, text);
            free(text);
            continue;
        }
        if (i == check_waits ? !in_tests : i == check_ecs || i == check_setm || i == check_reach || i == check_mainthread || i == check_haslink || i == check_places || i == check_folders || i == check_voxel ? !strncmp(file->path, "src/_/", 6) :
            in_tests || strstr(file->path, "/set/")) continue;
        if ((i == check_reach || i == check_mainthread) && (in_tests || strstr(file->path, "/dbg/"))) continue;
        if (i == check_places && (in_tests || strstr(file->path, "/dbg/") || !strncmp(file->path, "sam/", 4) || is_sample(file->path))) continue;
        if (i == check_folders) {
            if (strncmp(file->path, "sam/", 4) && !is_sample(file->path)) check_folder(file);
            continue;
        }
        if (i == check_voxel && (in_tests || strstr(file->path, "/dbg/") || is_palette_file(file->path))) continue;
        char* text = read_text(file->path);
        if (!text) return 0;
        if (i != check_shaders) blank(text, i == check_globals || i == check_mainthread || i == check_places);    // a shader is its strings
        if (i == check_ecs) check_ecs_names(file, text);
        else if (i == check_globals) check_variables(file, text);
        else if (i == check_setm) check_setm_calls(file, text);
        else if (i == check_waits) check_test_waits(file, text);
        else if (i == check_reach) check_reaches(file, text);
        else if (i == check_mainthread) check_mainthreads(file, text);
        else if (i == check_haslink) check_has_links(file, text);
        else if (i == check_places) check_declarations(file, text);
        else if (i == check_voxel) check_voxels(file, text);
        else check_shader_text(file, text);
        free(text);
    }
    return 1;
}

// the baseline's text above its rows, kept as it is
static void write_head(FILE* out, const char* baseline) {
    const char* rows = baseline ? strstr(baseline, "|---|") : NULL;
    if (!rows) return;
    rows += strcspn(rows, "\n");
    for (const char* c = baseline; c < rows; c++) {
        if (*c != '\r') fputc(*c, out);
    }
    fputc('\n', out);
}

// a file's count in the baseline's text, 0 for none, and what's noted after it (up to the line's end), kept by --save
static int allowed(const char* baseline, Check check, const char* path, const char** note, int* note_length) {
    char key[512];
    const int length = snprintf(key, sizeof(key), "| %s | %s | ", check_names[check], path);
    *note = NULL;
    *note_length = 0;
    for (const char* line = baseline; line && *line; line = strchr(line, '\n'), line += line != NULL) {
        if (strncmp(line, key, length)) continue;
        char* end;
        const int count = (int) strtol(line + length, &end, 10);
        *note = end;
        *note_length = (int) strcspn(end, "\r\n");
        return count;
    }
    return 0;
}

// the paths on stdin, a line each
static char** read_paths(int* count) {
    char line[512];
    char** paths = NULL;
    *count = 0;
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0]) continue;
        paths = realloc(paths, (*count + 1) * sizeof(char*));
        paths[*count] = calloc(strlen(line) + 1, 1);
        strcpy(paths[(*count)++], line);
    }
    return paths;
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const int save = argc > 2 && !strcmp(argv[2], "--save");
    const char* const list = argc > 3 && !strcmp(argv[2], "--list") ? argv[3] : NULL;
    int files_count;
    char** files = read_paths(&files_count);
    if (!files_count) {
        fprintf(stderr, "no files to check\n");
        return 2;
    }
    for (int i = 0; i < files_count; i++) {       // kept: the functions point into them
        // the core's macros are known by name (is_main_thread_call), a module's are followed
        const int is_core = !strncmp(files[i], "src/_/", 6) || !strchr(files[i] + 4, '/');
        for (int macros = 0; macros < 2 - is_core && !strstr(files[i], "/tst/"); macros++) {
            char* text = read_text(files[i]);
            if (!text) continue;
            blank(text, !macros);
            if (macros) read_macros(text);
            else read_functions(text);
            if (!macros) read_links(text);
        }
    }
    for (int i = 0; i < files_count; i++) {
        char* text = links_count ? read_text(files[i]) : NULL;
        if (!text) continue;
        blank(text, 0);
        read_link_tags(text);
        free(text);
    }
    mark_main_thread_functions();
    const int creates = list && !strcmp(list, "creates");
    for (int i = 0; list && !creates && i < files_count; i++) {
        File file = { .path = files[i], .print = -1 };
        for (int check = 0; check < checks_count; check++) {
            if (!strcmp(check_names[check], list)) file.print = check;
        }
        if (file.print < 0) {
            fprintf(stderr, "no rule [%s]\n", list);
            return 2;
        }
        if (argc < 5 || strstr(files[i], argv[4])) read_file(&file);
    }
    if (list && !creates) return 0;
    char* const baseline = read_text(argv[1]);
    FILE* out = save ? fopen(argv[1], "w") : NULL;
    if (out) write_head(out, baseline);
    int totals[checks_count] = { 0 }, over = 0, under = 0;
    for (int check = 0; !creates && check < checks_count; check++) {
        for (int i = 0; i < files_count; i++) {
            File file = { .path = files[i], .print = -1 };
            if (!read_file(&file)) {
                fprintf(stderr, "couldn't read [%s]\n", files[i]);
                return 2;
            }
            const int count = file.counts[check];
            totals[check] += count;
            const char* note;
            int note_length;
            const int most = allowed(baseline, (Check) check, files[i], &note, &note_length);
            if (!note) note = " | |", note_length = 4;
            if (out && count) fprintf(out, "| %s | %s | %d%.*s\n", check_names[check], files[i], count, note_length, note);
            if (save) continue;
            under += count < most;
            if (count > most) {
                over++;
                printf("[%s] %s has [%d], [%d] allowed:\n", check_names[check], files[i], count, most);
                file.print = check;
                read_file(&file);
            }
        }
    }
    if (out) fclose(out);
    free(baseline);
    int kinds[system_kinds] = { 0 };
    for (int i = 0; i < files_count; i++) {
        char* text = !strncmp(files[i], "src/", 4) && !strstr(files[i], "/tst/") && !strstr(files[i], "/dbg/") ? read_text(files[i]) : NULL;
        if (!text) continue;
        blank(text, 1);
        int length, line = 1;
        const char* name;
        for (const char* c = text; *c; c++) {
            line += *c == '\n';
            const int kind = system_kind(text, c, &name, &length);
            if (kind >= 0) kinds[kind]++;
            if (creates && kind == system_creates && (argc < 5 || strstr(files[i], argv[4]))) printf("  %s:%d %.*s%s\n", files[i], line, length, name, creates_itself(name, length) ? "" : " below");
        }
        free(text);
    }
    for (int i = 0; i < files_count; i++) free(files[i]);
    free(files);
    if (creates) return 0;
    if (under) printf("[%d] files have fewer than their baseline: bash bsh/lint/style.sh --save\n", under);
    printf("[tst] [lint_style] systems: [%d] on the workers, on the main thread [%d] create, [%d] draw, place or play sounds, [%d] do neither\n",
        kinds[system_worker], kinds[system_creates], kinds[system_draws], kinds[system_idle]);
    printf("[tst] [lint_style] %s [%d] raw ecs names, [%d] globals, [%d] shader faults, [%d] values set by getm, [%d] timed waits, [%d] reaches past a row, [%d] idle on the main thread, [%d] links asked by zox_has, [%d] declarations out of place, [%d] files in folders of other names, [%d] voxels in bytes, [%d] includes past a folder's _.c, [%d] files over their baseline\n",
        over ? "FAILED" : "PASSED", totals[check_ecs], totals[check_globals], totals[check_shaders], totals[check_setm], totals[check_waits], totals[check_reach], totals[check_mainthread], totals[check_haslink], totals[check_places], totals[check_folders], totals[check_voxel], totals[check_includes], over);
    return over != 0;
}
