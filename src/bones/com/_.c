zox_tag(Bone);
zox_tag(Skeleton);
zox_tag(PaintedSkeleton);
zoxc_dirty(Skeleton);
zoxc_float3(RestPosition3D);    // on a bone the rig moves: its LocalPosition3D at rest (a chest leaning, ik/sys/spine.c; a shoulder reaching, ik/sys/arm_ik.c)
zox_tag(BoneSway);         // on a jointed bone: it bends in the wind, by how thin it is (sys/sway.c)
zox_tag(HeadBone);
zox_tag(WornBone);      // worn gear's (a hat, a guard, a cape): drawn, not collided (doc/design/physics.md Colliders)
zox_tag(Limp);          // on a skeleton: no muscles (dead, playing dead), its limbs hang and lie by their weight (muscles/sys/bodies.c)
zox_tag(HeadHeld);      // a head turned by something else (xr's headset, xr_head_bone_system): head_look_system leaves it
zox_tag(HipsBone);
zox_tag(ArmBone);
zox_tag(HandBone);
zox_tag(FingerBone);     // a finger's segment (parts/sys/bones.c): its finger ByteValue (0 the thumb), its curl FloatValue 0 to 1
zox_tag(ShoulderBone);
zox_tag(ThighBone);
zox_tag(TentacleBone);     // a tentacle's first: a limb that trails (muscles/sys/bodies.c)
zox_tag(HangBone);         // of cloth that hangs, a coat's tail, a skirt (parts/sys/bones.c): it trails as a tentacle does, heavier, and its wearer's legs push it
zox_tag(BellBone);         // a bell: narrower and taller as its body beats (characters/floats)
zox_tag(SkeletonLink);     // links to a skeleton, from its owner or its bones
zox_tag(SkeletonOwner);    // has a skeleton child, linked with SkeletonLink
zox_tag(HeadBoneLink);
zox_tag(HandBoneLink);
zox_tag(ShoulderBoneLink);
zox_tag(OffShoulderBoneLink);      // the left shoulder, the off hand: its guard and recoil in a punch (ik/sys/swing.c)
zoxc_byte(SwingState);
zoxc_byte(SwingAngle);
zoxc_float(SwingPhase);    // accumulated swing cycle, in radians
zoxc_float(SwingBlend);    // 0 idle -> 1 walking, smoothed
zoxc_byte(RaiseShoulder);   // on a skeleton: its right arm up at its guard (actions/sys/guard.c), else the walk's
zoxc_byte(WalkState);
zoxc_byte(CrouchState);     // on a skeleton: crouching, bit 1 held (a key), bit 2 toggled (a button): bones/sys/arm_control.c
zoxc_float(CrouchBlend);    // 0 standing -> 1 crouched, smoothed
zoxc_float(RunBlend);       // 0 walking -> 1 running, by its speed over its legs (sys/arm_control.c)
zoxc_float(AirBlend);       // 0 on the ground -> 1 in the air (a jump, a fall), smoothed
zoxc_float(LandDip);        // its landing's crouch: set in the air by how fast it falls, eased off once landed
zoxc_float(WalkBob);        // metres its walk lowers a first person body now: its camera takes a part of it (sys/arm_control.c)
zoxc_float3(MotionVelocity); // on a skeleton: its body's velocity across the ground, trailing it: how far it trails is how it speeds up, slows and turns (sys/arm_control.c)
zoxc_float(HipsTilt);        // its hips' tilt by the ground under its feet, radians, eased
zoxc_float(IdlePhase);       // standing, how far through shifting its weight and back (set/_.c idle_time), radians
zoxc_float3(MotionLean);     // its upper body's lean by that, along the ground in the world (1 is 45 degrees)
zoxc_float3(MotionLeanSpeed); // how fast that changes, on its spring (motion_lean_spring)
zoxc_float(SpineStoop);      // on a skeleton: its upper body's lean ahead at rest, radians (a hunched back): all its motion is over it
zoxc_float2(LeanStick);      // on a skeleton whose right hand leans on what it holds: metres from the hand to its foot, how far the arm is on it, 0 to 1 (ik/sys/stick.c)
zoxc_float(FeetDrop);       // metres its planted feet hold its hips down past its walk's bob, too far apart to stand up over (ik/sys/feet.c)
zoxc_float(JumpCrouch);     // seconds till it leaves the ground, crouching for it (set by its jump: characters/jump)
zoxc_byte(WalkSpeed);
// its balance's states: standing or walking as it means to, tipped and catching itself, going over, on the ground; getting up (handling/sys/rise.c):
//  over onto its front, up on its hands and knees, a foot planted, up over it, round to the way it faced
enum { balance_steady, balance_unsteady, balance_falling, balance_down, balance_rolling, balance_pressing, balance_kneeling, balance_rising, balance_turning };
typedef struct {
    float3 velocity;        // its body's last frame, what it changes from
    float3 position;        // where it was and how it was turned
    float4 rotation;
    byte known;             // these are last frame's, not from before it was near or let go
    float3 meant;           // metres a second its own move adds this frame (balance_meant)
    float3 pushed;          // metres a second squared its middle's pushed over, not its feet: what its hands do (balance_push)
    float3 shove;           // metres a second it's pushed that it didn't mean, across the ground
    float3 tip;             // metres its centre of mass is off its place, across the ground
    float3 tipping;         // metres a second it tips
    float3 reach;           // where its feet are asked to step to catch it, from their places
    float3 lean;            // its upper body's as it tips (1 is 45 degrees)
    float3 facing;          // the way it faced as it fell, once up it turns back to it
    float3 heading;         // the way its head lay: it gets up facing there
    sbyte side;             // the way round it rolls about that, 1 its left arm under it, 0 it's not up by its hands and knees
    float done;             // 0 .. 1 of its state, getting up: how far its limbs have got
    float4 turns;           // and how they have its body turned, the world's
    float3 held;            // metres they hold it off where its box lies
    float brace;            // 0 .. 1: its arms out for balance, to where it goes over
    float time;             // seconds in its state
    byte state;
    byte failed;            // getting up by its limbs, something hindered it: it's turned upright next
    byte catching;          // its feet are to catch it now, not walk
    float3 means;           // one on its own feet (sys/stand.c): metres a second it means to go
    float3 expected;        // and what its last push leaves it at, all else is a shove
    float flight;           // seconds no foot of it has been down
    float3 place;           // where it stands: stood straight over its feet, eased as they land (stand_place)
} body_balance;
zoxc(Balance, body_balance);    // on a near body's skeleton (sys/balance.c)

