const Rumble land_rumble = { 0.3f, 0.1f, 0.08f };       // a player's gamepad as its character lands
double zox_jump_time = 0.06;                            // seconds a 3D jump pushes
// seconds from the jump's key to leaving the ground: the body crouches for it first (its skeleton's JumpCrouch,
//  bones/sys/arm_control.c), short to feel quick (jump_force_system holds its push till then)
double zox_jump_crouch_time = 0.1;
// seconds a 2D character has landed before it jumps again: the 5 frames counted at 60 a second till 2026-12-28, over
//  the 5th and under the 6th. A 3D one has none, it had none at 60 (its count ran out in the air)
double zox_jump_land_time2 = 0.09;
