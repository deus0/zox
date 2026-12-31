zox_tag(MenuBody);
zox_tag(BodyFrame);
zox_tag(Body);
zox_tag(BodyPart);
zox_tag(GenerateBodies);  // a realm's body parts to make: its work
zox_tag(BodyModel);
zox_tag(BodyUnique);
zox_tag(BodySlot);
zox_tag(PartSlot);     // an item-owned child slot template, instantiated when its part attaches
zox_tag(PartDefinitionLink); // a slot definition's expected part item
zoxc_byte(PartSide);
#define part_side_any 0
#define part_side_left 1
#define part_side_right 2
zox_tag(ArmPart);
zox_tag(Head);
zox_tag(Hand);
zox_tag(Hips);
zox_tag(Shoulder);
zox_tag(Thigh);
zoxc_byte(BodyDirty);
zox_tag(PartsWindowLink);    // a player's currently open Parts window
zox_tag(PartsDirty);         // the body's slot structure changed; its open Parts pages reconcile
zox_tag(SettingCharacterRes);
zoxc_ushort3(BodySize);
zoxc_ushort3(PartPosition);
zoxc_ushort3(PartSize);
zoxc_byte(PartIndex);  // its CombineList entry + 1 on the body's vox (0 none), for its bone (CombineBones)
zoxc_int3(PartOffset);     // in blueprint voxels (fun/gear.c)
zoxc_byte(PartCoarser);     // a part item's: how many depths coarser than a body's (body_parts_depth), 0 the chest's, 1 a limb's
zoxc_byte(RefinePart);      // Block Res changed: a part's model to be as fine as it is, this much coarser than a body (eve/block_res.c)
zoxc_int(BodyAgain);        // a body to combine again once its parts are, after so many frames more: a few bodies a frame
zoxc_float(ArmLength);  // a body's arm, shoulder to grip, metres (its wearer's, XR): its arms built to it (sys/combine.c)
zoxc_float(ArmReach);    // a body's arms, times its parts' own length: ArmLength is a wearer's, in metres whatever the body's height, and goes over it
zoxc_float3(BodyBuild);     // a body's muscle (x), fat (y) and hunch (z), 0 to 1: its parts' models (fun/build.c)
// a face's shape, in its head's blueprint's voxels (two of its own), each rounded: one value to who reads it, as a colour is (ins/head.c)
typedef struct {
    float eye_size, eye_gap;    // gap from its middle to an eye
    float eye_height;
    float eye_turn;             // of its realm's eye colour round the hues, degrees
    float nose_length, nose_width;      // 0 long: none. Narrow under 4 wide, else broad
    float ears;                 // how far out, 0 none
} Face;
zoxc_custom(Face);
zoxc_float(WalkStride);      // a character kind's steps, how long they are of a body's own (an old one's shorter), more of them for it; none: 1
zoxc_float(SkinShade);       // a body's skin, times its realm's own colour (below 1 darker): its parts', not what it wears

#define zox_generate_body_start 1
#define zox_generate_body_combine 1
#define zox_generate_body_bones 2
#define zox_generate_body_end 0


zox_tag(EquipItem);
zox_tag(GenerateGear);  // a realm's gear to make: its work
zox_tag(GeneratePartGear);  // a realm's gear made from its body parts: its work
zox_tag(EquipSlot);
zox_tag(Equipped);       // an item worn in an equip slot, saved: a restored body wears it again
zox_tag(TakenOff);       // an item its wearer took off, saved: not worn again by itself (a sword put on the action bar)
zox_tag(HatSlot);
zox_tag(FaceSlot);       // on the face, in front of the head: glasses, a monocle
zox_tag(MenuEquipment);
zox_tag(EquipFrame);
zox_tag(EquipIcon);
zox_tag(Hat);
zox_tag(ShirtSlot);      // over the chest (body_anchor_over)
zox_tag(Shirt);
zox_tag(ShortsSlot);     // over the hips
zox_tag(Shorts);
zox_tag(Skirt);          // round both legs at once (combine_skirt), in the shorts' slot
zox_tag(ShoeSlot);       // over a foot, one a foot
zox_tag(Shoes);          // a shoe, worn in each ShoeSlot
zox_tag(ArmourSlot);        // over the chest, over its shirt
zox_tag(ShoulderGuardSlot); // over a shoulder
zox_tag(GloveSlot);         // over a hand
zox_tag(LegGuardSlot);      // over a calf
zox_tag(ArmGuardSlot);      // over an upper arm
zox_tag(BracerSlot);        // over a forearm
zox_tag(ThighGuardSlot);    // over a thigh
zox_tag(BackSlot);          // on the chest's back: a backpack
zox_tag(HeldSlot);          // on a hand: what it holds (a sword), worn all the while, in the hand (SlotDrawn) or on the back (SlotOnBack)
zox_tag(SlotOnBack);        // what it holds is seen on its body's back, not by the part the slot's on
zox_tag(LeansOnHeld);       // a character kind that leans on what its right hand's held slot has (an old one, on a cane, a sword)
zox_tag(WearLinks);         // a character kind to the realm's items its characters are made wearing (equip_worn_items)
zox_tag(BodySet);           // a body of a realm grown whole, its part items its children (ins/body_set.c)
zox_tag(BodySetLink);       // a character kind to the one its characters have, not their realm's parts
zox_tag(Plate);             // a plate armour piece (ins/plate.c), a set of them worn together (a guard's)
zox_tag(SlotDrawn);          // its item is out in the hand (a sword drawn), the slot still its own: not drawn on the body
zox_tag(SlotFlipped);       // what it holds hangs upside down, its own offset turned with it (a sword on the back, hilt up)

