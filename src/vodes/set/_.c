// block health (vodes3: a damaged block's health, its regen and its cracks)
byte block_crack_frames = 10;           // its cracks' stages, its health picks one, the last black as it breaks (models: vox_crack_system)
float block_crack_frame_rate = 16;      // frames a second its cracks grow or heal by
float block_health_regen = 2.5f;        // its health regen stat (health a second: times regen_rate), slow: a block heals over a while
// setting "Vox Cracks" (video): a hit block's cracks a vox of its model in its place (on), or a see through textured cube
//  over it (off, the low option: flat, no remesh); cracks already there keep their kind
byte block_vox_cracks = 1;
// setting "Unique Blocks" (video): flowers, vines and debris one of a kind up close (vodes3: sys/unique.c), chunks out from the
//  camera's: 0 none (low end machines), 1 its own; a draw each
byte vodes_unique_distance = 2;
byte vodes_unique_distance_max = 4;
byte vodes_unique_a_frame = 2;          // begun a frame
// chips off a hit block (vodes3: fun/chips.c), in metres and seconds
byte block_chips_hit = 6;               // a hit's
byte block_chips_break = 22;            // more as it breaks
float block_chips_life = 0.7f;
float block_chips_speed = 1.6f;         // out from the side hit
float block_chips_up = 1.2f;
float block_chips_spread = 1.1f;        // each its own way, up to this
// a player's gamepad as it hits a block, and as it breaks
const Rumble block_rumble_hit = { 0.1f, 0.3f, 0.06f };
const Rumble block_rumble_break = { 0.5f, 0.35f, 0.14f };
// smashed blocks (vodes3: fun/smash.c)
byte smash_pieces_max = 72;             // pieces lying about at once, the oldest go first
float smash_piece_life = 9;             // seconds a piece lies there
float smash_piece_shrink = 1.2f;        // its last of them, shrinking away
byte smash_chips_max = 40;              // chips flying off a hit's frame at most
