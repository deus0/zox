// flesh: a body grown round bones, as a person is (doc/modules/models.md#flesh). Its bones are pieces of a grown model (ModelLimbs), so what
//  knows a tree's limbs knows a body's
zox_tag(ModelSkeletonNode);     // a person's bones from its proportions
zox_tag(ModelFleshNode);        // flesh on one of them and on its twin of the other side
zox_tag(ModelStrandNode);       // a line from one bone to another, thick or thin along it: a true bone, a muscle
zox_tag(ModelPadNode);          // a soft place on a bone where muscle, fat or a hollow lies over all that's under it
zox_tag(ModelSmoothNode);       // a place where a skin settles more than elsewhere, or less
zox_tag(ModelStrokeNode);       // a brush's line on the skin itself, raised or pressed in: a fold, a jaw line
zox_tag(ModelCoverNode);        // a colour over part of a bone: what it wears
zox_tag(ModelMarkNode);         // a shape painted on a bone's front: an eye, a brow, a mouth, a scar
zox_tag(ModelFeatureNode);      // where the strands and marks of its bone after it go, all together, and how big: an eye, an ear, a mouth
zox_tag(ModelSkinNode);         // the voxels of all the flesh before it, as one
zox_tag(ModelHairNode);         // a row of locks from the scalp, over the face or behind
enum {                          // a skeleton's bones, by their words in a graph's file (io/lines.c)
    body_none, body_hips, body_waist, body_chest, body_neck, body_head, body_shoulder, body_upper_arm, body_forearm, body_hand, body_thigh,
    body_shin, body_foot, body_hair, body_end
};
#define flesh_rings 6           // widths along a mass at most
#define strand_pieces 10        // a bent one's
// a skeleton's pins, a value each: lengths are in heads, the head's own height 1
zox_tag(PinTall);               // how much of the cube it stands
zox_tag(PinHeads);              // how many heads tall
zox_tag(PinLegs);               // its hip joints' height, of its own
zox_tag(PinKnee);               // its knee's place from ankle to hip
zox_tag(PinAnkle);
zox_tag(PinNeck);
zox_tag(PinShoulders);          // between its shoulder joints
zox_tag(PinSlope);              // how far they are under its neck's foot
zox_tag(PinShouldersBack);      // how far they are behind it, under 0 in front
zox_tag(PinHips);               // between its hip joints
zox_tag(PinWaist);              // its waist's width, of what its shoulders and hips give it
zox_tag(PinArms);               // shoulder to wrist, of its height
zox_tag(PinElbow);              // its elbow's place from shoulder to wrist
zox_tag(PinHand);
zox_tag(PinFoot);
zox_tag(PinFrame);              // how thick its neck and limbs are, of the usual
zox_tag(PinArch);               // how far its spine bends
zox_tag(PinArmsOut);            // degrees its arms are held off it
zox_tag(PinElbowBend);          // degrees its elbows are bent
zox_tag(PinStance);             // between its ankles
zox_tag(PinToesOut);            // degrees its feet turn out
zox_tag(PinEase);               // 0 straight, 1 its weight on one leg and an arm bent
// the skeleton's: how much of each it has, 0 to 1. A flesh's: how much thicker it is with all of it
zox_tag(PinMuscle);
zox_tag(PinMuscleHigh);         // the skeleton's: how much of its muscle sits where a flesh's muscle high is, the rest where its muscle is
zox_tag(PinFirm);               // 0 soft, 1 with an edge as a muscle's; fat over it takes the edge away
zox_tag(PinFat);
zox_tag(PinFatLow);             // the skeleton's: how much of its fat sits where a flesh's fat low is, the rest where its fat is
zox_tag(PinJaw);                // the skeleton's: how strong its jaw is, 0 a small soft one to 1; a node's: how much broader that makes it
zox_tag(PinJawAt);              // a strand's: how far up a full jaw moves its ends, PinJawPush forward, PinJawWidth how much thicker
zox_tag(PinJawPush);
zox_tag(PinJawWidth);
zox_tag(PinArmFrame);           // the skeleton's: how thick its arms, hands and collarbones are for its frame
zox_tag(PinLegFrame);           // and its thighs, shins and feet
zox_tag(PinHipsTall);           // the skeleton's: how tall its pelvis is, 0 a low wide bowl to 1
zox_tag(PinBust);               // the skeleton's: 0 a man's chest to 1 a woman's. A pad's: how thick it is on that
zox_tag(PinLean);               // a feature's: how far back it goes to its top, of its height
zox_tag(PinHipsAt);             // a strand's: how far up a full one moves its ends
zox_tag(PinEnds);               // a muscle's: how much of its start and its end is tendon
// flesh's
zox_tag(PinBone);               // which bone (body_hips..)
zox_tag(PinStart);              // where on it it starts and ends, 0 to 1 along it
zox_tag(PinFinish);
zox_tag(PinDepth);              // front to back, a ring each, its widths when it has none
zox_tag(PinPush);               // how far to the front its rings are
zox_tag(PinAside);              // how far out from the bone they are, on both sides of a middle one
zox_tag(PinBlend);              // how softly it goes into the bone before it
zox_tag(PinSquare);             // 0 round, 1 near to a box
zox_tag(PinDip);                // a cover's end: so much lower in front
zox_tag(PinHeight);             // a mark's, its PinWidth its width: of its bone's length
zox_tag(PinCurve);              // how much higher its middle is than its ends
zox_tag(PinTilt);               // how much higher its outer end is
zox_tag(PinBoth);               // 1: on both sides
// a hair's, its words a texture's hair's (textures/com): count, length, width, radius (how thick), fan, curl, turn, over, light, shade, seed
zox_tag(PinHigh);               // where its roots are, 0 its ears' height, 1 its crown
zox_tag(PinLift);               // how far off its head its ends stand
zox_tag(PinPart);               // how much its locks go off to both sides of where it's parted, PinSide
zox_tag(PinAir);                // how high it stands off its head before it falls
zox_tag(PinSweep);              // all of it to its left, under 0 to its right
zox_tag(PinVary);               // how unlike each other its locks are
zox_tag(PinSway);               // the skeleton's: how far its hips go with its ease
zox_tag(PinRibs);               // the skeleton's: its rib cage's width
zox_tag(PinOnto);               // the bone a strand goes to, 0 its own
zox_tag(PinBow);                // how far its middle is from the line between its ends: out, to the front, up
zox_tag(PinFlat);               // its thickness of its width; a skin's: how much the muscles under its fat are evened out
zox_tag(PinBeads);              // how many it's made of in a row, as a spine; 0 it's one
zox_tag(PinHole);               // 1: a strand is cut out of those before it: an eye's socket
zox_tag(PinEven);               // a skin's: how much of its settling all of it gets, the rest only where it's told to (ModelSmoothNode)
zox_tag(PinWrap);               // a skin's: 1 it only fills what lies between, never under the fat it wraps, 0 fat's own bumps are settled too
zox_tag(PinKeep);               // a skin's: how much of what settling wears off its forms it gets back, 1 a form keeps its size and only what's narrow goes
zox_tag(PinCrease);             // a skin's: how deep it sinks where two groups of muscle meet, in heads
zox_tag(PinCreaseWide);         // how far to each side of it
zox_tag(PinFace);               // a skin's: how much of its settling a head and a hand get, so features and fingers stay
zox_tag(PinGroup);              // which group of muscle or fat a strand or a pad is of
zox_tag(ModelGroupLook);        // a model whose skin shows its groups, each in a colour of its own: only a tool's
zoxc_byte2(ModelPart);           // a model of one part of its body alone: a bone of it (body_upper_arm) and 1 its left, 0 its right (fun/part.c). None, all of it
zox_tag(CutModel);              // a model to cut out of its whole body (ModelWholeLink): its work
zox_tag(ModelWholeLink);        // a model that is cut out of this whole body once it is grown, its part ModelPart (sys/cut.c)
typedef struct {
    ushort3 low;                // where its own corner is in the whole
    float3 joint;               // where it starts, in the whole: the joint with the part it goes on
} ModelCut;                     // a cut model, in voxels
zoxc_custom(ModelCut);
// the groups of a body: what's under a place of its skin
enum {
    group_none, group_face, group_neck, group_chest, group_bust, group_shoulder, group_arm_front, group_arm_back, group_forearm, group_hand, group_back,
    group_side, group_belly, group_seat, group_hip, group_thigh_front, group_thigh_inner, group_thigh_back, group_calf_front, group_calf_back, group_foot, group_end
};
typedef struct {
    int bone;                   // its piece in ModelLimbs
    float3 from, along, across, front;      // its bone's start and its ways, across is out to its side
    float length;
    float start, finish;        // of its bone's length
    float width[flesh_rings], depth[flesh_rings], push[flesh_rings], aside[flesh_rings];
    float blend, round, square;
    byte both;                  // aside on both sides: a middle bone's
    float widest;               // no part of it is further from its line than this
    float joint;                // how far from its start its softness into other bones reaches
} ModelFlesh;                   // a mass of flesh on a bone, in voxels
typedef struct {
    int bone;
    float3 middle, along, across;       // of its bone, across out to its side
    float aside;                // how far across from its middle it is
    float2 size;                // half as wide and as long as it is
    float thick;                // under 0 a hollow
    float hang, firm;           // how much it hangs, how much of an edge it has
    byte both;                  // on both sides: a middle bone's
    byte group;
} ModelPad;                     // a soft place, in voxels
typedef struct {
    int bone;
    float start, finish, dip;   // of its bone's length
    byte voxel, shade, hem;
} ModelCover;
typedef struct {
    int bone;
    float at, aside, width, height, curve, tilt;    // of its bone's length, its width and height half of them
    byte voxel, both;
} ModelMark;
typedef struct {
    int strand, bone;           // which it's of, and the piece in ModelLimbs its voxels are of
    float3 from, to, out;       // out is the way its depth is measured
    float2 width, depth;        // at both ends
    byte hole;                  // cut out of what was before it
    byte group;
    byte voxel, shade;          // its colours, 0 the skin's
    float over;                 // how far under another it may be and still be what is seen, voxels
    float blend;
    float2 high;                // a stroke's: how far it raises the skin at both ends, under 0 presses it in
    float firm;                 // 0 it's round, 1 it comes to an edge
} ModelStrand;                  // a piece of a strand, in voxels
zoxc_arrayd(ModelFleshes, ModelFlesh);      // what a run's flesh nodes add up to for its skin node, gone with the run: as ModelRunShapes,
zoxc_arrayd(ModelPads, ModelPad);
zoxc_arrayd(ModelCovers, ModelCover);       //  made and read in it, not entities
zoxc_arrayd(ModelMarks, ModelMark);
zoxc_arrayd(ModelStrands, ModelStrand);
zoxc_arrayd(ModelStrokes, ModelStrand);     // on the skin, not under it
zoxc_arrayd(ModelSmooths, ModelPad);        // as thick as it settles more
typedef struct {
    byte part;                  // its bone, 0 none: what's after it goes as it says itself
    float at, aside, push;      // its middle
    float size, wide, high;
    float tilt;                 // how far up it goes to its outside
    float lean;                 // how far back it goes to its top
} ModelFeature;                 // what a strand's and a mark's places are measured from
typedef struct {
    float head;                 // its height, voxels
    float shoulders, hips, waist, frame, muscle, muscle_high, fat, fat_low, jaw, ribs, arm_frame, leg_frame, hips_tall, bust;     // its skeleton's pins
    ModelFeature feature;       // the last one, till another
} ModelBody;                    // what the nodes after a run's skeleton node measure by, gone with the run
zoxc_custom(ModelBody);

