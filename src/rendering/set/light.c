// the sky's own grain, how much lighter and darker at most (0.1 a tenth): none till a game sets it as it's imported
float render_sky_grain = 0;
// the sun lighting lit meshes (colored3D_lit): light = ambient + sun * the face's facing to it; a game may set its own
float3 render_sun_direction = { -0.5f, 1, -0.3f };     // towards the sun, normalized when drawn
float3 render_sun_light = { 0.65f, 0.65f, 0.65f };
float3 render_ambient_light = { 0.35f, 0.35f, 0.35f };
// models lit as in a studio (off: as they always were, and nothing is made for it): a sun and a fill by how their surface faces, the sky
//  each place of it sees, from a box of its voxels (LightVolumeGPULink, vox_studio.frag)
byte zox_studio_light = 0;
byte zox_studio_shadows = 0;     // with its soft shadows, most of what it costs
