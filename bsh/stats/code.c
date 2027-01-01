// src's size per module (bsh/stats/code.sh runs it)
//  - code <baseline> [--save] [--files N] < files, a path a line, each src/..
//  - lines: code (not blank, not only a comment), comments, blank; a module's tests (its tst folders) counted apart
//  - the N biggest files, and the modules over their baseline by more than 5% (and 50 lines)
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
    #include <fcntl.h>
    #include <io.h>
#endif

#define max_modules 512
#define max_path 1024

typedef struct {
    int code, comment, blank;
} Lines;

typedef struct {
    char name[128];
    Lines lines;
    int tests, files;
    int base;                       // its code in the baseline, -1 when it isn't there
} Module;

typedef struct {
    char* path;
    int lines;
} File;

static Module modules[max_modules];
static int modules_count;

static void fail(const char* problem, const char* name) {
    fprintf(stderr, "!! %s [%s]\n", problem, name);
    exit(1);
}

static Module* get_module(const char* name, size_t length) {
    for (int i = 0; i < modules_count; i++) {
        if (strlen(modules[i].name) == length && !memcmp(modules[i].name, name, length)) {
            return &modules[i];
        }
    }
    if (modules_count == max_modules || length >= sizeof(modules[0].name)) {
        fail("no room for the module", name);
    }
    Module* module = &modules[modules_count++];
    memcpy(module->name, name, length);
    module->base = -1;
    return module;
}

static char* read_file(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        fail("can't read", path);
    }
    size_t size = 0, room = 1 << 16, got;
    char* text = malloc(room);
    while (text && (got = fread(text + size, 1, room - size - 1, file)) > 0) {
        size += got;
        if (room - size < 2) {
            text = realloc(text, room *= 2);
        }
    }
    if (!text) {
        fail("no memory for", path);
    }
    fclose(file);
    text[size] = 0;
    return text;
}

static Lines count_lines(const char* path) {
    Lines lines = { 0 };
    int in_block = 0;
    char* text = read_file(path);
    for (char* line = text; *line;) {
        char* end = line + strcspn(line, "\n");
        char* next = *end ? end + 1 : end;
        *end = 0;
        while (isspace((unsigned char) *line)) line++;
        if (!*line) {
            lines.blank++;
        } else if (in_block || !strncmp(line, "/*", 2)) {
            lines.comment++;
            in_block = !strstr(line, "*/");
        } else if (!strncmp(line, "//", 2)) {
            lines.comment++;
        } else {
            lines.code++;
        }
        line = next;
    }
    free(text);
    return lines;
}

static File add_file(const char* path) {
    const char* name = strchr(path, '/');
    if (!name) {
        fail("not a path in src", path);
    }
    const char* end = strchr(++name, '/');
    Module* module = end ? get_module(name, end - name) : get_module("(root)", 6);
    const Lines lines = count_lines(path);
    if (end && strstr(end, "/tst/")) {
        module->tests += lines.code;
    } else {
        module->lines.code += lines.code;
        module->lines.comment += lines.comment;
        module->lines.blank += lines.blank;
    }
    module->files++;
    File file = { malloc(strlen(path) + 1), lines.code + lines.comment };
    if (!file.path) {
        fail("no memory for", path);
    }
    strcpy(file.path, path);
    return file;
}

// the code of each module in the baseline, its sum. -1 without one. A module that's gone counts in the sum only
static int read_baseline(const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        return -1;
    }
    char line[max_path], name[128];
    int code, tests, sum = -1;
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#' || sscanf(line, "%127s %d %d", name, &code, &tests) != 3) {
            continue;
        }
        sum = (sum < 0 ? 0 : sum) + code;
        for (int i = 0; i < modules_count; i++) {
            if (!strcmp(modules[i].name, name)) {
                modules[i].base = code;
            }
        }
    }
    fclose(file);
    return sum;
}

static void save_baseline(const char* path) {
    FILE* file = fopen(path, "wb");
    if (!file) {
        fail("can't write", path);
    }
    fprintf(file, "# the code stats baseline (bash bsh/stats/code.sh --save): module, code lines, test lines\n");
    fprintf(file, "module code tests\n");
    for (int i = 0; i < modules_count; i++) {
        fprintf(file, "%s %d %d\n", modules[i].name, modules[i].lines.code, modules[i].tests);
    }
    fclose(file);
}

