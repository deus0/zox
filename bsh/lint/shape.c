// The shape of the code, lists to work off (bsh/lint/shape.sh runs it and writes their pages)
//  - long: a function's lines, blank and comment ones not counted. Not those that only register (zox_systems_x, import_x)
//  - writers: a component and the modules whose systems (sys/) write it: zox_sys_out, zox_set, zox_setv, zox_setm, zox_getm, set_X
//  - dead: a function or a component named nowhere but where it's declared. A name a macro could paste together is marked
//  - children: a parent's children put in a list of a fixed size (zox_get_children, _by_id, _by_id_recursive), those past it are left out.
//    loop: the list is only gone through once, zox_each_child does it without one. list: it's counted, indexed or used again, or recursive
//  - shape < files, a path a line; +path is only read for what it uses (tests, samples, the games)
//  - gives lines: long, name, lines, place / writers, name, owner, count, modules / dead, kind, name, place, pasted or - / children, loop or list, size, place
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define max_modules 256

typedef struct {
    char* name;
    int uses;                       // but where it's declared
    char* function;                 // its place, NULL it's none
    char* component;
    int owner;                      // a component's module
    unsigned char writers[max_modules / 8];
} Name;

static Name* names;
static size_t names_count, names_room;
static char* modules[max_modules];
static int modules_count;
static char* pasted[4096];          // what stands beside a ## in a macro, 0 before it, 1 after it
static unsigned char pasted_after[4096];
static int pasted_count;

static int is_word(char c) {
    return isalnum((unsigned char) c) || c == '_';
}

static char* copy(const char* text, size_t length) {
    char* made = calloc(length + 1, 1);
    if (!made) exit(2);
    memcpy(made, text, length);
    return made;
}

static size_t slot_of(const Name* in, size_t room, const char* name, size_t length) {
    size_t at = 5381;
    for (size_t i = 0; i < length; i++) at = at * 33 + (unsigned char) name[i];
    at &= room - 1;
    while (in[at].name && (strncmp(in[at].name, name, length) || in[at].name[length])) at = (at + 1) & (room - 1);
    return at;
}

static Name* get_name(const char* name, size_t length) {
    if (names_count * 2 >= names_room) {
        const size_t room = names_room ? names_room * 2 : 1 << 16;
        Name* grown = calloc(room, sizeof(Name));
        if (!grown) exit(2);
        for (size_t i = 0; i < names_room; i++) {
            if (names[i].name) grown[slot_of(grown, room, names[i].name, strlen(names[i].name))] = names[i];
        }
        free(names);
        names = grown;
        names_room = room;
    }
    Name* found = &names[slot_of(names, names_room, name, length)];
    if (!found->name) {
        found->name = copy(name, length);
        names_count++;
    }
    return found;
}

static int get_module(const char* path) {
    const char* start = path + 4;   // src/
    const char* end = strchr(start, '/');
    const size_t length = end ? (size_t) (end - start) : 0;
    for (int i = 0; i < modules_count; i++) {
        if (strlen(modules[i]) == length && !strncmp(modules[i], start, length)) return i;
    }
    if (modules_count == max_modules) exit(2);
    modules[modules_count] = copy(start, length);
    return modules_count++;
}

static char* read_text(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) return NULL;
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    rewind(file);
    char* text = calloc(size + 1, 1);
    if (!text) exit(2);
    text[fread(text, 1, size, file)] = 0;
    fclose(file);
    return text;
}

// comments to spaces, lines and strings kept
static void blank_comments(char* c) {
    while (*c) {
        if (*c == '"' || *c == '\'') {
            const char quote = *c++;
            while (*c && *c != quote && *c != '\n') c += *c == '\\' && c[1] ? 2 : 1;
            if (*c) c++;
        } else if (c[0] == '/' && c[1] == '/') {
            while (*c && *c != '\n') *c++ = ' ';
        } else if (c[0] == '/' && c[1] == '*') {
            while (*c && !(c[0] == '*' && c[1] == '/')) {
                if (*c != '\n') *c = ' ';
                c++;
            }
            if (*c) c[0] = c[1] = ' ', c += 2;
        } else {
            c++;
        }
    }
}