static void zox_components_flesh(ecs* world) {
    zoxd_tag(ModelSkeletonNode);
    zoxd_tag(ModelFleshNode);
    zoxd_tag(ModelStrandNode);
    zoxd_tag(ModelSmoothNode);
    zoxd_tag(ModelStrokeNode);
    zoxd_tag(ModelPadNode);
    zoxd_tag(ModelCoverNode);
    zoxd_tag(ModelMarkNode);
    zoxd_tag(ModelFeatureNode);
    zoxd_tag(ModelSkinNode);
    zoxd_tag(ModelHairNode);
    zoxd_tag(PinTall);
    zoxd_tag(PinHeads);
    zoxd_tag(PinLegs);
    zoxd_tag(PinKnee);
    zoxd_tag(PinAnkle);
    zoxd_tag(PinNeck);
    zoxd_tag(PinShoulders);
    zoxd_tag(PinSlope);
    zoxd_tag(PinShouldersBack);
    zoxd_tag(PinHips);
    zoxd_tag(PinWaist);
    zoxd_tag(PinArms);
    zoxd_tag(PinElbow);
    zoxd_tag(PinHand);
    zoxd_tag(PinFoot);
    zoxd_tag(PinFrame);
    zoxd_tag(PinArch);
    zoxd_tag(PinArmsOut);
    zoxd_tag(PinElbowBend);
    zoxd_tag(PinStance);
    zoxd_tag(PinToesOut);
    zoxd_tag(PinEase);
    zoxd_tag(PinMuscle);
    zoxd_tag(PinMuscleHigh);
    zoxd_tag(PinFirm);
    zoxd_tag(PinFat);
    zoxd_tag(PinFatLow);
    zoxd_tag(PinJaw);
    zoxd_tag(PinJawAt);
    zoxd_tag(PinJawPush);
    zoxd_tag(PinJawWidth);
    zoxd_tag(PinArmFrame);
    zoxd_tag(PinLegFrame);
    zoxd_tag(PinHipsTall);
    zoxd_tag(PinBust);
    zoxd_tag(PinLean);
    zoxd_tag(PinHipsAt);
    zoxd_tag(PinEnds);
    zoxd_tag(PinBone);
    zoxd_tag(PinStart);
    zoxd_tag(PinFinish);
    zoxd_tag(PinDepth);
    zoxd_tag(PinPush);
    zoxd_tag(PinAside);
    zoxd_tag(PinBlend);
    zoxd_tag(PinSquare);
    zoxd_tag(PinDip);
    zoxd_tag(PinHeight);
    zoxd_tag(PinCurve);
    zoxd_tag(PinTilt);
    zoxd_tag(PinBoth);
    zoxd_tag(PinHigh);
    zoxd_tag(PinLift);
    zoxd_tag(PinPart);
    zoxd_tag(PinAir);
    zoxd_tag(PinSweep);
    zoxd_tag(PinVary);
    zoxd_tag(PinSway);
    zoxd_tag(PinRibs);
    zoxd_tag(PinOnto);
    zoxd_tag(PinBow);
    zoxd_tag(PinFlat);
    zoxd_tag(PinBeads);
    zoxd_tag(PinHole);
    zoxd_tag(PinEven);
    zoxd_tag(PinWrap);
    zoxd_tag(PinKeep);
    zoxd_tag(PinCrease);
    zoxd_tag(PinCreaseWide);
    zoxd_tag(PinFace);
    zoxd_tag(PinGroup);
    zoxd_tag(ModelGroupLook);
    zoxd_byte2(ModelPart);
    zoxd_tag(CutModel);
    zoxd_nf_link(ModelWholeLink);
    zoxd(ModelCut);
    zoxd_arrayd(ModelFleshes);
    zoxd_arrayd(ModelPads);
    zoxd_arrayd(ModelCovers);
    zoxd_arrayd(ModelMarks);
    zoxd_arrayd(ModelStrands);
    zoxd_arrayd(ModelStrokes);
    zoxd_arrayd(ModelSmooths);
    zoxd(ModelBody);
}
