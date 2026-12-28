// the move (sys/move.c), every character's: a game sets its own (zoxel's src/set)
double run_speed = 1.67;          // running's top speed, of walking's (the old move reached 1.67 at 60fps)
float crouch_speed = 0.45f;     // crouching, of the walk's speed
double run_accceleration = 2.2;
float2 move_power = { 17, 19 };
float2 max_velocity3D = { 0.99f, 1.43f };    // top speeds, side and forward: the old move's at 60fps (tst move_feel)
// turning to face its move (character3_turn): a torque on its spin, to the spin that closes the gap at its rate
float turn_rate = 15;        // radians a second of spin for each radian off (the gap ~1/15s to close by e)
// the most of the gap its spin would close in a frame: its spin builds over the frame, so past 0.343 it swings past what it
//  turns to (all of it: 31 degrees past a quarter turn at 0.1s frames, tst npc_turn). Below 44 frames a second it turns slower
const float turn_gap_max = 0.34f;
float turn_torque_max = 800; // the most angular acceleration, radians a second squared
// the speed stat (CharacterSpeed, 1 a player's start) to its real speed, a curve with diminishing returns: over 1 it
//  gains up to speed_bonus_max more, half of that at speed_bonus_half over 1; under 1 it slows as is
float speed_bonus_max = 1;       // at most twice as fast
float speed_bonus_half = 1;      // stat 2: 1.5x, stat 4: 1.75x
// Flymode
double fly_run_speed = 4.2;
double fly_run_acc_y = 5.2;
double fly_run_acc_xz = 15.2;
