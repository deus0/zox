// What a module's changed header (_.h) means for the units that have it built in, for a program that takes modules in while
//  it runs (bsh/devops/library.sh)
//   header_changes --inlines <header>      its inline functions as a table in c, by its own #if lines: a unit with that has
//       them all, so the loader can point every other unit's copy there (src/reload)
//   header_changes <folder> <header>...    all the program's headers, compared with that folder's copies: a name a line, of
//       whatever else changed (a #define, a constant, what a function takes) and of what is made from those: who uses one of
//       them has to be built again. "restart <name>" if what is stored changed: a struct made with one, a shared variable
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char* text;
    int is_function;    // with a body: text ends before it
    int is_new;
} Item;

typedef struct {
    Item* list;
    int count;
} Items;

typedef struct {
    char** list;
    int count;
} Names;

static int is_word(char c) { return isalnum((unsigned char) c) || c == '_'; }

static char* read_file(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) return NULL;
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    rewind(file);
    char* text = malloc((size_t) size + 1);
    text[fread(text, 1, (size_t) size, file)] = 0;
    fclose(file);
    return text;
}

// past a string, a character or a comment, else the same place
static const char* skip_quiet(const char* c) {
    if (*c == '"' || *c == '\'') {
        const char quote = *c++;
        while (*c && *c != quote) c += *c == '\\' && c[1] ? 2 : 1;
        return *c ? c + 1 : c;
    }
    if (c[0] == '/' && c[1] == '/') {
        while (*c && *c != '\n') c++;
    } else if (c[0] == '/' && c[1] == '*') {
        const char* end = strstr(c + 2, "*/");
        return end ? end + 2 : c + strlen(c);
    }
    return c;
}

static void add_item(Items* items, const char* begin, const char* end, int is_function) {
    items->list = realloc(items->list, sizeof(Item) * (size_t) (items->count + 1));
    items->list[items->count++] = (Item) { .text = strndup(begin, (size_t) (end - begin)), .is_function = is_function };
}

// a header's declarations and #defines, one each
static Items read_items(const char* c) {
    Items items = { 0 };
    while (*c) {
        if (isspace((unsigned char) *c)) {
            c++;
            continue;
        }
        const char* begin = c;
        if (skip_quiet(c) != c) {
            c = skip_quiet(c);
            continue;
        }
        if (*c == '#') {
            while (*c && *c != '\n') c += *c == '\\' && c[1] ? 2 : 1;
            add_item(&items, begin, c, 0);
            continue;
        }
        const char* body = NULL;
        int depth = 0, is_value = 0, has_call = 0;
        while (*c) {
            const char* next = skip_quiet(c);
            if (next != c) {
                c = next;
                continue;
            }
            is_value |= !depth && *c == '=';
            has_call |= !depth && *c == '(';
            if (*c == '{' && !depth++ && has_call && !is_value) body = c;
            if (*c == '}' && !--depth && body) break;
            if (*c++ == ';' && !depth) break;
        }
        // always_inline: no copy to point elsewhere, so its users are built again
        const int is_inline = body && !strncmp(begin, "static inline", 13) && !(memmem(begin, (size_t) (body - begin), "always_inline", 13));
        if (body && *c == '}') c++;
        add_item(&items, begin, is_inline ? body : c, is_inline);
    }
    return items;
}

static int has_name(const Names* names, const char* text, size_t length) {
    for (int i = 0; i < names->count; i++) {
        if (strlen(names->list[i]) == length && !strncmp(names->list[i], text, length)) return 1;
    }
    return 0;
}

static int add_name(Names* names, const char* text, size_t length) {
    if (!length || isdigit((unsigned char) *text) || has_name(names, text, length)) return 0;
    names->list = realloc(names->list, sizeof(char*) * (size_t) (names->count + 1));
    names->list[names->count++] = strndup(text, length);
    return 1;
}

