const ushort3 ushort3_zero = (ushort3) { 0, 0, 0 };

static inline ushort3 ushort3_single(ushort v) {
    return (ushort3) { v, v, v };
}

static inline byte3 ushort3_to_byte3(ushort3 a) {
    return (byte3) {
        a.x > 255 ? 255 : a.x,
        a.y > 255 ? 255 : a.y,
        a.z > 255 ? 255 : a.z
    };
}
static inline int3 ushort3_to_int3(ushort3 a) {
    return (int3) { a.x, a.y, a.z };
}

static inline float3 ushort3_to_float3(ushort3 a) {
    return (float3) { a.x, a.y, a.z };
}

static inline ushort3 int3_to_ushort3(int3 a) {
    return (ushort3) { a.x, a.y, a.z };
}

static inline ushort3 byte3_to_ushort3(byte3 a) {
    return (ushort3) { a.x, a.y, a.z };
}
