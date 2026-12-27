// where something is in 3D: its own, or from its parent's
typedef struct {
    float3 position;
    float4 rotation;
    float3 scale;
} place3;

static inline place3 place3_under(place3 parent, place3 local, byte is_turned, byte is_scaled) {
    return (place3) {
        float3_add(parent.position, float4_rotate_float3(parent.rotation, float3_multiply(local.position, parent.scale))),
        is_turned ? quaternion_rotate(parent.rotation, local.rotation) : local.rotation,
        is_scaled ? float3_multiply(parent.scale, local.scale) : local.scale
    };
}

// a scale out of the two it may have, Scale3 first
static inline float3 scales_to_float3(const Scale1* scale1, const Scale3* scale3) {
    return scale3 ? scale3->value : scale1 ? float3_single(scale1->value) : float3_one;
}