static int by_name(const void* a, const void* b) {
    return strcmp(((const Module*) a)->name, ((const Module*) b)->name);
}

static int by_code(const void* a, const void* b) {
    const int more = ((const Module*) b)->lines.code - ((const Module*) a)->lines.code;
    return more ? more : by_name(a, b);
}

static int by_lines(const void* a, const void* b) {
    const int more = ((const File*) b)->lines - ((const File*) a)->lines;
    return more ? more : strcmp(((const File*) b)->path, ((const File*) a)->path);
}

static int has_grown(const Module* module) {
    const int more = module->lines.code - module->base;
    return module->base >= 0 && more > 50 && more * 20 > module->base;
}

static void print_modules(int base_sum) {
    Module total = { 0 };
    for (int i = 0; i < modules_count; i++) {
        total.lines.code += modules[i].lines.code;
        total.lines.comment += modules[i].lines.comment;
        total.lines.blank += modules[i].lines.blank;
        total.tests += modules[i].tests;
        total.files += modules[i].files;
    }
    printf("# src: %d lines of code, %d of comments, %d blank, %d of tests, %d files\n",
        total.lines.code, total.lines.comment, total.lines.blank, total.tests, total.files);
    printf("%-16s %7s %7s %8s %6s %8s\n", "module", "code", "tests", "comment", "files", "change");
    for (int i = 0; i < modules_count; i++) {
        const Module* module = &modules[i];
        char change[32] = "";
        if (module->base >= 0) {
            const int more = module->lines.code - module->base;
            snprintf(change, sizeof(change), more ? "%+d" : "%d", more);
        } else if (base_sum >= 0) {
            strcpy(change, "new");
        }
        printf("%-16s %7d %7d %8d %6d %8s\n", module->name, module->lines.code, module->tests, module->lines.comment, module->files, change);
    }
    if (base_sum >= 0) {
        printf("total code %d (%+d since the baseline)\n", total.lines.code, total.lines.code - base_sum);
    }
}

static void print_grown(void) {
    int grown = 0;
    for (int i = 0; i < modules_count; i++) {
        const Module* module = &modules[i];
        if (!has_grown(module)) {
            continue;
        }
        if (!grown++) {
            printf("\ngrown over 5%% since the baseline:\n");
        }
        const int more = module->lines.code - module->base;
        printf("  %s +%d code lines (%d%%)\n", module->name, more, more * 100 / (module->base ? module->base : 1));
    }
}

int main(int argc, char** argv) {
    int save = 0, biggest = 12;
    if (argc < 2) {
        fail("give the baseline", argv[0]);
    }
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--save")) {
            save = 1;
        } else if (!strcmp(argv[i], "--files") && i + 1 < argc) {
            biggest = atoi(argv[++i]);
        } else {
            fail("not an option", argv[i]);
        }
    }
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);       // the scripts that read this take no \r
#endif
    File* files = NULL;
    int files_count = 0, room = 0;
    char path[max_path];
    while (fgets(path, sizeof(path), stdin)) {
        path[strcspn(path, "\r\n")] = 0;
        if (files_count == room) {
            files = realloc(files, (room = room ? room * 2 : 1024) * sizeof(File));
            if (!files) {
                fail("no memory for", path);
            }
        }
        files[files_count++] = add_file(path);
    }
    if (!files_count) {
        fail("no files given to", argv[0]);
    }
    const int base_sum = read_baseline(argv[1]);
    qsort(modules, modules_count, sizeof(Module), by_code);
    print_modules(base_sum);
    qsort(files, files_count, sizeof(File), by_lines);
    printf("\nbiggest files (code and comments):\n");
    for (int i = 0; i < files_count && i < biggest; i++) {
        printf("  %6d %s\n", files[i].lines, files[i].path);
    }
    print_grown();
    if (save) {
        qsort(modules, modules_count, sizeof(Module), by_name);
        save_baseline(argv[1]);
    }
    return 0;
}
