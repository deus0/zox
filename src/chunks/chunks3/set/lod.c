// TODO: Move to streaming modules
byte vox_lod_near = 1;
byte terrain_lod_near = 3;      // also character far
byte terrain_lod_far = 16;       // 1 | 2 | 4 | 8 | 16
byte disable_terrain_lods = 0;
byte terrain_lods_coarsest = 0;     // --coarse: past Near RD at the coarsest at once, the least a land takes to make
byte terrain_lod_near_min = 1;
byte terrain_lod_near_max = 8;
const byte terrain_lod_far_min = 1;
const byte terrain_lod_far_max = 64;  // options, min + percentage*max
byte terrain_lod_far_buffer = 2;    // buffer the near to far - adds a minimum low lods
float settings_terrain_lod_start = 0.25f;
