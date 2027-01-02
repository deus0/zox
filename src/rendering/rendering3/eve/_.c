#include "mesh_clone_sync.c"
#include "settings.c"

static void gpu_dispose_rendering3_event(iter* it) {
    zox_sys_world();
    gpu_dispose_rendering3(world);
}

static void gpu_restore_rendering3_event(iter* it) {
    zox_sys_world();
    gpu_restore_rendering3(world);
}

static void rendering3_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        rendering3_settings_spawn(world, it->entities[i]);
    }
}

void zox_events_rendering3(ecs* world) {
    zox_on_add(gpu_dispose_rendering3_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_rendering3_event, [none] rendering.RenderingRestored);
    zox_on_add(material_basic3D_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialBasic3D);
    zox_on_add(material_colored3D_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialColored3D);
    zox_on_add(material_colored3D_lit_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialColoredLit3D);
    zox_on_add(material_colored3D_faces_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialColoredFaces3D);
    zox_on_add(material_element3_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialTextured3D);
    zox_on_add(material_bone_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialBone);
#ifndef zox_disable_rendering_instances
    zox_on_add(material_vox_instance_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialVoxInstance);
    zox_on_add(material_vox_instance_sway_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialVoxInstanceSway);
    zox_on_add(material_vox_studio_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialVoxStudio);
#endif
    zox_on_add(studio_launch_event, [none] args.ArgInvoke);
    zox_on_add(rendering3_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(
        rendering3_settings_observer_callback,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
    // when a cloned mesh is rebuilt, copy its data into its clones
    zox_on_add(
        mesh_clone_sync_event,
        [in] rendering.MeshIndicies,
        [in] rendering.MeshVertices,
        [in] rendering.MeshColors,
        [none] rendering.MeshDirty,
        [none] rendering3.MeshCloned,
    );
}
