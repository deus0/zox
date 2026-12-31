float3 zox_default_gravity = { 0, -9.8, 0 };
const float dissipation_threshold = 0.001f;
const float rotation_friction = 0.56f; // 0.7f;

// angular drag of Frictioned bodies, Omega3D decays as e^(-rate * t) (exactly, see physics/fun)
float omega_dissipation3 = 2.0f;

// turning to face a way (physics3_face): a torque on its spin, to the spin that closes the gap at its rate
float turn_rate = 15;        // radians a second of spin for each radian off (the gap ~1/15s to close by e)
// the most of the gap its spin would close in a frame: its spin builds over the frame, so past 0.343 it swings past what it
//  turns to (all of it: 31 degrees past a quarter turn at 0.1s frames, tst npc_turn). Below 44 frames a second it turns slower
const float turn_gap_max = 0.34f;
float turn_torque_max = 800; // the most angular acceleration, radians a second squared

// chunks (their RenderDistance): bodies in nearer ones are active ragdolls, their parts bodies (SimulationNear), further
//  ones posed; a setting like the render distance's
byte simulation_distance = 2;

// the steepest ground one stands and walks on, its normal's y: 45 degrees. Steeper, it slides and has no footing
float capsule_walkable_y = 0.70710677f;
