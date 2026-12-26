// A module's inline functions: every unit that uses one has a copy of its own, a real function in a debug build (-O0). The
//  new build has them all, by name (bsh/devops/header_changes.c), so each copy, whatever unit it's in, is made to jump there
typedef struct {
    const char* name;
    const void* address;
} zox_library_inline;

static library_symbols read_library_inlines(void* handle) {
    library_symbols inlines = { 0 };
    const zox_library_inline* list = dlsym(handle, "zox_library_inlines");
    size_t count = 0;
    while (list && list[count].name) {
        count++;
    }
    inlines.list = malloc((count + 1) * sizeof(library_symbol));
    for (; inlines.count < count; inlines.count++) {
        inlines.list[inlines.count] = (library_symbol) { list[inlines.count].name, (byte*) list[inlines.count].address, 0 };
    }
    qsort(inlines.list, count, sizeof(library_symbol), library_symbol_order);
    return inlines;
}