static const char* skip_spaces(const char* c) {
    while (isspace((unsigned char) *c)) c++;
    return c;
}

static const char* after_brackets(const char* c) {
    int depth = 0;
    for (; *c; c++) {
        depth += (*c == '(') - (*c == ')');
        if (!depth) return c + 1;
    }
    return c;
}

static int starts(const char* c, const char* with) {
    return !strncmp(c, with, strlen(with));
}

static char* place_of(const char* path, int line) {
    char place[600];
    snprintf(place, sizeof(place), "%s:%d", path, line);
    return copy(place, strlen(place));
}

static int only_registers(const char* name) {
    return starts(name, "import_") || starts(name, "zox_systems_") || starts(name, "zox_events_") || starts(name, "zox_components_") || starts(name, "zox_prefabs_");
}

// a function's name where line starts one (at the line's start, a type before its name), NULL else. body: it's there, not only declared
static const char* function_name(const char* line, size_t* length, int* body) {
    if (!isalpha((unsigned char) *line) && *line != '_') return NULL;
    if (starts(line, "typedef ") || starts(line, "return ") || starts(line, "else ")) return NULL;
    const char* open = line + strcspn(line, "(=;{\n");
    if (*open != '(') return NULL;
    const char* end = open;
    while (end > line && end[-1] == ' ') end--;
    const char* name = end;
    while (name > line && is_word(name[-1])) name--;
    if (name == line || name == end || (name[-1] != ' ' && name[-1] != '*')) return NULL;
    const char* after = skip_spaces(after_brackets(open));
    if (*after != '{' && *after != ';') return NULL;
    *length = (size_t) (end - name);
    *body = *after == '{';
    return name;
}

// lines of code from a function's first to its } at a line's start
static int function_lines(const char* line) {
    int lines = 0;
    for (const char* c = line; *c; c += strcspn(c, "\n"), c += *c == '\n') {
        const char* first = c + strspn(c, " \t\r");
        lines += *first != '\n' && *first != 0;
        if (*c == '}') break;
    }
    return lines;
}

static void write_component(const char* name, int module) {
    size_t length = 0;
    while (is_word(name[length])) length++;
    if (length && isupper((unsigned char) *name)) get_name(name, length)->writers[module / 8] |= 1 << module % 8;
}

// what a call of word writes, its arguments at open
static void read_writer(const char* word, size_t length, const char* open, int module) {
    static const char* const calls[] = { "zox_set", "zox_setv", "zox_setm", "zox_getm" };
    if (length == 11 && starts(word, "zox_sys_out")) {
        write_component(skip_spaces(open + 1), module);
    } else if (starts(word, "set_") && isupper((unsigned char) word[4])) {
        write_component(word + 4, module);
    }
    for (size_t i = 0; i < sizeof(calls) / sizeof(*calls); i++) {
        if (strlen(calls[i]) != length || strncmp(word, calls[i], length)) continue;
        int depth = 0;
        for (const char* c = open; *c; c++) {
            depth += (*c == '(') - (*c == ')');
            if (!depth) return;
            if (depth == 1 && *c == ',') {
                write_component(skip_spaces(c + 1), module);
                return;
            }
        }
    }
}

static int is_name(const char* c, const char* name, size_t length) {
    return !strncmp(c, name, length) && !is_word(c[length]);
}

