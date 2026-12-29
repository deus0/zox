// A number's place in its array: found at once by who reads, looked for by who writes

enum { trees_max_number = 1 << 20 };    // past it a number read is a broken one: nothing is made as big as it says

static byte trees_numbers_grow(void** data, size_t* capacity, size_t count, size_t size) {
    if (count <= *capacity) return 1;
    if (count > trees_max_number) {
        zox_logw("trees, no number past [%i] is taken: [%zu]", trees_max_number, count);
        return 0;
    }
    size_t next = *capacity ? *capacity : 32;
    while (next < count) next *= 2;
    byte* grown = realloc(*data, next * size);
    if (!grown) return 0;
    memset(grown + *capacity * size, 0, (next - *capacity) * size);
    *data = grown;
    *capacity = next;
    return 1;
}

static byte trees_add_name(trees_numbers* numbers, entity target) {
    if (!trees_numbers_grow((void**) &numbers->names, &numbers->name_capacity, numbers->name_count + 1, sizeof(entity))) return 0;
    numbers->names[numbers->name_count++] = target;
    return 1;
}

static ulong trees_name_number(const trees_numbers* numbers, entity target) {
    for (size_t i = 0; i < numbers->name_count; i++) if (numbers->names[i] == target) return i + 1;
    return 0;
}

static ulong trees_thing_number(const trees_numbers* numbers, ulong id) {
    for (size_t i = 0; i < numbers->thing_count; i++) if (numbers->things[i].id == id) return i + 1;
    return 0;
}

static byte trees_set_thing(trees_numbers* numbers, ulong number, ulong id, entity e) {
    if (!number || !trees_numbers_grow((void**) &numbers->things, &numbers->thing_capacity, number, sizeof(trees_thing))) return 0;
    numbers->things[number - 1] = (trees_thing) { id, e };
    if (number > numbers->thing_count) numbers->thing_count = number;
    return 1;
}

void trees_numbers_free(trees_numbers* numbers) {
    free(numbers->names);
    free(numbers->things);
    free(numbers->fresh.data);
    *numbers = (trees_numbers) { 0 };
}