void add_tag_equip_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, EquipSlot);
}

void add_tag_shirt_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, ShirtSlot);
}

void add_tag_shorts_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, ShortsSlot);
}

void add_tag_shoe_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, ShoeSlot);
}

void add_tag_hat_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, HatSlot);
}

void zox_components_parts(ecs* world) {
    zoxd_tag(MenuBody);
    zoxd_tag(BodyFrame);
    zoxd_tag(Body);
    zoxd_tag(BodyPart);
    zoxd_tag(SettingCharacterRes);
    zoxd_tag_event(GenerateBodies);
    zoxd_tag(BodyModel);
    zoxd_tag(BodyUnique);
    zoxd_tag(BodySlot);
    zoxd_tag(PartSlot);
    zoxd_nf_link(PartDefinitionLink);
    zoxd_byte(PartSide);
    zoxd_tag(ArmPart);
    zoxd_tag(Head);
    zoxd_tag(Hand);
    zoxd_tag(Hips);
    zoxd_tag(Shoulder);
    zoxd_tag(Thigh);
    zoxd_byte(BodyDirty);
    zoxd_nf_link(PartsWindowLink);
    zoxd_tag_event(PartsDirty);
    zoxd_ushort3(BodySize);
    zoxd_ushort3(PartPosition);
    zoxd_ushort3(PartSize);
    zoxd_byte(PartIndex);
    zoxd_int3(PartOffset);
    zoxd_byte(PartCoarser);
    zoxd_byte(RefinePart);
    zoxd_int(BodyAgain);
    zoxd_float(ArmLength);
    zoxd_float(ArmReach);
    zoxd_float3(BodyBuild);
    zoxd(Face);
    zoxd_float(WalkStride);
    zoxd_float(SkinShade);
    zoxd_tag(EquipItem);
    zoxd_tag_event(GenerateGear);
    zoxd_tag_event(GeneratePartGear);
    zoxd_tag(EquipSlot);
    zoxd_tag(Equipped);
    zox_add(zox_id(Equipped), Saved);
    zoxd_tag(TakenOff);
    zox_add(zox_id(TakenOff), Saved);
    zoxd_tag(HatSlot);
    zoxd_tag(FaceSlot);
    zoxd_tag(MenuEquipment);
    zoxd_tag(EquipFrame);
    zoxd_tag(EquipIcon);
    zoxd_tag(Hat);
    zoxd_tag(ShirtSlot);
    zoxd_tag(Shirt);
    zoxd_tag(ShortsSlot);
    zoxd_tag(Shorts);
    zoxd_tag(Skirt);
    zoxd_tag(ShoeSlot);
    zoxd_tag(Shoes);
    zoxd_tag(ArmourSlot);
    zoxd_tag(ShoulderGuardSlot);
    zoxd_tag(GloveSlot);
    zoxd_tag(LegGuardSlot);
    zoxd_tag(ArmGuardSlot);
    zoxd_tag(BracerSlot);
    zoxd_tag(ThighGuardSlot);
    zoxd_tag(BackSlot);
    zoxd_tag(HeldSlot);
    zoxd_tag(SlotOnBack);
    zoxd_tag(LeansOnHeld);
    zoxd_nf_links(WearLinks);
    zoxd_tag(BodySet);
    zoxd_nf_link(BodySetLink);
    zoxd_tag(SlotFlipped);
    zoxd_tag(SlotDrawn);
    zoxd_tag(Plate);
}
