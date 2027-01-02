zox_tag(Mesh3);
zox_tag(MeshBasic3);
zox_tag(TexturedMesh3);
zox_tag(SkeletonMesh);
zox_tag(SkeletonMeshStale);    // built from old voxels: drawn until its replacement is uploaded, then deleted
zox_tag(MeshCloneLink);     // links a mesh clone to its source mesh
zox_tag(MeshCloned);        // source mesh has clones linked to it
zox_tag(MaterialStudioLink);    // on a material: the one that draws as it does, lit as in a studio (fun/vox_studio.c)
zox_tag(LightVolumeLink);   // links a body's mesh to what has its light box (LightVolumeGPULink)
zox_tag(LightVolumeAsked);    // its light box was asked for since its voxels last changed (lights/studio/sys/light_volume.c)
zox_tag(SwayMesh);          // instance mesh renders with the sway shader (grass)
zoxc_float2(SwayBounds);    // mesh bottom y, mesh height - for sway top verts
#include "bone_index.c"
#include "light_volume.c"
#include "material_bone.c"
#include "split.c"
zoxc_float3(BonePosition);      // Local to skeleton
zoxc_float3(BoneSize);          // half its part's size
zoxc_float3(BoneCentre);        // its part's middle, the skeleton's space at rest (BonePosition is its pivot, the joint)
zoxc_arrayd(BoneIndexes, byte4);   // a vertex's bones: { bone, other bone, its weight 0-255, 0 } (bones/sys/generate.c)
zoxc_arrayd(BoneLinks, entity);

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingGrassAnimation);
zox_tag(SettingStudioLight);
zox_tag(SettingStudioShadows);

void zox_components_rendering3(ecs* world) {
    zoxd_tag(SettingGrassAnimation);
    zoxd_tag(SettingStudioLight);
    zoxd_tag(SettingStudioShadows);

    // Types
    zoxd_tag(Mesh3);
    zoxd_tag(MeshBasic3);
    zoxd_tag(TexturedMesh3);
    zoxd_tag(SkeletonMesh);
    zoxd_tag(SkeletonMeshStale);
    // Links
    zoxd_nf_link(MeshCloneLink);
    zoxd_tag(MeshCloned);
    zoxd_nf_link(MaterialStudioLink);
    zoxd_nf_link(LightVolumeLink);
    zoxd_tag(LightVolumeAsked);
    zoxd_tag(SwayMesh);
    zoxd_float2(SwayBounds);
    zoxd(MaterialTextured3D);
    zoxd(MaterialColored3D);
    zoxd(MaterialColoredLit3D);
    zoxd(MaterialColoredFaces3D);
    zoxd(FaceLights);
    zoxd(MaterialVoxInstance);
    zoxd(InstanceCommands);
    zox_define_hooks(InstanceCommands);
    zoxd(MaterialVoxInstanceSway);
    zoxd(MaterialBasic3D);
    zoxd_guint_dest(BoneIndexGPULink);
    zoxd_guint_dest(LightVolumeGPULink);
    zoxd_float4(LightVolumePlace);
    zoxd(MaterialVoxStudio);
    zoxd_float3(BonePosition);
    zoxd_float3(BoneSize);
    zoxd_float3(BoneCentre);
    zoxd_arrayd(BoneIndexes);
    zoxd_arrayd(BoneLinks);
    zoxd(MaterialBone);
    zoxd(MeshSplit);
}
