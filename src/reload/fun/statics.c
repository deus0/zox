// A module's static variables go on in its new build: its shared ones are the program's (library.sh), these are its own
static void copy_statics(void* from, void* to, const char* unit) {
    library_symbols old = read_library_symbols(from, unit, STT_OBJECT, NULL);
    library_symbols new = read_library_symbols(to, unit, STT_OBJECT, NULL);
    for (size_t i = 0; i < new.count; i++) {
        const library_symbol* was = find_library_symbol(&old, &new.list[i]);
        if (was && was->size == new.list[i].size) {     // another size is another type: it starts over
            memcpy(new.list[i].address, was->address, was->size);
        }
    }
    dispose_library_symbols(&old);
    dispose_library_symbols(&new);
}
