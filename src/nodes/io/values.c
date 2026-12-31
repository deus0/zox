// Node values as text: one table of kinds for the editor's fields, a node's properties and the command line's edits

typedef enum { tool_bytes, tool_ushorts, tool_ints, tool_floats } NodegraphEntryType;

typedef struct {
    const char* name;
    byte count;
    NodegraphEntryType entry;
    double low, high;
} NodegraphPropertyKind;

#define nodegraph_property_entries 6
typedef union {
    byte bytes[nodegraph_property_entries];
    ushort ushorts[nodegraph_property_entries];
    int ints[nodegraph_property_entries];
    float floats[nodegraph_property_entries];
} NodegraphEntries;

static const NodegraphPropertyKind nodegraph_property_kinds[] = {
    [tool_byte] = { "byte", 1, tool_bytes, 0, UINT8_MAX },
    [tool_byte3] = { "byte3", 3, tool_bytes, 0, UINT8_MAX },
    [tool_ushort] = { "ushort", 1, tool_ushorts, 0, USHRT_MAX },
    [tool_int] = { "int", 1, tool_ints, INT_MIN, INT_MAX },
    [tool_int3] = { "int3", 3, tool_ints, INT_MIN, INT_MAX },
    [tool_float] = { "float", 1, tool_floats, -FLT_MAX, FLT_MAX },
    [tool_float2] = { "float2", 2, tool_floats, -FLT_MAX, FLT_MAX },
    [tool_float3] = { "float3", 3, tool_floats, -FLT_MAX, FLT_MAX },
    [tool_color] = { "rgba", 4, tool_bytes, 0, UINT8_MAX },
    [tool_text] = { "text", 0, tool_bytes, 0, 0 },
    [tool_float6] = { "float6", 6, tool_floats, -FLT_MAX, FLT_MAX },
};

typedef struct {
    const char* name;
    entity component;
    NodegraphPropertyType type;
} NodegraphProperty;

// the value components a pin or a variable can have
static const struct { const char* name; entity* component; NodegraphPropertyType type; } nodegraph_values[] = {
    { "ByteValue", &zox_id(ByteValue), tool_byte },
    { "IntValue", &zox_id(IntValue), tool_int },
    { "FloatValue", &zox_id(FloatValue), tool_float },
    { "Byte3Value", &zox_id(Byte3Value), tool_byte3 },
    { "Int3Value", &zox_id(Int3Value), tool_int3 },
    { "Float2Value", &zox_id(Float2Value), tool_float2 },
    { "Float3Value", &zox_id(Float3Value), tool_float3 },
    { "ColorValue", &zox_id(ColorValue), tool_color },
    { "TextValue", &zox_id(TextValue), tool_text },
};
#define nodegraph_values_count (sizeof(nodegraph_values) / sizeof(*nodegraph_values))

// the one of e, 0 if none (a reference)
byte nodegraph_value_property(ecs* world, entity e, NodegraphProperty* property) {
    for (size_t i = 0; i < nodegraph_values_count; i++) {
        if (zox_has_id(e, *nodegraph_values[i].component)) {
            *property = (NodegraphProperty) { nodegraph_values[i].name, *nodegraph_values[i].component, nodegraph_values[i].type };
            return 1;
        }
    }
    return 0;
}

// the one that holds a type, 0 if none does
entity nodegraph_type_component(NodegraphPropertyType type) {
    for (size_t i = 0; i < nodegraph_values_count; i++) {
        if (nodegraph_values[i].type == type) {
            return *nodegraph_values[i].component;
        }
    }
    return 0;
}

// its entries with a space between, a float as short as reads back the same
void nodegraph_format_property(NodegraphPropertyType type, const void* data, char* text, size_t size) {
    const NodegraphPropertyKind kind = nodegraph_property_kinds[type];
    size_t offset = 0;
    text[0] = 0;
    if (type == tool_text) {
        snprintf(text, size, "%s", (const char*) data);
        return;
    }
    for (int i = 0; i < kind.count && offset < size; i++) {
        char value[32];
        switch (kind.entry) {
            case tool_bytes: snprintf(value, sizeof(value), "%u", ((const byte*) data)[i]); break;
            case tool_ushorts: snprintf(value, sizeof(value), "%u", ((const ushort*) data)[i]); break;
            case tool_ints: snprintf(value, sizeof(value), "%i", ((const int*) data)[i]); break;
            case tool_floats: {
                const float entry = ((const float*) data)[i];
                for (int precision = 1; precision <= 9; precision++) {
                    snprintf(value, sizeof(value), "%.*g", precision, entry);
                    // 360, not 3.6e+02: a power only for the very big and the tiny
                    const byte is_plain = !strchr(value, 'e') || fabsf(entry) < 0.001f || fabsf(entry) >= 1000000;
                    if (is_plain && strtof(value, NULL) == entry) {
                        break;
                    }
                }
                break;
            }
        }
        offset += snprintf(text + offset, size - offset, "%s%s", i ? " " : "", value);
    }
}

// count numbers with a space or a comma between, 0 unless the whole text is them and each is in range
byte nodegraph_parse_values(const char* text, double* values, int count, double low, double high, byte integral) {
    for (int i = 0; i < count; i++) {
        char* end;
        values[i] = integral ? strtod(text, &end) : strtof(text, &end);
        if (end == text || !isfinite(values[i]) || values[i] < low || values[i] > high ||
            (integral && trunc(values[i]) != values[i]) ||
            (*end && !isspace((unsigned char) *end) && !(*end == ',' && i + 1 < count))) {
            return 0;
        }
        text = end + (*end == ',');
    }
    while (isspace((unsigned char) *text)) {
        text++;
    }
    return !*text;
}

// numbers as a kind's entries, returns their size
size_t nodegraph_pack_values(NodegraphPropertyKind kind, const double* values, NodegraphEntries* entries) {
    size_t size = 0;
    for (int i = 0; i < kind.count; i++) {
        switch (kind.entry) {
            case tool_bytes: entries->bytes[i] = values[i]; size += sizeof(byte); break;
            case tool_ushorts: entries->ushorts[i] = values[i]; size += sizeof(ushort); break;
            case tool_ints: entries->ints[i] = values[i]; size += sizeof(int); break;
            case tool_floats: entries->floats[i] = values[i]; size += sizeof(float); break;
        }
    }
    return size;
}

// target's field set from text: 0 invalid, 1 already that, 2 changed
byte nodegraph_set_property_value(ecs* world, entity target, NodegraphProperty field, const char* text,
    byte2 (*byte_range)(entity))
{
    const NodegraphPropertyKind kind = nodegraph_property_kinds[field.type];
    const byte2 range = byte_range && field.type == tool_byte ? byte_range(field.component) : (byte2) { 0, UINT8_MAX };
    const byte bytes = kind.entry == tool_bytes;
    double v[nodegraph_property_entries];
    const void* old = zox_get_id(target, field.component);
    if (!old || !nodegraph_parse_values(text, v, kind.count, bytes ? range.x : kind.low, bytes ? range.y : kind.high,
        kind.entry != tool_floats)) {
        return 0;
    }
    // lows and highs in pairs
    if (field.type == tool_float6 && (v[0] > v[1] || v[2] > v[3] || v[4] > v[5])) {
        return 0;
    }
    NodegraphEntries entries;
    const size_t size = nodegraph_pack_values(kind, v, &entries);
    if (!memcmp(old, &entries, size)) {
        return 1;
    }
    zox_set_id_bytes(target, field.component, size, &entries);
    return 2;
}

