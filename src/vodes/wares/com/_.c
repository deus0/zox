// what a display (BlockDisplayStand, BlockDisplayShelf) holds for sale: an item lying on it, the child of its block's vode
//  - no pickup: that's taken by who touches it
zox_tag(Ware);      // its realm item an ItemLink, how many a Quantity, its place on its display a ChildIndex
zox_tag(WareMesh);  // its mesh, lit as its display

void zox_components_wares(ecs* world) {
    zoxd_tag(Ware);
    zoxd_tag(WareMesh);
}