// children put in a list of a fixed size: is the list only gone through, one time, by the count it gave
static void read_fetch(const char* text, const char* word, const char* open, const char* path, int line) {
    const char* parts[2] = { NULL, NULL };      // the list, its size
    int depth = 0, commas = 0;
    const char* end = open;
    for (; *end; end++) {
        depth += (*end == '(') - (*end == ')');
        if (!depth) break;
        if (depth == 1 && *end == ',' && ++commas >= 2 && commas <= 3) parts[commas - 2] = skip_spaces(end + 1);
    }
    if (!parts[0] || !parts[1]) return;
    size_t list = 0, count = 0;
    while (is_word(parts[0][list])) list++;
    const int size = (int) strcspn(parts[1], ",)\n");
    const char* given = word;                   // const uint count = zox_get_children(
    while (given > text && given[-1] == ' ') given--;
    if (given > text && given[-1] == '=') {
        given--;
        while (given > text && given[-1] == ' ') given--;
        while (given > text && is_word(given[-1])) given--, count++;
    }
    int loops = count && list && open - word < 32, uses = 0;     // 32: the recursive one
    const char* index = NULL;
    size_t index_length = 0;
    int body = 0;                   // the loop's depth, in it its index is only for the list
    depth = 0;
    for (const char* c = end; *c && depth >= 0 && loops; c++) {
        depth += (*c == '{') - (*c == '}');
        if (!is_word(*c) || is_word(c[-1]) || c[-1] == '.' || c[-1] == '>') continue;
        if (is_name(c, given, count)) {
            const char* start = c;              // for (uint i = 0; i < count; i++)
            while (start > text && start[-1] != '\n') start--;
            loops = ++uses == 1 && starts(skip_spaces(start), "for (") && c[-2] == '<' && c[count] == ';';
            index = c - 3;
            while (index > text && is_word(index[-1])) index--;
            index_length = (size_t) (c - 3 - index);
            c += strcspn(c, "\n") - 1;          // past the for's own, its {
            body = ++depth;
        } else if (is_name(c, parts[0], list)) {
            const char* at = c + list + 1;
            size_t length = 0;
            while (c[list] == '[' && is_word(at[length])) length++;
            loops = length && at[length] == ']' && !isdigit((unsigned char) *at) &&
                index && length == index_length && !strncmp(at, index, length);
            c = at + length;
        } else if (body && depth >= body && is_name(c, index, index_length)) {
            loops = 0;
        }
    }
    printf("children\t%s\t%.*s\t%s:%d\n", loops && uses == 1 && index ? "loop" : "list", size, parts[1], path, line);
}

static void read_file(const char* path, int only_uses) {
    char* text = read_text(path);
    if (!text) {
        fprintf(stderr, "couldn't read [%s]\n", path);
        exit(2);
    }
    blank_comments(text);
    const int module = only_uses ? 0 : get_module(path);
    const int writes = !only_uses && strstr(path, "/sys/") && strcmp(modules[module], "_");
    const char* declared = NULL;    // a name here is no use of it
    int line = 1, in_macro = 0;
    for (const char* c = text; *c;) {
        if (c == text || c[-1] == '\n') {
            if (!in_macro) in_macro = *skip_spaces(c) == '#' && strspn(c, " \t") == (size_t) (skip_spaces(c) - c);
            else if (c - 2 < text || (c[-2] != '\\' && !(c[-2] == '\r' && c[-3] == '\\'))) in_macro = *c == '#';
            size_t length;
            int body;
            const char* name = in_macro ? NULL : function_name(c, &length, &body);
            if (name) {
                declared = name;
                if (body && !only_uses) {
                    Name* function = get_name(name, length);
                    if (!function->function) function->function = place_of(path, line);
                    if (!only_registers(function->name)) printf("long\t%s\t%d\t%s:%d\n", function->name, function_lines(c), path, line);
                }
            }
        }
        if (!is_word(*c)) {
            line += *c++ == '\n';
            continue;
        }
        const char* word = c;
        while (is_word(*c)) c++;
        const size_t length = (size_t) (c - word);
        if (isdigit((unsigned char) *word)) continue;
        const char* next = c + strspn(c, " \t");
        if (in_macro && pasted_count < 4095) {
            const char* before = word;
            while (before > text && before[-1] == ' ') before--;
            if (length > 3 && starts(next, "##")) pasted[pasted_count++] = copy(word, length);
            if (length > 3 && before > text + 1 && before[-1] == '#' && before[-2] == '#') {
                pasted_after[pasted_count] = 1;
                pasted[pasted_count++] = copy(word, length);
            }
        }
        // declared and registered: zox_tag(T), zoxc_x(T), zoxd_x(T). The two of zoxc_dirty(T) have names of their own
        const int declares = starts(word, "zoxc") || (length == 7 && starts(word, "zox_tag"));
        if (*next == '(' && !in_macro && (declares || starts(word, "zoxd"))) {
            declared = skip_spaces(next + 1);
            size_t size = 0;
            while (is_word(declared[size])) size++;
            if (declares && !only_uses && size && isupper((unsigned char) *declared) && !(length == 10 && starts(word, "zoxc_dirty"))) {
                Name* component = get_name(declared, size);
                if (!component->component) {
                    component->component = place_of(path, line);
                    component->owner = module;
                }
            }
        }
        if (writes && !in_macro && *next == '(') read_writer(word, length, next, module);
        if (!only_uses && !in_macro && *next == '(' && starts(word, "zox_get_children") && strcmp(modules[module], "_") &&
            (length == 16 || length == 22 || length == 32)) {
            read_fetch(text, word, next, path, line);
        }
        if (word != declared) get_name(word, length)->uses++;
        // a component in another name: set_X, X_add
        for (size_t i = 1; i < length; i++) {
            if (word[i] != '_') continue;
            if (isupper((unsigned char) *word)) get_name(word, i)->uses++;
            if (i + 1 < length && isupper((unsigned char) word[i + 1])) get_name(word + i + 1, length - i - 1)->uses++;
        }
    }
    free(text);
}

