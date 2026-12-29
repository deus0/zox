// what a display (BlockDisplayStand, BlockDisplayShelf) holds for sale: an item lying on it, the child of its block's vode
//  - no pickup: that's taken by who touches it. Carried (actions' CarryLink) it's in the hand, still its display's till it's paid for
zox_tag(Ware);          // its realm item an ItemLink, how many a Quantity, its place on its display a ChildIndex
zox_tag(WareMesh);      // its mesh, lit as its display
zox_tag(WareLook);      // a caster -> the ware its ray's on (sys/look.c)
zox_tag(WareLookedAt);  // on a ware's mesh while anyone's look is on it: it turns, brighter
zox_tag(CarrySlot);     // what the actionbar shows of what's carried (ins/slot.c)
zox_tag(WareDialogue);  // what a realm's merchants say (ins/dialogue.c)
// a dialogue's nodes, on by themselves (eve/talk.c)
zox_tag(NodeCarries);   // who talks carries a ware: NodeTrue a line that offers it, NodeFalse no
zox_tag(NodePay);       // they pay for what they carry, theirs then: NodeTrue, or NodeFalse short of coins
zox_tag(NodePutBack);   // what they carry goes back to its place

void zox_components_wares(ecs* world) {
    zoxd_tag(Ware);
    zoxd_tag(WareMesh);
    zoxd_nf_link(WareLook);
    zoxd_nf_tag(WareLookedAt);
    zoxd_tag(CarrySlot);
    zoxd_tag(WareDialogue);
    zoxd_tag(NodeCarries);
    zoxd_tag(NodePay);
    zoxd_tag(NodePutBack);
}
