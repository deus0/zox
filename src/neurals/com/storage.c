// arrays shared by all copied from one, i.e. a cluster's wiring by its kind: freed with the last that has it
typedef union {
    unsigned references;
    double alignment;
} neural_buffer;

static void* neural_buffer_new(size_t bytes) {
    if (!bytes || bytes > SIZE_MAX - sizeof(neural_buffer)) {
        return NULL;
    }
    neural_buffer* header = zox_malloc(sizeof(*header) + bytes);
    if (!header) {
        return NULL;
    }
    header->references = 1;
    return header + 1;
}

static void neural_buffer_retain(const void* value) {
    if (value) {
        neural_buffer* header = (neural_buffer*) value - 1;
        __atomic_add_fetch(&header->references, 1, __ATOMIC_RELAXED);
    }
}

static void neural_buffer_release(const void* value) {
    if (value) {
        neural_buffer* header = (neural_buffer*) value - 1;
        if (!__atomic_sub_fetch(&header->references, 1, __ATOMIC_ACQ_REL)) {
            zox_free(header);
        }
    }
}

// written in place only once it's its own (own_ClusterWeights). Two workers may each copy the same one at a time
static inline byte neural_buffer_alone(const void* value) {
    return !value || __atomic_load_n(&((const neural_buffer*) value - 1)->references, __ATOMIC_ACQUIRE) == 1;
}

#define zoxc_neural_shared(T, type) \
typedef struct { type* value; int length; } T; \
zoxc_custom(T); \
zox_ctor(T, ptr, { *ptr = (T) { 0 }; }) \
static void dispose_##T(T* ptr) { \
    neural_buffer_release(ptr->value); \
    *ptr = (T) { 0 }; \
} \
zox_dtor(T, ptr, { dispose_##T(ptr); }) \
zox_move(T, dst, src, { \
    if (dst != src) { \
        dispose_##T(dst); \
        *dst = *src; \
        *src = (T) { 0 }; \
    } \
}) \
zox_copy(T, dst, src, { \
    if (dst != src) { \
        neural_buffer_retain(src->value); \
        dispose_##T(dst); \
        *dst = *src; \
    } \
}) \
static void initialize_##T(T* ptr, int length) { \
    ptr->value = neural_buffer_new((size_t) length * sizeof(type)); \
    ptr->length = ptr->value ? length : 0; \
} \
static inline void own_##T(T* ptr) { \
    if (!neural_buffer_alone(ptr->value)) { \
        T own = { 0 }; \
        initialize_##T(&own, ptr->length); \
        memcpy(own.value, ptr->value, own.length * sizeof(type)); \
        dispose_##T(ptr); \
        *ptr = own; \
    } \
}
