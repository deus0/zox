zoxc_int2(Raycaster);               //! Contains the raycast mouse position
zoxc_float3(RaycastOrigin);
zoxc_float3(RaycastNormal);
zox_tag(RaycastHanded);    // its rays are XR hands' (xr): its own (its camera's) isn't cast, it's its right hand's, its
                           //  left hand's uses (TriggerActionB) are that hand's

void zox_components_raycasts(ecs* world) {
    zoxd_int2(Raycaster);
    zoxd_float3(RaycastOrigin);
    zoxd_float3(RaycastNormal);
    zoxd_tag(RaycastHanded);
}