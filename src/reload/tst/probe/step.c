#define probe_step 1
const int probe_add = 1;

// every unit that uses it has its own copy
static inline int probe_inline_step(void) {
    return probe_step;
}
