#include "orbit.c"
byte auto_player = 0;
// shit remove this atm, it doubles up for coop
float backwards_multiplier = 0.8f;
// a headset's stick (doc/features/vr.md): its view moves at the stick's speed at once, steady, stopped at once (a view
//  speeding up or sliding sickens); the body walks after it by the move like any character (xr/fun/body.c)
float3 xr_stick_velocity = { 0, 0, 0 };     // the view's this frame, world, flat (movement.c writes it)
float3 xr_stick_lead = { 0, 0, 0 };         // how far the view is ahead of the body, world, flat (xr/fun/body.c)
float3 xr_stick_ahead = { 0, 0, 0 };        // the head's heading, world, flat (xr/fun/body.c): the stick walks it
float xr_stick_turn = 0;                    // the right stick's turn of the body this frame, radians about its up
                                            //  (rotation.c): xr/fun/body.c turns the view about the head by it
float xr_stick_catch = 6;                   // the body's push toward the view: metres a second for each metre behind
const float min_mouse_delta3 = 0.01f;
const float min_mouse_delta2 = 24.0f;
const float max_mouse_delta3 = 60.0f;
const float max_mouse_delta4 = 120.0f;
const float max_mouse_delta2 = 200.0f;
const double max_rotate_speed = 0.2; //  0.23;
// first person, the mouse's (and right stick's) turn: at once (0, the old turn, the fallback) or by physics (1, setting
//  "Physics Turn"): it turns the way it wants to face (FaceDirection), the move turns it after by a torque
//  (physics3_face); never in a headset (a turn easing sickens)
byte player_physics_turn = 1;
// a scripted input on every player's (the control pipe's goto, debug/ins/control_goto.c): a left stick and a turn
//  (radians this frame, as the right stick's), set each frame
float2 player_script_stick = { 0, 0 };
float player_script_turn = 0;
byte third_person_faces_travel = 0;     // third person, it turns to where it walks (1) or always faces the camera's way, stepping sideways and back
byte auto_jump = 0;             // jumps up a block walked into (setting "Auto Jump"), on by default with a touchscreen