static int is_used(const char* name, size_t length) {
    if (!length) return 0;
    const Name* found = &names[slot_of(names, names_room, name, length)];
    return found->name && found->uses > 0;
}

// a macro's piece and a name that is used make this one
static int could_be_pasted(const char* name) {
    const size_t length = strlen(name);
    for (int i = 0; i < pasted_count; i++) {
        const size_t part = strlen(pasted[i]);
        if (part >= length) continue;
        if (!pasted_after[i] && !strncmp(name, pasted[i], part) && is_used(name + part, length - part)) return 1;
        if (pasted_after[i] && !strcmp(name + length - part, pasted[i]) && is_used(name, length - part)) return 1;
    }
    return 0;
}

int main(void) {
#ifdef _WIN32
    extern int _setmode(int, int);
    _setmode(1, 0x8000);            // the scripts that read this take no \r
#endif
    char path[600];
    int files = 0;
    while (fgets(path, sizeof(path), stdin)) {
        path[strcspn(path, "\r\n")] = 0;
        if (!path[0]) continue;
        read_file(path + (path[0] == '+'), path[0] == '+');
        files++;
    }
    if (!files) {
        fprintf(stderr, "no files to read\n");
        return 2;
    }
    for (size_t i = 0; i < names_room; i++) {
        const Name* name = &names[i];
        if (!name->name) continue;
        int writers = 0;
        for (int m = 0; m < modules_count; m++) writers += name->writers[m / 8] >> m % 8 & 1;
        if (name->component && writers) {
            printf("writers\t%s\t%s\t%d\t", name->name, modules[name->owner], writers);
            for (int m = 0, first = 1; m < modules_count; m++) {
                if (name->writers[m / 8] >> m % 8 & 1) printf("%s%s", first ? "" : " ", modules[m]), first = 0;
            }
            printf("\n");
        }
        if (name->uses) continue;
        if (name->component) printf("dead\tcomponent\t%s\t%s\t-\n", name->name, name->component);
        else if (name->function && !starts(name->name, "import_") && !starts(name->name, "Java_") && strcmp(name->name, "main") && strcmp(name->name, "WinMain"))
            printf("dead\tfunction\t%s\t%s\t%s\n", name->name, name->function, could_be_pasted(name->name) ? "pasted" : "-");
    }
    return 0;
}
