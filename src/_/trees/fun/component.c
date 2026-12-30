typedef struct {
    byte code;
    byte lane;
    size_t size;
} trees_value_format;

enum { trees_value_legacy_last = 9, trees_value_string = 64, trees_value_list };

// The numeric codes are part of the journal format.
//  - tag: what marks the ones that go
trees_value_format trees_value_schema(ecs* world, entity component, entity tag) {
    if (component != zox_id_component(component) ||
        !zox_alive(component) || !zox_has_id(component, tag)) return (trees_value_format) { 0 };
#define trees_base(T, code, lane, count) \
    if (is_component_type_##T(component) && zox_component_size(world, component) == (lane) * (count)) \
        return (trees_value_format) { code, lane, (lane) * (count) }
    trees_base(byte, 1, 1, 1);
    trees_base(sbyte, 2, 1, 1);
    trees_base(ushort, 3, 2, 1);
    trees_base(int, 4, 4, 1);
    trees_base(uint, 5, 4, 1);
    trees_base(lint, 6, 8, 1);
    trees_base(ulong, 7, 8, 1);
    trees_base(float, 8, 4, 1);
    trees_base(double, 9, 8, 1);
    trees_base(byte2, 10, 1, 2);
    trees_base(byte3, 11, 1, 3);
    trees_base(byte4, 12, 1, 4);
    trees_base(sbyte2, 13, 1, 2);
    trees_base(sbyte3, 14, 1, 3);
    trees_base(ushort2, 15, 2, 2);
    trees_base(ushort3, 16, 2, 3);
    trees_base(int2, 17, 4, 2);
    trees_base(int3, 18, 4, 3);
    trees_base(int4, 19, 4, 4);
    trees_base(uint2, 20, 4, 2);
    trees_base(uint3, 21, 4, 3);
    trees_base(float2, 22, 4, 2);
    trees_base(float3, 23, 4, 3);
    trees_base(float4, 24, 4, 4);
    trees_base(float6, 25, 4, 6);
    trees_base(float3x3, 26, 4, 9);
    trees_base(float4x4, 27, 4, 16);
    trees_base(double2, 28, 8, 2);
    trees_base(double3, 29, 8, 3);
    trees_base(double4, 30, 8, 4);
    trees_base(color, 31, 1, 4);
    trees_base(color_rgb, 32, 1, 3);
#undef trees_base
    if (zox_has(component, FixedString)) {
        return (trees_value_format) { trees_value_string, 1, zox_component_size(world, component) };
    }
    if (zox_has(component, ByteList)) {
        return (trees_value_format) { trees_value_list, 1, sizeof(trees_bytes) };
    }
    return (trees_value_format) { 0 };
}

// a value's own bytes and how many: a list's are what it points at, none of an empty one
const byte* trees_value_data(trees_value_format format, const void* value, size_t* size) {
    const trees_bytes* list = value;
    const byte listed = format.code == trees_value_list;
    *size = listed ? (size_t) list->length : format.size;
    return listed ? list->value : value;
}

// two values of one component
byte trees_same_value(ecs* world, entity component, const void* a, const void* b) {
    if (!zox_has(component, ByteList)) return !memcmp(a, b, zox_component_size(world, component));
    const trees_bytes* first = a;
    const trees_bytes* second = b;
    return first->length == second->length && (!first->length || !memcmp(first->value, second->value, first->length));
}

size_t trees_value_size(ecs* world, entity component, entity tag) {
    return trees_value_schema(world, component, tag).size;
}

// Copies a marked component's native bytes to a caller-owned buffer. Zero means no bytes written.
size_t trees_get_value(ecs* world, entity target, entity component, entity tag, byte* buffer, size_t capacity) {
    const trees_value_format format = trees_value_schema(world, component, tag);
    if (!format.size || !buffer || !zox_alive(target)) return 0;
    const void* value = zox_get_id(target, component);
    if (!value) return 0;
    if (component == zox_id(ID) && !((const ID*) value)->value) return 0;
    size_t size;
    const byte* bytes = trees_value_data(format, value, &size);
    if (!size || size > capacity) return 0;
    memcpy(buffer, bytes, size);
    return size;
}

// Applies exactly one marked component. Invalid inputs leave the destination untouched.
byte trees_set_value(ecs* world, entity target, entity component, entity tag, const byte* buffer, size_t length) {
    const trees_value_format format = trees_value_schema(world, component, tag);
    const size_t size = format.size;
    if (!size || !zox_alive(target)) return 0;
    if (format.code == trees_value_list) {
        if (length > trees_max_size || (length && !buffer)) return 0;
        trees_bytes list = { .length = (int) length, .value = length ? (byte*) buffer : NULL };
        zox_set_id_bytes(target, component, size, &list);   // copied by its hook
        return 1;
    }
    if (size != length || !buffer) return 0;
    if (component == zox_id(ID)) {
        ID identity;
        memcpy(&identity, buffer, sizeof(identity));
        return restore_entity_id(world, target, identity.value);
    }
    // Flecs hooks can read the incoming value through a typed pointer.
    byte local[64] __attribute__((aligned));
    byte* value = size <= sizeof(local) ? local : malloc(size);
    if (!value) return 0;
    memcpy(value, buffer, size);
    zox_set_id_bytes(target, component, size, value);
    if (value != local) free(value);
    return 1;
}
