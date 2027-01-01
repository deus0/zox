// Steps for how it's drawn
static void builder_recalculate_normals_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_normals(g, &pick, builder_float(s, zox_id(PinAmount), 45));
    }
}

static void builder_set_normals_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_normals_set(g, &pick, builder_float3(s, zox_id(PinA), float3_up), builder_byte(s, zox_id(PinB), 0));
    }
}

// last of what's done to it: what's cut or moved after keeps the light it had
static void builder_bake_light_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const float3 sun = float4_rotate_float3(quaternion_inverse(s->run->at.rotation), float3_normalize(render_sun_direction));
    const builder_lighting light = { builder_float(s, zox_id(PinSize), 0.5f), float_max(0.1f, builder_float(s, zox_id(PinWidth), 1.5f)), builder_float(s, zox_id(PinAmount), 1),
        sun, builder_byte(s, zox_id(PinB), 1) };
    if (g) {
        builder_light(g, &light);
    }
}

static void builder_uv_mapping_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_uv_map(g, &pick, builder_byte(s, zox_id(PinA), builder_map_box), builder_float(s, zox_id(PinSize), 1));
    }
}

static void builder_set_uv_step(const builder_step* s) {
    StackInput inputs[builder_face_corners];
    float2 uvs[builder_face_corners];
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    const int count = stack_inputs(s->stack, zox_id(PinPoints), inputs, builder_face_corners);
    for (int i = 0; i < count; i++) {
        const Float2Value* uv = stack_input_of(s->stack, &inputs[i], zox_id(Float2Value));
        uvs[i] = uv ? uv->value : float2_zero;
    }
    if (g) {
        builder_uv_set(g, &pick, uvs, count);
    }
}

static void builder_texture_transform_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_uv_transform(g, &pick, builder_float2(s, zox_id(PinScale), float2_single(1)), builder_float(s, zox_id(PinTurn), 0),
            builder_float2(s, zox_id(PinOffset), float2_zero));
    }
}

// a material there is, by its name
static entity builder_material_find(ecs* world, const char* name) {
    entity_array_d* materials = zox_each_collect(world, zox_id(Material));
    entity found = 0;
    for (size_t i = 0; i < materials->size; i++) {
        const char* is = zox_get_name(materials->data[i]);
        found = is && strstr(is, name) ? materials->data[i] : found;
    }
    dispose_entity_array_d(materials);
    return found;
}

// what a material's node says of it, over what it is
static void builder_material_read(const builder_step* s, builder_material* material) {
    const Byte3Value* fill = stack_input(s->stack, zox_id(PinColor), zox_id(Byte3Value));
    material->fill = fill ? (color) { fill->value.x, fill->value.y, fill->value.z, 255 } : material->fill;
    const entity role = s->run->theme ? stack_input_link(s->stack, zox_id(PinColorRole)) : 0;
    material->fill = role ? color_of_role(s->run->world, s->run->theme, role, material->fill, s->run->seed) : material->fill;
    material->brightness = builder_float(s, zox_id(PinLight), material->brightness);
    material->alpha = builder_float(s, zox_id(PinAmount), material->alpha);
    material->glow = builder_float(s, zox_id(PinA), material->glow);
    material->metal = float_max(0, float_min(1, builder_float(s, zox_id(PinMetal), material->metal)));
    const float rough = material->metal > 0 && material->rough >= 1 ? 0.4f : material->rough;       // a metal shines unless it's said not to
    material->rough = float_max(0, float_min(1, builder_float(s, zox_id(PinDull), rough)));
    if (builder_has_input(s, zox_id(PinTexture))) {
        const builder_value* texture = builder_in(s, zox_id(PinTexture), builder_is_texture);
        material->texture = texture ? texture->texture : 0;
    }
    if (builder_has_input(s, zox_id(PinCalled))) {
        material->like = stack_input_link(s->stack, zox_id(PinCalled));
        if (!material->like) {
            builder_refuse(s, "there's no material called that");
        }
    }
}

static const builder_material builder_material_none = { .fill = { 255, 255, 255, 255 }, .brightness = 1, .alpha = 1, .rough = 1 };

static void builder_material_step(const builder_step* s) {
    builder_material material = builder_material_none;
    builder_material_read(s, &material);
    builder_value* out = builder_out(s);
    if (out) {
        *out = (builder_value) { .type = builder_is_material, .material = material };
    }
}

static void builder_material_properties_step(const builder_step* s) {
    const builder_value* in = builder_in(s, zox_id(PinIn), builder_is_material);
    builder_value* out = builder_out(s);
    if (in && out) {
        builder_material material = in->material;
        builder_material_read(s, &material);
        *out = (builder_value) { .type = builder_is_material, .material = material };
    }
}

