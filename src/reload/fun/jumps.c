// An old function made to jump to its new one: whatever holds its address, or calls it, runs the new code
//  - its first 5 bytes, the least a function has, reach 2gb and libraries are mapped further than that: it jumps to a
//    second jump put close to it, which holds the whole address
//  - only between systems, on the main thread: no worker is running the module's code. One on this thread's own stack
//    goes on in the old code, past its first bytes
enum { jump_size = 5, jump_whole_size = 14 };

// memory a jump from each of these can reach, below the image they're in
static byte* map_jumps(size_t size, const byte* lowest, const byte* highest) {
    const ulong step = 1ul << 16;       // 32768 places: a program loads all day
    for (ulong down = step; down < INT32_MAX && (ulong) lowest > down; down += step) {
        byte* hint = (byte*) (((ulong) lowest - down) & ~(step - 1));
        byte* jumps = mmap(hint, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (jumps == MAP_FAILED) {
            return NULL;
        }
        if (jumps < lowest && highest - jumps < INT32_MAX) {
            return jumps;
        }
        munmap(jumps, size);
    }
    return NULL;
}

// returns how many of the old functions jump now, -1 if they can't
static int jump_functions(const library_symbols* old, const library_symbols* new) {
    const ulong page = (ulong) sysconf(_SC_PAGESIZE);
    const library_symbol** found = malloc((old->count + 1) * sizeof(*found));
    const byte* lowest = NULL;
    const byte* highest = NULL;
    int count = 0;
    for (size_t i = 0; i < old->count; i++) {
        found[i] = find_library_symbol(new, &old->list[i]);
        if (found[i]) {
            const byte* at = old->list[i].address;
            lowest = !count || at < lowest ? at : lowest;
            highest = !count || at > highest ? at : highest;
            count++;
        }
    }
    if (!count) {
        free(found);
        return 0;
    }
    const size_t size = (size_t) count * jump_whole_size;
    byte* jumps = map_jumps(size, lowest, highest);
    byte* code = (byte*) ((ulong) lowest & ~(page - 1));
    const size_t code_size = (size_t) (highest + jump_size - code);
    if (!jumps || mprotect(code, code_size, PROT_READ | PROT_WRITE | PROT_EXEC)) {
        free(found);
        return -1;
    }
    byte* jump = jumps;
    for (size_t i = 0; i < old->count; i++) {
        if (!found[i]) {
            continue;
        }
        // jmp *[the 8 bytes after it]
        memcpy(jump, (const byte[]) { 0xff, 0x25, 0, 0, 0, 0 }, 6);
        memcpy(jump + 6, &found[i]->address, 8);
        // jmp by this much from its end
        const int by = (int) (jump - (old->list[i].address + jump_size));
        old->list[i].address[0] = 0xe9;
        memcpy(old->list[i].address + 1, &by, 4);
        jump += jump_whole_size;
    }
    mprotect(jumps, size, PROT_READ | PROT_EXEC);
    mprotect(code, code_size, PROT_READ | PROT_EXEC);
    free(found);
    return count;
}
