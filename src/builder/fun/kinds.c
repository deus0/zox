// The kinds of nodes, each with its step and what its pins carry: what may be wired to what, for a file's lines, code and an editor alike
#define builder_is_drawn 254        // a geometry or a mesh
#define builder_is_same 253         // an output: what its input is

typedef struct {
    entity* role;
    byte type;
} builder_pin;

typedef struct {
    entity* node;
    void (*step)(const builder_step*);
    byte out;                       // builder_is_*, 0 none
    builder_pin in[2];
} builder_kind;

static const builder_kind builder_kinds[] = {
    { &zox_id(BuilderBoxNode), builder_box_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderPlaneNode), builder_plane_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderCylinderNode), builder_cylinder_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderStairsNode), builder_stairs_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderPrismNode), builder_prism_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderRampNode), builder_ramp_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderArchNode), builder_arch_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderPipeNode), builder_pipe_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderPolygonNode), builder_polygon_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderMeshNode), builder_mesh_step, builder_is_geometry, { { 0 } } },
    { &zox_id(BuilderFaceNode), builder_face_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderExtrudeNode), builder_extrude_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderInsetNode), builder_inset_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderSubdivideNode), builder_subdivide_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderSliceNode), builder_slice_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderCutNode), builder_cut_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderMirrorNode), builder_mirror_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderFlipNode), builder_flip_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderDeleteNode), builder_delete_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderRoughenNode), builder_roughen_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderCombineNode), builder_combine_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderJoinNode), builder_join_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderRecalculateNormalsNode), builder_recalculate_normals_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderSetNormalsNode), builder_set_normals_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderBakeLightNode), builder_bake_light_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderUvMappingNode), builder_uv_mapping_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderSetUvNode), builder_set_uv_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderTextureTransformNode), builder_texture_transform_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderTransformNode), builder_transform_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry }, { &zox_id(PinBy), builder_is_transform } } },
    { &zox_id(BuilderAlignNode), builder_align_step, builder_is_geometry, { { &zox_id(PinIn), builder_is_geometry }, { &zox_id(PinSurface), builder_is_geometry } } },
    { &zox_id(BuilderMaterialNode), builder_material_step, builder_is_material, { { &zox_id(PinTexture), builder_is_texture } } },
    { &zox_id(BuilderMaterialPropertiesNode), builder_material_properties_step, builder_is_material, { { &zox_id(PinIn), builder_is_material }, { &zox_id(PinTexture), builder_is_texture } } },
    { &zox_id(BuilderTextureNode), builder_texture_step, builder_is_texture, { { 0 } } },
    { &zox_id(BuilderApplyMaterialNode), builder_apply_material_step, builder_is_same, { { &zox_id(PinIn), builder_is_drawn }, { &zox_id(PinMaterial), builder_is_material } } },
    { &zox_id(BuilderApplyTextureNode), builder_apply_texture_step, builder_is_same, { { &zox_id(PinIn), builder_is_drawn }, { &zox_id(PinTexture), builder_is_texture } } },
    { &zox_id(BuilderGenerateMeshNode), builder_generate_mesh_step, builder_is_mesh, { { &zox_id(PinIn), builder_is_geometry } } },
    { &zox_id(BuilderPlaceNode), builder_place_step, builder_is_transform, { { &zox_id(PinBy), builder_is_transform } } },
    { &zox_id(BuilderSpawnMeshNode), builder_spawn_mesh_step, builder_is_placed, { { &zox_id(PinIn), builder_is_mesh }, { &zox_id(PinBy), builder_is_transform } } },
    { &zox_id(BuilderInstanceMeshNode), builder_instance_mesh_step, builder_is_placed, { { &zox_id(PinIn), builder_is_placed }, { &zox_id(PinBy), builder_is_transform } } },
    { &zox_id(BuilderArrayNode), builder_array_step, builder_is_placed, { { &zox_id(PinIn), builder_is_mesh }, { &zox_id(PinBy), builder_is_transform } } },
    { &zox_id(BuilderSetTransformNode), builder_set_transform_step, builder_is_placed, { { &zox_id(PinIn), builder_is_placed }, { &zox_id(PinBy), builder_is_transform } } },
    { &zox_id(BuilderParentNode), builder_parent_step, builder_is_placed, { { &zox_id(PinIn), builder_is_placed }, { &zox_id(PinOwner), builder_is_placed } } },
    { &zox_id(BuilderOriginNode), builder_origin_step, builder_nothing, { { &zox_id(PinBy), builder_is_transform } } },
};
#define builder_kinds_count (sizeof(builder_kinds) / sizeof(*builder_kinds))

static const char* const builder_type_words[] = { "nothing", "a geometry", "a mesh", "a material", "a texture", "a transform", "something placed" };

const builder_kind* builder_kind_of(ecs* world, entity node) {
    for (size_t i = 0; i < builder_kinds_count; i++) {
        if (zox_has_id(node, *builder_kinds[i].node)) {
            return &builder_kinds[i];
        }
    }
    return NULL;
}

// the component a graph's variable has to carry a type
entity builder_type_component(byte type) {
    const entity components[] = { 0, zox_id(GeometryValue), zox_id(MeshValue), zox_id(MaterialValue), zox_id(TextureValue), zox_id(TransformValue), zox_id(PlacedValue) };
    return type <= builder_is_placed ? components[type] : 0;
}

byte builder_type_of(ecs* world, entity variable) {
    for (byte i = builder_is_geometry; i <= builder_is_placed; i++) {
        if (zox_has_id(variable, builder_type_component(i))) {
            return i;
        }
    }
    return builder_nothing;
}

static byte builder_type_fits(byte type, byte pin) {
    return type && (type == pin || (pin == builder_is_drawn && (type == builder_is_geometry || type == builder_is_mesh)));
}

// whether a variable may be wired to a node's input role
byte builder_connects(ecs* world, entity variable, entity node, entity role) {
    const builder_kind* kind = builder_kind_of(world, node);
    for (int i = 0; kind && i < 2; i++) {
        if (kind->in[i].role && *kind->in[i].role == role) {
            return builder_type_fits(builder_type_of(world, variable), kind->in[i].type);
        }
    }
    return 0;
}

// wires it, 0 and an error if it doesn't fit
byte builder_wire(ecs* world, entity variable, entity node, entity role) {
    if (!builder_connects(world, variable, node, role)) {
        zox_loge("[build] [%s] is %s, it doesn't fit [%s]'s [%s]", zox_get(variable, ZoxName)->value, builder_type_words[builder_type_of(world, variable)],
            zox_get(node, ZoxName)->value, zox_get_name(role));
        return 0;
    }
    wire_node_input(world, node, role, variable);
    return 1;
}

// its output onto a variable, one of what it makes
byte builder_wire_out(ecs* world, entity node, entity variable) {
    const builder_kind* kind = builder_kind_of(world, node);
    const byte type = builder_type_of(world, variable), out = !kind ? builder_nothing : kind->out == builder_is_same ? builder_is_drawn : kind->out;
    if (!builder_type_fits(type, out)) {
        zox_loge("[build] [%s] doesn't make %s", zox_get(node, ZoxName)->value, builder_type_words[type]);
        return 0;
    }
    const entity pin = find_node_pin(world, node, zox_id(NodeOutput), zox_id(PinOut));
    const entity e = pin ? pin : spawn_node_output(world, node, zox_id(PinOut));
    zox_link(world, e, VariableLink, variable);
    return 1;
}