// what an item names: a macro, a function, else each variable or type before a , ; = or [
static int add_item_names(Names* names, const Item* item) {
    const char* c = item->text;
    int added = 0;
    if (*c == '#') {
        c++;
        while (*c == ' ') c++;
        if (strncmp(c, "define", 6) && strncmp(c, "undef", 5)) return 0;    // an #if: what is in it is another item
        while (is_word(*c)) c++;
        while (*c == ' ') c++;
        const char* begin = c;
        while (is_word(*c)) c++;
        return add_name(names, begin, (size_t) (c - begin));
    }
    const char* word = NULL;
    size_t length = 0;
    int depth = 0;
    while (*c) {
        if (is_word(*c)) {
            word = c;
            while (is_word(*c)) c++;
            length = (size_t) (c - word);
            continue;
        }
        if (*c == '(' && !depth && word) {
            const char* inside = c + 1;
            while (*inside == ' ') inside++;
            if (*inside == '*') {       // a pointer to a function
                c = inside + 1;
                continue;
            }
            if (length != 13 || strncmp(word, "__attribute__", 13)) return added + add_name(names, word, length);
        }
        if (!depth && word && strchr(",;=[)", *c)) {
            added += add_name(names, word, length);
            word = NULL;
        }
        depth += *c == '{' || *c == '[';
        if (*c == '}' || *c == ']') {
            depth--;
            word = NULL;    // what was inside
        }
        c++;
    }
    return added;
}

static int mentions(const Item* item, const Names* names) {
    const char* c = item->text;
    while (*c) {
        const char* next = skip_quiet(c);
        if (next != c) {
            c = next;
        } else if (is_word(*c)) {
            const char* begin = c;
            while (is_word(*c)) c++;
            if (has_name(names, begin, (size_t) (c - begin))) return 1;
        } else {
            c++;
        }
    }
    return 0;
}

static int has_item(const Items* items, const char* text) {
    for (int i = 0; i < items->count; i++) {
        if (!strcmp(items->list[i].text, text)) return 1;
    }
    return 0;
}

static int is_shape(const Item* item) {
    return !strncmp(item->text, "typedef", 7) || !strncmp(item->text, "struct", 6) || !strncmp(item->text, "union", 5);
}

static int is_variable(const Item* item) { return !strncmp(item->text, "extern", 6) && !strchr(item->text, '('); }

static void print_restart(const Item* item) {
    Names names = { 0 };
    add_item_names(&names, item);
    printf("restart %s\n", names.count ? names.list[names.count - 1] : "a type");
}

static int print_inlines(const char* path) {
    const char* text = read_file(path);
    if (!text) return 1;
    const Items items = read_items(text);
    printf("const struct {\n    const char* name;\n    const void* address;\n} zox_library_inlines[] = {\n");
    for (int i = 0; i < items.count; i++) {
        const Item* item = &items.list[i];
        const char* c = item->text + 1;
        while (*c == ' ') c++;
        if (item->text[0] == '#' && (!strncmp(c, "if", 2) || !strncmp(c, "el", 2) || !strncmp(c, "endif", 5))) {
            printf("%s\n", item->text);
        } else if (item->is_function) {
            Names names = { 0 };
            if (add_item_names(&names, item)) printf("    { \"%s\", %s },\n", names.list[0], names.list[0]);
        }
    }
    printf("    { 0, 0 }\n};\n");
    return 0;
}

int main(int count, char** args) {
    if (count == 3 && !strcmp(args[1], "--inlines")) return print_inlines(args[2]);
    if (count < 3) {
        fprintf(stderr, "header_changes --inlines <header> | <folder> <header>...\n");
        return 2;
    }
    Names names = { 0 };
    Items* all = calloc((size_t) count, sizeof(Items));
    for (int h = 2; h < count; h++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", args[1], args[h]);
        const char* text = read_file(args[h]);
        const char* before = read_file(path);
        if (!text) continue;
        all[h] = read_items(text);
        if (!before || !strcmp(before, text)) continue;
        const Items old = read_items(before);
        Names old_names = { 0 };
        for (int i = 0; i < old.count; i++) {
            if (is_variable(&old.list[i])) add_item_names(&old_names, &old.list[i]);
            if (!has_item(&all[h], old.list[i].text)) add_item_names(&names, &old.list[i]);
        }
        for (int i = 0; i < all[h].count; i++) {
            const Item* item = &all[h].list[i];
            if (has_item(&old, item->text)) continue;
            if (is_variable(item) && mentions(item, &old_names)) print_restart(item);
            add_item_names(&names, item);
        }
    }
    for (int added = names.count; added;) {
        added = 0;
        for (int h = 2; h < count; h++) {
            for (int i = 0; i < all[h].count; i++) {
                Item* item = &all[h].list[i];
                if (item->is_function || item->is_new || !mentions(item, &names)) continue;
                item->is_new = 1;
                if ((is_shape(item) && !strchr(item->text, '(')) || (is_variable(item) && strchr(item->text, '['))) print_restart(item);
                added += add_item_names(&names, item);
            }
        }
    }
    for (int i = 0; i < names.count; i++) printf("%s\n", names.list[i]);
    return 0;
}
