// What each function in the source calls, followed down to what only the main thread does (style.c's mainthread rule)
//  - read by name: a call through a pointer isn't followed, two functions of one name (opengl's, vulkan's) count as one, a macro is a function

typedef struct {
    char* name;
    const char* body;
    const char* end;
    int main_thread;    // it, or something it calls, creates an entity (call_creates) or talks to the gpu, the window or the speakers (call_draws)
    int next;           // the next in its bucket, 1 the first function
} Function;

enum { call_creates = 1, call_draws = 2 };

#define function_buckets 65536
static Function* functions;
static int functions_count, functions_room;
static int function_heads[function_buckets];

static unsigned name_bucket(const char* name, int length) {
    unsigned hash = 2166136261u;
    for (int i = 0; i < length; i++) hash = (hash ^ (unsigned char) name[i]) * 16777619u;
    return hash % function_buckets;
}

static void add_function(const char* name, int length, const char* body, const char* end) {
    if (functions_count == functions_room) {
        functions_room = functions_room ? functions_room * 2 : 4096;
        functions = realloc(functions, functions_room * sizeof(Function));
    }
    char* kept = calloc(length + 1, 1);
    memcpy(kept, name, length);
    const unsigned bucket = name_bucket(name, length);
    functions[functions_count++] = (Function) { kept, body, end, 0, function_heads[bucket] };
    function_heads[bucket] = functions_count;
}

// each function of that name, one after another: 0 the first, then the last given; 0 when there are no more
static int next_function(int from, const char* name, int length) {
    int i = from ? functions[from - 1].next : function_heads[name_bucket(name, length)];
    while (i && (strncmp(functions[i - 1].name, name, length) || functions[i - 1].name[length])) i = functions[i - 1].next;
    return i;
}

// the main thread's own calls: an entity created, the gpu, the window, the speakers
static int is_main_thread_call(const char* name, int length) {
    static const char* const names[] = { "zox_instance", "zox_ins", "zox_clone", "zox_new", "zox_bulk_spawn", "zox_make_prefab" };
    static const char* const starts[] = { "spawn_", "zox_gpu_", "SDL_", "zox_sdl_", "Mix_", "vulkan_", "opengl_",
        "frame_begin" };     // a headset's frame (xr_runtime): its xrWaitFrame is behind a pointer
    static const char* const apis[] = { "gl", "vk", "xr" };     // glClear, vkQueueSubmit, xrWaitFrame
    const char* after = name + length;
    while (*after == ' ') after++;
    if (*after != '(') return 0;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if ((int) strlen(names[i]) == length && !strncmp(name, names[i], length)) return call_creates;
    }
    for (size_t i = 0; i < sizeof(starts) / sizeof(starts[0]); i++) {
        if (!strncmp(name, starts[i], strlen(starts[i]))) return i ? call_draws : call_creates;    // spawn_ first
    }
    for (size_t i = 0; i < sizeof(apis) / sizeof(apis[0]); i++) {
        if (length > 2 && !strncmp(name, apis[i], 2) && isupper((unsigned char) name[2])) return call_draws;
    }
    return 0;
}

static int is_main_thread_function(const char* name, int length) {
    int calls = 0;
    for (int i = next_function(0, name, length); i; i = next_function(i, name, length)) {
        calls |= functions[i - 1].main_thread;
    }
    return calls;
}

// a file's functions: each starts at column 0 and ends at a } at column 0 (#if branches leave the braces between uneven)
static void read_functions(const char* text) {
    for (const char* c = text; *c;) {
        const char* end = strchr(c, '\n');
        end = end ? end : c + strlen(c);
        const char* open = is_word(*c) ? memchr(c, '(', end - c) : NULL;
        if (open) {
            const char* name_end = open;
            while (name_end > c && name_end[-1] == ' ') name_end--;
            const char* name = word_back(c, name_end);
            const char* body = open;
            int depth = 0;
            do {
                depth += (*body == '(') - (*body == ')');
                body++;
            } while (*body && depth);
            while (isspace((unsigned char) *body)) body++;
            if (*body == '{' && name > c && name_end > name) {
                const char* line_end = strchr(body, '\n');
                const char* close = line_end ? memchr(body, '}', line_end - body) : NULL;     // all on one line
                if (!close) close = strstr(body, "\n}");
                if (!close) return;
                add_function(name, (int) (name_end - name), body, close);
                end = strchr(close + 1, '\n');
                end = end ? end : close + strlen(close);
            }
        }
        c = *end ? end + 1 : end;
    }
}

// a file's macros that take arguments, each a function whose body is the rest of its lines (a \ goes on to the next)
static void read_macros(const char* text) {
    static const char define[] = "#define ";
    for (const char* c = strstr(text, define); c; c = strstr(c, define)) {
        const char* name = c + sizeof(define) - 1;
        const char* end = name;
        while (is_word(*end)) end++;
        const int length = (int) (end - name);
        const char* body = end;
        while (*end && !(*end == '\n' && end[-1] != '\\')) end++;
        if (*body == '(' && length) add_function(name, length, body, end);
        c = end;
    }
}

// marks what calls the main thread's, then what calls those, till no more are marked
static void mark_main_thread_functions(void) {
    for (int marked = 1; marked;) {
        marked = 0;
        for (int i = 0; i < functions_count; i++) {
            Function* function = &functions[i];
            for (const char* c = function->body; c < function->end; c++) {
                if (!is_word(*c)) continue;
                int length = 1;
                while (is_word(c[length])) length++;
                const int calls = function->main_thread | is_main_thread_call(c, length) | is_main_thread_function(c, length);
                marked |= calls != function->main_thread;
                function->main_thread = calls;
                c += length - 1;
            }
        }
    }
}