// a texture's graph drawn, size 0 its own: the one there is for that seed and size, else another
static entity builder_texture_drawn(ecs* world, entity build, entity graph, int seed, int size) {
    BuilderTextures* all = zox_has(graph, BuilderTextures) ? zox_getm(graph, BuilderTextures) : NULL;
    for (int i = 0; all && i < all->count; i++) {
        if (all->made[i].seed == seed && all->made[i].size == size && zox_valid(all->made[i].e)) {
            return all->made[i].e;
        }
    }
    const byte shared = all && all->count < builder_textures_most;
    const entity owner = shared ? graph : build;
    const entity e = spawn_texture_frame(world, owner, graph, seed, 0, 0);
    zox_set_parent(world, e, owner);
    if (size) {
        zox_set(e, TextureSize, { int2_single(int_min(1024, size)) });
    }
    if (shared) {
        all->made[all->count].seed = seed;
        all->made[all->count].size = size;
        all->made[all->count++].e = e;
    }
    return e;
}

// what a texture's node is for (shell of shell:painted), 0 letters if it says nothing of it
static TextureFor builder_texture_purpose(ecs* world, entity node) {
    TextureFor is = { 0 };
    const char* name = node_pin_text(world, node, zox_id(PinCalled));
    const char* ends = strchr(name, ':');
    snprintf(is.value, sizeof(is.value), "%.*s", ends ? (int) (ends - name) : 0, name);
    return is;
}

// which graph a texture's node is drawn by: what it was designed as, or its theme's for that purpose
static entity builder_texture_graph(const builder_step* s) {
    ecs* world = s->run->world;
    const entity designed = stack_input_link(s->stack, zox_id(PinCalled)), theme = s->run->theme;
    const TextureFor purpose = builder_texture_purpose(world, s->stack->step->node);
    const entity own = theme && purpose.value[0] ? find_texture_for(world, purpose.value, zox_getv(theme, Seed)) : 0;
    return own ? own : designed;
}

static void builder_texture_step(const builder_step* s) {
    ecs* world = s->run->world;
    const entity graph = builder_texture_graph(s);
    builder_value* out = builder_out(s);
    if (!graph || !out) {
        builder_refuse(s, "there's no texture graph called that");
        return;
    }
    const entity build = s->run->build;
    const entity e = build ? builder_texture_drawn(world, build, graph, builder_float(s, zox_id(PinSeed), 1), builder_float(s, zox_id(PinSize), 0)) : graph;
    *out = (builder_value) { .type = builder_is_texture, .texture = e };
}

// a material on faces of a geometry, or on all of a mesh or a section of it
static void builder_material_apply(const builder_step* s, const builder_material* material) {
    byte type;
    builder_in_type(s, zox_id(PinIn), &type);
    const byte place = builder_material_add(s, material);
    if (type != builder_is_mesh) {
        builder_geometry* g = builder_geometry_edit(s);
        const builder_pick pick = builder_pick_of(s);
        if (g) {
            builder_faces_material(g, &pick, place);
        }
        return;
    }
    builder_mesh* mesh = builder_mesh_edit(s);
    const int section = builder_float(s, zox_id(PinCount), -1);
    for (int i = 0; mesh && i < mesh->sections_count; i++) {
        const byte is = section < 0 || section == i, was = mesh->sections[i].material;
        for (int j = 0; is && mesh->shape && j < mesh->shape->faces_count; j++) {
            byte* own = &mesh->shape->faces[j].material;
            *own = *own == was ? place : *own;
        }
        mesh->sections[i].material = is ? place : was;
    }
}

static void builder_apply_material_step(const builder_step* s) {
    const builder_value* material = builder_in(s, zox_id(PinMaterial), builder_is_material);
    if (material) {
        builder_material_apply(s, &material->material);
    }
}

// a texture on faces with no material made for it, laid on them size metres a tile
static void builder_apply_texture_step(const builder_step* s) {
    const builder_value* texture = builder_in(s, zox_id(PinTexture), builder_is_texture);
    if (!texture) {
        return;
    }
    builder_material material = builder_material_none;
    material.texture = texture->texture;
    builder_material_apply(s, &material);
    byte type;
    const builder_value* out = builder_out(s);
    builder_in_type(s, zox_id(PinIn), &type);
    if (type == builder_is_geometry && out && out->type == builder_is_geometry) {
        const builder_pick pick = builder_pick_of(s);
        builder_uv_map(out->geometry, &pick, builder_byte(s, zox_id(PinA), builder_map_box), builder_float(s, zox_id(PinSize), 1));
    }
}
