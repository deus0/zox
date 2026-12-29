// a model's mesh at a lod: its child mesh at that RenderDepth, its solid one (a see through one is TransparentMesh); its
//  next finer if it has none so coarse (one made for up close), its finest if it has none so fine, 0 if none; read when
//  an instance's lod changes, not every frame
static inline entity get_model_lod_mesh(ecs* world, entity model, byte depth) {
    entity finer = 0;
    entity finest = 0;
    byte finer_depth = 255, finest_depth = 0;
    iter it = zox_children(world, model);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity child = it.entities[i];
            if (!zox_has(child, Mesh) || !zox_has(child, RenderDepth) || zox_has(child, TransparentMesh)) {
                continue;
            }
            const byte at = zox_getv(child, RenderDepth);
            if (at == depth) {
                zox_children_end(it);
                return child;
            } else if (at < depth && at >= finest_depth) {
                finest = child;
                finest_depth = at;
            } else if (at > depth && at < finer_depth) {
                finer = child;
                finer_depth = at;
            }
        }
    }
    return finer ? finer : finest;
}

// an instance draws its model's mesh at depth (get_model_lod_mesh), none while its depth isn't known
void instance_lod_link(ecs* world, entity e, entity model, byte depth) {
    if (depth == render_depth_uninitialized) {
        zox_set_link(world, e, InstanceLink, 0);
        return;
    }
    const entity mesh = zox_valid(model) ? get_model_lod_mesh(world, model, depth) : 0;
    if (!zox_valid(mesh)) {
        zox_logw("+ [%s]'s model [%s] has no mesh at depth [%i]", zox_getn(e), zox_getn(model), depth);
        return;
    }
    zox_set_link(world, e, InstanceLink, mesh);
}

// an instance's RenderDepth set: its mesh at it, at once. As work to do (a tag its system took off) one set again as the last
//  was done was lost, by the workers' order: it drew at its old depth for good (tst instance_lod_again)
void instance_depth_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDepth);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, depth);
        const entity model = zox_get_link(world, e, ModelLink);
        if (zox_has(e, RendererInstance) && zox_valid(model)) {
            instance_lod_link(world, e, model, depth->value);
        }
    }
}