// getting up by its limbs
static inline byte balance_rises(byte state) {
    return state > balance_down && state < balance_turning;
}

static inline byte body_rises(ecs* world, entity skeleton) {
    return zox_has(skeleton, Balance) && balance_rises(zox_get(skeleton, Balance)->value.state);
}
zox_tag(StandsOnFeet);          // a character that near is held and moved by what its feet press on the ground alone (GroundPush3D, sys/stand.c): an npc
zoxc_float4(HeadLook);          // on a skeleton: its head's own turn, over the level head its body carries (ik/sys/head_steady.c)
zoxc_double(SwingStart);
zoxc_float(SwingSpeed);
zoxc_byte(SwingKind);       // the swing SwingStart starts, one of swings (dat/swings.c)
zoxc_byte(SwingMark);       // the mark a swing just passed (1 its first: a punch's hit, a bite): set as it passes, observers react
zoxc_float(SwingTime);      // on an action (a skill, an item): its swing's length, seconds (its attack speed), the hit at its first mark
zoxc_entity(SwingAction);   // what's swung: a skill or item (its hit's damage, eating's food), observers of the marks read it
zoxc_float3(SwingTarget);   // the point in the world a swing is at (a place's block: the head turns to it), zero none
zoxc_float(SpineTwist);     // the upper body turned about its up, radians (a punch turning into its strike)
zoxc_float(SpineTwistHead); // the twist the head was turned back by, last set (its look holds, ik/sys/spine.c)
zoxc_float4(SpineLeanHead);  // the lean its head is turned back by now, taken off again as it changes (sys/head_look.c)
zox_tag(HoldsAhead);       // on a skeleton: its right hand always holds something out ahead (a game's gun), whatever its action: at the guard as HoldingItem's
zox_tag(HoldingItem);      // on a skeleton: its hand holds an item (actions/sys/hold.c), its guard further out (dat/swings.c)
zoxc_float4(LookHeld);     // on a skeleton: its first person look held while its camera roams (free roam), the body keeps its pose
zoxc_float3(LookHeldEye);  // on a skeleton: its camera's place on its head, held with LookHeld (the eyes it posed from)
zoxc_entity(LookTarget);    // on a skeleton: its head turns to look at it (its head, if it has one), 0 looks ahead
zoxc_float2(LookAround);    // on a skeleton: its head's turn (yaw, pitch, radians) with nothing to look at (ai/sys/glance.c), 0 ahead
zoxc_entity(BoneSlot);      // the slot a bone is from: a rebuild keeps its index (parts/sys/bones.c)
#define zox_bones_max 64    // bone_rows[64 * 3] in res/shaders/bone.vert

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SimulateChunkBodies);     // a chunk with characters at a new distance: its bodies on or off (sys/simulation.c)

