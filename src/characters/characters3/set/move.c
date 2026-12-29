// the move (sys/move.c), every character's: a game sets its own (zoxel's src/set)
double run_speed = 1.67;          // running's top speed, of walking's (the old move reached 1.67 at 60fps)
float crouch_speed = 0.45f;     // crouching, of the walk's speed
double run_accceleration = 2.2;
float2 move_power = { 17, 19 };
float2 max_velocity3D = { 0.99f, 1.43f };    // top speeds, side and forward: the old move's at 60fps (tst move_feel)
// the speed stat (CharacterSpeed, 1 a player's start) to its real speed, a curve with diminishing returns: over 1 it
//  gains up to speed_bonus_max more, half of that at speed_bonus_half over 1; under 1 it slows as is
float speed_bonus_max = 1;       // at most twice as fast
float speed_bonus_half = 1;      // stat 2: 1.5x, stat 4: 1.75x
// Flymode
double fly_run_speed = 4.2;
double fly_run_acc_y = 5.2;
double fly_run_acc_xz = 15.2;
