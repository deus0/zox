// Values a file names, and sums of them in its lines: value width=1.6, then size=$width,0.04,$width/2
//  - $name alone is the value as it's written, a word or several numbers too; else + - * / %, brackets, and the number nodes as functions
//    (fun/numbers.c: sin($turn), random($seed,2,4), pick(less($n,3),1,2)), no spaces
//  - they're worked out as the file's read, so a graph doesn't have them: a number node is one that does
#define node_sum_values 32
typedef struct {
    char names[node_sum_values][32];
    char texts[node_sum_values][96];        // "" one that's wired: known as the graph runs, not as its file's read
    entity types[node_sum_values];          // and what's on that wire (FloatValue), else 0
    int count;
} NodeSumValues;

static const char* node_sum_value(const NodeSumValues* values, const char* name, size_t length) {
    for (int i = 0; i < values->count; i++) {
        if (strlen(values->names[i]) == length && !strncmp(values->names[i], name, length)) {
            return values->texts[i];
        }
    }
    return NULL;
}

static size_t node_sum_name(const char* text) {
    size_t length = 0;
    while (isalnum((byte) text[length]) || text[length] == '_') {
        length++;
    }
    return length;
}

typedef struct {
    ecs* world;
    const entity_array_d* kinds;        // of nodes, the numbers' its functions
    const NodeSumValues* values;
    const char* at;
    int depth;
    byte wrong;
} NodeSum;

static double node_sum_all(NodeSum* s);

// c if it's next, and past it
static byte node_sum_next(NodeSum* s, char c) {
    const byte is = !s->wrong && *s->at == c;
    s->at += is;
    return is;
}

// the number node a function text begins with is named for, 0 if there's none
static entity node_sum_function(ecs* world, const entity_array_d* kinds, const char* text) {
    const size_t length = node_sum_name(text);
    return length && text[length] == '(' ? find_node_kind(world, kinds, text, length, zox_id(NodeNumber)) : 0;
}

// what's in its brackets given to it in the order of its inputs, those left out what they are when they aren't written
static double node_sum_call(NodeSum* s, entity function) {
    ecs* world = s->world;
    const NodeLine* line = zox_get(function, NodeLine);
    const NodeWork* work = zox_get(function, NodeNumber)->work;
    double in[3] = { 0 };
    s->at += node_sum_name(s->at) + 1;
    for (byte i = 1; i < line->count; i++) {        // its first is its name
        const char* otherwise = line->inputs[i].value;
        const byte written = i == 1 || node_sum_next(s, ',');
        s->wrong |= !written && !otherwise;
        in[i - 1] = written ? node_sum_all(s) : otherwise ? atof(otherwise) : 0;
    }
    s->wrong |= !node_sum_next(s, ')') || !work;
    return s->wrong ? 0 : work(in[0], in[1], in[2]);
}

static double node_sum_named(NodeSum* s) {
    const size_t length = node_sum_name(++s->at);
    const char* text = node_sum_value(s->values, s->at, length);
    char* end = NULL;
    const double number = text ? strtod(text, &end) : 0;
    s->wrong |= !text || end == text || *end;
    s->at += length;
    return number;
}

static double node_sum_written(NodeSum* s) {
    char* end = NULL;
    const double number = strtod(s->at, &end);
    s->wrong |= end == s->at || !(isdigit((byte) *s->at) || *s->at == '.');
    s->at = end;
    return number;
}

// a number, a value, a function, what's in brackets, or one of these under 0
static double node_sum_one(NodeSum* s) {
    s->wrong |= ++s->depth > 32;
    const entity function = s->wrong ? 0 : node_sum_function(s->world, s->kinds, s->at);
    double number = 0;
    if (function) {
        number = node_sum_call(s, function);
    } else if (node_sum_next(s, '-')) {
        number = -node_sum_one(s);
    } else if (node_sum_next(s, '(')) {
        number = node_sum_all(s);
        s->wrong |= !node_sum_next(s, ')');
    } else if (!s->wrong) {
        number = *s->at == '$' ? node_sum_named(s) : node_sum_written(s);
    }
    s->depth--;
    return number;
}

static double node_sum_times(NodeSum* s) {
    double number = node_sum_one(s);
    while (!s->wrong && *s->at && strchr("*/%", *s->at)) {
        const char way = *s->at++;
        const double by = node_sum_one(s);
        number = way == '*' ? number * by : way == '/' ? node_divide(number, by, 0) : node_rest(number, by, 0);
    }
    return number;
}

static double node_sum_all(NodeSum* s) {
    double number = node_sum_times(s);
    while (!s->wrong && (*s->at == '+' || *s->at == '-')) {
        const double sign = *s->at++ == '-' ? -1 : 1;
        number += sign * node_sum_times(s);
    }
    return number;
}

// a part ends at a comma, a space, an = or a quote, none of them in its brackets
static size_t node_sum_part(const char* words) {
    size_t length = 0;
    for (int in = 0; words[length] && (in > 0 || !strchr(", =\"", words[length])); length++) {
        in += words[length] == '(' ? 1 : words[length] == ')' ? -1 : 0;
    }
    return length;
}

// a part as it's written: a value's own text, or the number its sum is. 0 if it can't be worked out
static byte node_sum_text(NodeSum s, const char* part, char* text, int size) {
    const size_t length = strlen(part);
    const char* whole = part[0] == '$' && node_sum_name(part + 1) == length - 1 ? node_sum_value(s.values, part + 1, length - 1) : NULL;
    if (whole && whole[0]) {
        snprintf(text, size, "%s", whole);
        return 1;
    }
    s.at = part;
    const double number = node_sum_all(&s);
    snprintf(text, size, "%g", fabs(number) < 1e-9 ? 0 : number);
    return !s.wrong && !*s.at;
}

// words with every part that has a $ or is a function worked out, into text: 0 if one can't be, that one in wrong
static byte node_sums(ecs* world, const entity_array_d* kinds, const NodeSumValues* values, const char* words, char* text, int size, char* wrong, int wrong_size) {
    const NodeSum sum = { world, kinds, values, NULL, 0, 0 };
    int length = 0;
    while (*words) {
        const size_t part = node_sum_part(words);
        const byte is_sum = part && (memchr(words, '$', part) || node_sum_function(world, kinds, words));
        char written[160], worked[160];
        snprintf(written, sizeof(written), "%.*s", (int) part, words);
        if (is_sum && (part >= sizeof(written) || !node_sum_text(sum, written, worked, sizeof(worked)))) {
            snprintf(wrong, wrong_size, "%s", written);
            return 0;
        }
        length += is_sum ? snprintf(text + length, size - length, "%s", worked) : snprintf(text + length, size - length, "%.*s", (int) part, words);
        words += part;
        if (*words && length < size - 1) {
            text[length++] = *words++;
            text[length] = 0;
        }
        if (length >= size - 1) {
            snprintf(wrong, wrong_size, "a line this long");
            return 0;
        }
    }
    text[length] = 0;
    return 1;
}