zox_tag(SettingDisableBones);
zox_tag(SettingTransparentMesh);
zox_tag(SettingBoneGizmos);
zox_tag(SettingPaintWeights);
zox_tag(SettingSimDistance);

#include "body_bone.c"

void zox_components_bones(ecs* world) {
    zoxd_tag(HoldsAhead);
    zoxd_tag(HoldingItem);
    zoxd_tag_event(SimulateChunkBodies);
    zoxd_float4(LookHeld);
    zoxd_float3(LookHeldEye);
    zoxd_tag(SettingDisableBones);
    zoxd_tag(SettingTransparentMesh);
    zoxd_tag(SettingBoneGizmos);
    zoxd_tag(SettingPaintWeights);
    zoxd_tag(SettingSimDistance);

    zoxd_tag(Bone);
    zoxd_tag(Skeleton);
    zoxd_tag(PaintedSkeleton);
    zoxd_float3(RestPosition3D);
    zoxd_tag(BoneSway);
    zoxd_tag(HeadBone);
    zoxd_tag(TentacleBone);
    zoxd_tag(HangBone);
    zoxd_tag(BellBone);
    zoxd_tag(WornBone);
    zoxd_tag(Limp);
    zoxd_nf_tag(HeadHeld);
    zoxd_tag(HipsBone);
    zoxd_tag(ArmBone);
    zoxd_tag(HandBone);
    zoxd_tag(FingerBone);
    zoxd_tag(ShoulderBone);
    zoxd_tag(ThighBone);
    zoxd_nf_link(SkeletonLink);
    zoxd_tag(SkeletonOwner);
    zoxd_nf_link(HeadBoneLink);
    zoxd_nf_link(HandBoneLink);
    zoxd_nf_link(ShoulderBoneLink);
    zoxd_nf_link(OffShoulderBoneLink);
    zoxd_byte(SwingState);
    zoxd_byte(SwingAngle);
    zoxd_float(SwingPhase);
    zoxd_float(SwingBlend);
    zoxd_double(SwingStart);
    zoxd_float(SwingSpeed);
    zoxd_byte(SwingKind);
    zoxd_float3(SwingTarget);
    zoxd_entity(SwingAction);
    zoxd_float(SwingTime);
    zoxd_byte(SwingMark);
    zoxd_float(SpineTwist);
    zoxd_float(SpineTwistHead);
    zoxd_float4(SpineLeanHead);
    zoxd_entity(LookTarget);
    zoxd_float2(LookAround);
    zoxd_entity(BoneSlot);
    zoxd_byte(RaiseShoulder);
    zoxd_byte(WalkState);
    zoxd_byte(CrouchState);
    zoxd_float(CrouchBlend);
    zoxd_float(RunBlend);
    zoxd_float(AirBlend);
    zoxd_float(LandDip);
    zoxd_float(WalkBob);
    zoxd_float3(MotionVelocity);
    zoxd_float(HipsTilt);
    zoxd_float(IdlePhase);
    zoxd_float3(MotionLean);
    zoxd_float3(MotionLeanSpeed);
    zoxd_float(SpineStoop);
    zoxd_float2(LeanStick);
    zoxd_float(FeetDrop);
    zoxd_float(JumpCrouch);
    zoxd_byte(WalkSpeed);
    zoxd(Balance);
    zoxd_tag(StandsOnFeet);
    zoxd_float4(HeadLook);
    zoxd_dirty(Skeleton);
    set_body_bones(world);
}
