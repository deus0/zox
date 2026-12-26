// What a program or library has of a module, by name, from its file's symbols (static ones are only there)
typedef struct {
    const char* name;
    byte* address;
    size_t size;
} library_symbol;

typedef struct {
    byte* file;             // mapped, the names are in it
    size_t size;
    library_symbol* list;   // by name
    size_t count;
} library_symbols;

static int library_symbol_order(const void* a, const void* b) {
    return strcmp(((const library_symbol*) a)->name, ((const library_symbol*) b)->name);
}

static const library_symbol* find_library_symbol(const library_symbols* symbols, const library_symbol* like) {
    return bsearch(like, symbols->list, symbols->count, sizeof(library_symbol), library_symbol_order);
}

static void dispose_library_symbols(library_symbols* symbols) {
    if (symbols->file) {
        munmap(symbols->file, symbols->size);
    }
    free(symbols->list);
    *symbols = (library_symbols) { 0 };
}

static byte map_library_file(library_symbols* symbols, const char* path) {
    const int file = open(path, O_RDONLY);
    struct stat status;
    if (file < 0) {
        return 0;
    }
    if (!fstat(file, &status)) {
        void* mapped = mmap(NULL, (size_t) status.st_size, PROT_READ, MAP_PRIVATE, file, 0);
        if (mapped != MAP_FAILED) {
            symbols->file = mapped;
            symbols->size = (size_t) status.st_size;
        }
    }
    close(file);
    return symbols->file != NULL;
}

// type: STT_FUNC, its functions: the static ones of the module's own source file (unit) and every shared one, names are
//  the program's. inlines: static ones of these names are too, in any file. STT_OBJECT, that file's static variables, not those in functions (their names are numbered, step.3)
static library_symbols read_library_symbols(void* handle, const char* unit, byte type, const library_symbols* inlines) {
    library_symbols symbols = { 0 };
    const struct link_map* image = handle;      // what glibc's handles are
    if (!map_library_file(&symbols, image->l_name[0] ? image->l_name : "/proc/self/exe")) {
        return symbols;
    }
    const ElfW(Ehdr)* header = (const ElfW(Ehdr)*) symbols.file;
    const ElfW(Shdr)* sections = (const ElfW(Shdr)*) (symbols.file + header->e_shoff);
    const char* section_names = (const char*) symbols.file + sections[header->e_shstrndx].sh_offset;
    const ElfW(Shdr)* table = NULL;
    for (int i = 0; i < header->e_shnum && !table; i++) {
        table = sections[i].sh_type == SHT_SYMTAB ? &sections[i] : NULL;
    }
    if (!table) {
        return symbols;
    }
    const ElfW(Sym)* list = (const ElfW(Sym)*) (symbols.file + table->sh_offset);
    const size_t length = table->sh_size / sizeof(*list);
    const char* names = (const char*) symbols.file + sections[table->sh_link].sh_offset;
    symbols.list = malloc(length * sizeof(library_symbol));
    byte is_unit = 0;       // a source file's symbols follow its name
    for (size_t i = 0; i < length; i++) {
        const char* name = names + list[i].st_name;
        const byte kind = ELF64_ST_TYPE(list[i].st_info);
        if (kind == STT_FILE) {
            is_unit = !strcmp(name, unit);
        }
        if (kind != type || list[i].st_shndx == SHN_UNDEF || list[i].st_shndx >= SHN_LORESERVE) {
            continue;
        }
        const byte is_static = ELF64_ST_BIND(list[i].st_info) == STB_LOCAL;
        if (type == STT_FUNC && is_static && !is_unit && !(inlines && find_library_symbol(inlines, &(library_symbol) { .name = name }))) {
            continue;
        }
        if (type == STT_OBJECT) {
            const char* section = section_names + sections[list[i].st_shndx].sh_name;
            if (!is_static || !is_unit || strchr(name, '.') || (strcmp(section, ".data") && strcmp(section, ".bss"))) {
                continue;
            }
        }
        symbols.list[symbols.count++] = (library_symbol) { name, (byte*) image->l_addr + list[i].st_value, list[i].st_size };
    }
    qsort(symbols.list, symbols.count, sizeof(library_symbol), library_symbol_order);
    return symbols;
}
