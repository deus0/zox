// Places: scaled, turned, then moved
static const builder_place builder_place_none = { { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } };

float3 builder_place_point(const builder_place* place, float3 point) {
    return float3_add(place->at, float4_rotate_float3(place->rotation, float3_multiply(point, place->scale)));
}

// a place in another's
builder_place builder_place_in(const builder_place* outer, const builder_place* inner) {
    return (builder_place) { builder_place_point(outer, inner->at), quaternion_rotate(outer->rotation, inner->rotation), float3_multiply(outer->scale, inner->scale) };
}

// a place in the world as one in outer
builder_place builder_place_from(const builder_place* outer, const builder_place* world) {
    const float4 back = quaternion_inverse(outer->rotation);
    const float3 scale = { 1 / outer->scale.x, 1 / outer->scale.y, 1 / outer->scale.z };
    return (builder_place) { float3_multiply(float4_rotate_float3(back, float3_sub(world->at, outer->at)), scale),
        quaternion_rotate(back, world->rotation), float3_multiply(world->scale, scale) };
}

// a solid box placed: scaled along its own axes, as right as a box can be when it's turned in a scale that isn't even
builder_solid builder_solid_place(const builder_place* place, const builder_solid* solid) {
    float half[3] = { solid->box.half.x, solid->box.half.y, solid->box.half.z };
    for (int i = 0; i < 3; i++) {
        half[i] *= float3_length(float3_multiply(solid->box.axes[i], place->scale));
    }
    const float4 rotation = quaternion_rotate(place->rotation, solid->rotation);
    return (builder_solid) { obb_new(builder_place_point(place, solid->box.centre), rotation, (float3) { half[0], half[1], half[2] }), rotation };
}

// degrees round x, y and z
float4 builder_rotation(float3 turn) {
    return quaternion_from_euler(float3_scale(turn, degreesToRadians));
}
